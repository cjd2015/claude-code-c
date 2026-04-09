#include "oauth_service.h"
#include "oauth_types.h"
#include "oauth_crypto.h"
#include "oauth_client.h"
#include "../../utils/log.h"
#include "../../utils/network.h"
#include "ccode/utils/stddefs.h"

struct oauth_service {
    char *code_verifier;
    oauth_auth_code_listener_t *listener;
    int port;
    void *manual_resolver;
    void *success_callback;
    void *error_callback;
    void *user_data;
};

oauth_service_t *oauth_service_create(void) {
    oauth_service_t *service = (oauth_service_t *)calloc(1, sizeof(oauth_service_t));
    if (service == NULL) return NULL;
    
    service->code_verifier = oauth_generate_code_verifier();
    if (service->code_verifier == NULL) {
        free(service);
        return NULL;
    }
    
    return service;
}

void oauth_service_destroy(oauth_service_t *service) {
    if (service == NULL) return;
    
    free(service->code_verifier);
    if (service->listener) {
        oauth_auth_code_listener_destroy(service->listener);
    }
    free(service);
}

static void on_oauth_callback(
    const char *authorization_code,
    const char *state,
    void *user_data
) {
    oauth_service_t *service = (oauth_service_t *)user_data;
    if (service == NULL || authorization_code == NULL) {
        if (service && service->error_callback) {
            ((oauth_error_handler_t)service->error_callback)("No authorization code", service->user_data);
        }
        return;
    }
    
    // Exchange code for tokens
    char *code_challenge = oauth_generate_code_challenge(service->code_verifier);
    char *oauth_state = oauth_generate_state();
    
    oauth_token_response_t *token_response = oauth_exchange_code_for_tokens(
        authorization_code,
        oauth_state,
        service->code_verifier,
        service->port,
        false,
        0
    );
    
    if (token_response == NULL) {
        if (service->error_callback) {
            ((oauth_error_handler_t)service->error_callback)("Token exchange failed", service->user_data);
        }
        free(code_challenge);
        free(oauth_state);
        return;
    }
    
    // Fetch profile info
    oauth_profile_t *profile = oauth_fetch_profile(token_response->access_token);
    
    // Create tokens struct
    oauth_tokens_t *tokens = oauth_tokens_create();
    if (tokens) {
        tokens->access_token = strdup(token_response->access_token);
        tokens->refresh_token = strdup(token_response->refresh_token);
        tokens->expires_at = (long long)token_response->expires_in * 1000 + current_time_ms();
        tokens->scopes = oauth_parse_scopes(token_response->scope, &tokens->scope_count);
        
        if (profile) {
            // Map organization type to subscription type
            if (strcmp(profile->organization_type, "claude_max") == 0) {
                tokens->subscription_type = SUBSCRIPTION_MAX;
            } else if (strcmp(profile->organization_type, "claude_pro") == 0) {
                tokens->subscription_type = SUBSCRIPTION_PRO;
            } else if (strcmp(profile->organization_type, "claude_team") == 0) {
                tokens->subscription_type = SUBSCRIPTION_TEAM;
            } else if (strcmp(profile->organization_type, "claude_enterprise") == 0) {
                tokens->subscription_type = SUBSCRIPTION_ENTERPRISE;
            }
            
            tokens->rate_limit_tier = profile->rate_limit_tier;
            tokens->account_uuid = strdup(profile->account_uuid);
            tokens->email_address = strdup(profile->email);
            tokens->organization_uuid = strdup(profile->organization_uuid);
        }
    }
    
    // Call success handler
    if (service->success_callback && tokens) {
        ((oauth_success_handler_t)service->success_callback)(tokens, service->user_data);
    }
    
    // Cleanup
    if (tokens) oauth_tokens_destroy(tokens);
    if (profile) oauth_profile_destroy(profile);
    free(token_response);
    free(code_challenge);
    free(oauth_state);
}

