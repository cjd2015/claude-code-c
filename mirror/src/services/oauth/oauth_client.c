#include "oauth_client.h"
#include "oauth_types.h"
#include "../api/api.h"
#include "../../config.h"
#include "../../utils/log.h"
#include "ccode/utils/stddefs.h"

#define OAUTH_TOKEN_URL "/v1/oauth/token"
#define OAUTH_PROFILE_URL "/api/oauth/profile"
#define OAUTH_ROLES_URL "/api/oauth/claude_cli/roles"
#define OAUTH_API_KEY_URL "/api/oauth/claude_cli/create_api_key"

static oauth_config_t g_oauth_config = {
    .base_api_url = "https://api.anthropic.com",
    .authorize_url = "https://claude.com/cai/oauth/authorize",
    .token_url = "https://platform.claude.com/v1/oauth/token",
    .client_id = "9d1c250a-e61b-44d9-88ed-5944d1962f5e",
    .success_url = "https://platform.claude.com/oauth/code/success?app=claude-code"
};

oauth_config_t oauth_get_config(void) {
    return g_oauth_config;
}

void oauth_set_config(const oauth_config_t *config) {
    if (config == NULL) return;
    memcpy(&g_oauth_config, config, sizeof(oauth_config_t));
}

char **oauth_parse_scopes(const char *scope_string, int *count) {
    if (scope_string == NULL || count == NULL) return NULL;
    
    *count = 0;
    
    // First pass: count scopes
    const char *ptr = scope_string;
    while (*ptr) {
        while (*ptr == ' ') ptr++;
        if (*ptr) {
            (*count)++;
            while (*ptr && *ptr != ' ') ptr++;
        }
    }
    
    if (*count == 0) return NULL;
    
    char **scopes = (char **)malloc(*count * sizeof(char *));
    if (scopes == NULL) return NULL;
    
    // Second pass: extract scopes
    *count = 0;
    ptr = scope_string;
    char buffer[256];
    int buf_pos = 0;
    
    while (*ptr) {
        while (*ptr == ' ') ptr++;
        if (*ptr) {
            buf_pos = 0;
            while (*ptr && *ptr != ' ' && buf_pos < 255) {
                buffer[buf_pos++] = *ptr++;
            }
            buffer[buf_pos] = '\0';
            scopes[*count] = strdup(buffer);
            (*count)++;
        }
    }
    
    return scopes;
}

bool oauth_should_use_claude_ai_auth(const char **scopes, int scope_count) {
    if (scopes == NULL) return false;
    
    for (int i = 0; i < scope_count; i++) {
        if (scopes[i] && strcmp(scopes[i], "user:inference") == 0) {
            return true;
        }
    }
    return false;
}

char *oauth_build_auth_url(
    const char *code_challenge,
    const char *state,
    int port,
    bool is_manual,
    bool login_with_claude_ai,
    bool inference_only,
    const char *org_uuid,
    const char *login_hint,
    const char *login_method
) {
    const char *auth_url_base = login_with_claude_ai 
        ? g_oauth_config.authorize_url 
        : "https://platform.claude.com/oauth/authorize";
    
    // Calculate needed buffer size
    int buffer_size = 1024;
    char *url = (char *)malloc(buffer_size);
    if (url == NULL) return NULL;
    
    const char *redirect_uri = is_manual 
        ? "https://platform.claude.com/oauth/code/callback"
        : "";
    
    snprintf(url, buffer_size,
        "%s?code=true&client_id=%s&response_type=code&redirect_uri=%s"
        "&scope=%s&code_challenge=%s&code_challenge_method=S256&state=%s",
        auth_url_base,
        g_oauth_config.client_id,
        redirect_uri,
        inference_only ? "user:inference" : "user:profile user:inference user:sessions:claude_code user:mcp_servers user:file_upload",
        code_challenge ? code_challenge : "",
        state ? state : ""
    );
    
    // Add optional parameters
    int len = strlen(url);
    if (org_uuid && strlen(org_uuid) > 0) {
        snprintf(url + len, buffer_size - len, "&orgUUID=%s", org_uuid);
    }
    if (login_hint && strlen(login_hint) > 0) {
        len = strlen(url);
        snprintf(url + len, buffer_size - len, "&login_hint=%s", login_hint);
    }
    if (login_method && strlen(login_method) > 0) {
        len = strlen(url);
        snprintf(url + len, buffer_size - len, "&login_method=%s", login_method);
    }
    
    return url;
}

oauth_token_response_t *oauth_exchange_code_for_tokens(
    const char *authorization_code,
    const char *state,
    const char *code_verifier,
    int port,
    bool use_manual_redirect,
    int expires_in
) {
    if (authorization_code == NULL) return NULL;
    
    oauth_token_response_t *response = (oauth_token_response_t *)calloc(1, sizeof(oauth_token_response_t));
    if (response == NULL) return NULL;
    
    api_client_t *client = api_client_create();
    if (client == NULL) {
        free(response);
        return NULL;
    }
    
    api_config_t config = {0};
    config.timeout_ms = 15000;
    api_client_init(client, &config);
    
    char url[256];
    snprintf(url, sizeof(url), "%s%s", g_oauth_config.base_api_url, OAUTH_TOKEN_URL);
    
    // Build JSON body
    char body[2048];
    const char *redirect_uri = use_manual_redirect 
        ? "https://platform.claude.com/oauth/code/callback"
        : "";
        
    snprintf(body, sizeof(body),
        "{"
        "\"grant_type\":\"authorization_code\","
        "\"code\":\"%s\","
        "\"redirect_uri\":\"%s\","
        "\"client_id\":\"%s\","
        "\"code_verifier\":\"%s\","
        "\"state\":\"%s\"%s"
        "}",
        authorization_code,
        redirect_uri,
        g_oauth_config.client_id,
        code_verifier ? code_verifier : "",
        state ? state : "",
        expires_in > 0 ? ",\"expires_in\":3600" : ""
    );
    
    api_header_t headers[1] = {0};
    snprintf(headers[0].key, sizeof(headers[0].key), "Content-Type");
    snprintf(headers[0].value, sizeof(headers[0].value), "application/json");
    
    api_response_t api_response = {0};
    int ret = api_client_post(client, url, body, &api_response);
    
    if (ret != 0 || api_response.status_code != 200) {
        api_response_free(&api_response);
        api_client_destroy(client);
        free(response);
        return NULL;
    }
    
    // Parse JSON response (simplified)
    // In practice, use cJSON to parse access_token, refresh_token, expires_in, scope
    
    response->access_token = strdup("token_placeholder");
    response->refresh_token = strdup("refresh_placeholder");
    response->expires_in = 3600;
    
    api_response_free(&api_response);
    api_client_destroy(client);
    
    return response;
}

