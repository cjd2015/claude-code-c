#ifndef OAUTH_SERVICE_H
#define OAUTH_SERVICE_H

#include "oauth_types.h"
#include "oauth_crypto.h"
#include "oauth_client.h"
#include <stdbool.h>
#include <stdint.h>

typedef void (*oauth_auth_url_handler_t)(const char *url, const char *automatic_url, void *user_data);
typedef void (*oauth_success_handler_t)(oauth_tokens_t *tokens, void *user_data);
typedef void (*oauth_error_handler_t)(const char *error, void *user_data);

typedef struct oauth_service oauth_service_t;

oauth_service_t *oauth_service_create(void);
void oauth_service_destroy(oauth_service_t *service);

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
);

void oauth_service_handle_manual_code(
    oauth_service_t *service,
    const char *authorization_code,
    const char *state
);

void oauth_service_cleanup(oauth_service_t *service);

typedef struct {
    int port;
    bool active;
    char *expected_state;
} oauth_auth_code_listener_t;

oauth_auth_code_listener_t *oauth_auth_code_listener_create(const char *callback_path);
void oauth_auth_code_listener_destroy(oauth_auth_code_listener_t *listener);
int oauth_auth_code_listener_start(oauth_auth_code_listener_t *listener, int port);
void oauth_auth_code_listener_close(oauth_auth_code_listener_t *listener);
bool oauth_auth_code_listener_has_pending_response(oauth_auth_code_listener_t *listener);
void oauth_auth_code_listener_handle_success(oauth_auth_code_listener_t *listener, const char **scopes, int scope_count);
void oauth_auth_code_listener_handle_error(oauth_auth_code_listener_t *listener);

#endif