int oauth_service_start_flow(
    oauth_service_t *service,
    oauth_auth_url_handler_t url_handler,
    void *url_handler_user_data,
    oauth_success_handler_t success_handler,
    oauth_error_handler_t error_handler,
    void *handler_user_data,
    const char *login_with_claude_ai,
    const char *inference_only,
    int expires_in,
    const char *org_uuid,
    const char *login_hint,
    const char *login_method,
    bool skip_browser_open
) {
    if (service == NULL) return -1;
    
    // Create and start auth code listener
    service->listener = oauth_auth_code_listener_create("/callback");
    if (service->listener == NULL) return -1;
    
    int port = oauth_auth_code_listener_start(service->listener, 0);
    if (port < 0) {
        oauth_auth_code_listener_destroy(service->listener);
        service->listener = NULL;
        return -1;
    }
    service->port = port;
    
    // Store callbacks
    service->success_callback = (void *)success_handler;
    service->error_callback = (void *)error_handler;
    service->user_data = handler_user_data;
    
    // Generate PKCE values
    char *code_challenge = oauth_generate_code_challenge(service->code_verifier);
    char *state = oauth_generate_state();
    
    // Build auth URLs
    char *manual_url = oauth_build_auth_url(
        code_challenge, state, port, true,
        login_with_claude_ai != NULL,
        inference_only != NULL,
        org_uuid, login_hint, login_method
    );
    
    char *automatic_url = oauth_build_auth_url(
        code_challenge, state, port, false,
        login_with_claude_ai != NULL,
        inference_only != NULL,
        org_uuid, login_hint, login_method
    );
    
    // Call URL handler
    if (url_handler) {
        url_handler(manual_url, automatic_url, url_handler_user_data);
    }
    
    // Wait for callback (simplified - in practice would use proper async)
    // For now, we just return and let the callback happen asynchronously
    
    free(code_challenge);
    free(state);
    free(manual_url);
    free(automatic_url);
    
    return 0;
}

void oauth_service_handle_manual_code(
    oauth_service_t *service,
    const char *authorization_code,
    const char *state
) {
    if (service == NULL || authorization_code == NULL) return;
    
    // Directly exchange the code
    on_oauth_callback(authorization_code, state, service);
    
    // Close the listener
    if (service->listener) {
        oauth_auth_code_listener_close(service->listener);
    }
}

void oauth_service_cleanup(oauth_service_t *service) {
    if (service == NULL) return;
    
    if (service->listener) {
        oauth_auth_code_listener_close(service->listener);
    }
    service->manual_resolver = NULL;
}

// Auth code listener implementation
oauth_auth_code_listener_t *oauth_auth_code_listener_create(const char *callback_path) {
    oauth_auth_code_listener_t *listener = 
        (oauth_auth_code_listener_t *)calloc(1, sizeof(oauth_auth_code_listener_t));
    if (listener == NULL) return NULL;
    
    listener->callback_path = callback_path ? strdup(callback_path) : strdup("/callback");
    listener->active = false;
    
    return listener;
}

void oauth_auth_code_listener_destroy(oauth_auth_code_listener_t *listener) {
    if (listener == NULL) return;
    free(listener->callback_path);
    free(listener->expected_state);
    free(listener);
}

int oauth_auth_code_listener_start(oauth_auth_code_listener_t *listener, int port) {
    if (listener == NULL) return -1;
    
    // Start HTTP server on localhost (simplified)
    // In practice, would create actual HTTP server
    listener->port = port > 0 ? port : 8765;
    listener->active = true;
    
    return listener->port;
}

void oauth_auth_code_listener_close(oauth_auth_code_listener_t *listener) {
    if (listener == NULL) return;
    listener->active = false;
}

bool oauth_auth_code_listener_has_pending_response(oauth_auth_code_listener_t *listener) {
    if (listener == NULL) return false;
    return listener->pending_response != NULL;
}

void oauth_auth_code_listener_handle_success(oauth_auth_code_listener_t *listener, const char **scopes, int scope_count) {
    if (listener == NULL) return;
    
    // Check if using Claude.ai auth based on scopes
    bool use_claude_ai = oauth_should_use_claude_ai_auth(scopes, scope_count);
    
    // In practice, would redirect to success URL
    log_info("OAuth success, using Claude.ai auth: %s", use_claude_ai ? "yes" : "no");
    
    listener->pending_response = NULL;
}

void oauth_auth_code_listener_handle_error(oauth_auth_code_listener_t *listener) {
    if (listener == NULL) return;
    
    log_info("OAuth error redirect");
    listener->pending_response = NULL;
}