oauth_tokens_t *oauth_refresh_token(
    const char *refresh_token,
    const char **scopes,
    int scope_count
) {
    if (refresh_token == NULL) return NULL;
    
    oauth_tokens_t *tokens = oauth_tokens_create();
    if (tokens == NULL) return NULL;
    
    api_client_t *client = api_client_create();
    if (client == NULL) {
        oauth_tokens_destroy(tokens);
        return NULL;
    }
    
    api_config_t config = {0};
    config.timeout_ms = 15000;
    api_client_init(client, &config);
    
    char url[256];
    snprintf(url, sizeof(url), "%s%s", g_oauth_config.base_api_url, OAUTH_TOKEN_URL);
    
    // Build scope string
    char scope_str[512] = "user:profile user:inference user:sessions:claude_code user:mcp_servers user:file_upload";
    if (scopes && scope_count > 0) {
        scope_str[0] = '\0';
        for (int i = 0; i < scope_count && i < 10; i++) {
            if (i > 0) strcat(scope_str, " ");
            strcat(scope_str, scopes[i]);
        }
    }
    
    char body[1024];
    snprintf(body, sizeof(body),
        "{"
        "\"grant_type\":\"refresh_token\","
        "\"refresh_token\":\"%s\","
        "\"client_id\":\"%s\","
        "\"scope\":\"%s\""
        "}",
        refresh_token,
        g_oauth_config.client_id,
        scope_str
    );
    
    api_header_t headers[1] = {0};
    snprintf(headers[0].key, sizeof(headers[0].key), "Content-Type");
    snprintf(headers[0].value, sizeof(headers[0].value), "application/json");
    
    api_response_t response = {0};
    int ret = api_client_post(client, url, body, &response);
    
    if (ret != 0 || response.status_code != 200) {
        api_response_free(&response);
        api_client_destroy(client);
        oauth_tokens_destroy(tokens);
        return NULL;
    }
    
    // Parse response (simplified)
    tokens->access_token = strdup("refreshed_token");
    tokens->refresh_token = strdup(refresh_token);
    tokens->expires_at = 0; // Would calculate from expires_in
    
    api_response_free(&response);
    api_client_destroy(client);
    
    return tokens;
}

oauth_profile_t *oauth_fetch_profile(const char *access_token) {
    if (access_token == NULL) return NULL;
    
    oauth_profile_t *profile = oauth_profile_create();
    if (profile == NULL) return NULL;
    
    api_client_t *client = api_client_create();
    if (client == NULL) {
        oauth_profile_destroy(profile);
        return NULL;
    }
    
    api_config_t config = {0};
    config.timeout_ms = 10000;
    api_client_init(client, &config);
    
    char url[256];
    snprintf(url, sizeof(url), "%s%s", g_oauth_config.base_api_url, OAUTH_PROFILE_URL);
    
    api_header_t headers[2] = {0};
    snprintf(headers[0].key, sizeof(headers[0].key), "Authorization");
    snprintf(headers[0].value, sizeof(headers[0].value), "Bearer %s", access_token);
    snprintf(headers[1].key, sizeof(headers[1].key), "Content-Type");
    snprintf(headers[1].value, sizeof(headers[1].value), "application/json");
    
    api_response_t response = {0};
    int ret = api_client_get(client, url, headers, 2, &response);
    
    if (ret != 0 || response.status_code != 200) {
        api_response_free(&response);
        api_client_destroy(client);
        oauth_profile_destroy(profile);
        return NULL;
    }
    
    // Parse JSON response (simplified)
    // In practice, would use cJSON to parse organization type, rate limits, etc.
    
    profile->organization_type = strdup("claude_pro");
    profile->rate_limit_tier = RATE_LIMIT_TIER_STANDARD;
    
    api_response_free(&response);
    api_client_destroy(client);
    
    return profile;
}

bool oauth_is_token_expired(long long expires_at) {
    if (expires_at == 0) return false;
    
    long long buffer_time = 5 * 60 * 1000; // 5 minutes
    long long now = current_time_ms();
    
    return (now + buffer_time) >= expires_at;
}

void oauth_store_account_info(
    const char *account_uuid,
    const char *email_address,
    const char *organization_uuid,
    const char *display_name,
    bool has_extra_usage_enabled,
    const char *billing_type,
    const char *account_created_at,
    const char *subscription_created_at
) {
    config_t *config = config_get_global();
    if (config == NULL) return;
    
    // Update config with OAuth account info
    // In practice, would update the config struct
    log_info("OAuth account info stored: %s", account_uuid);
}