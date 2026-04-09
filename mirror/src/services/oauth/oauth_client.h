#ifndef OAUTH_CLIENT_H
#define OAUTH_CLIENT_H

#include "oauth_types.h"
#include "oauth_crypto.h"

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
);

oauth_token_response_t *oauth_exchange_code_for_tokens(
    const char *authorization_code,
    const char *state,
    const char *code_verifier,
    int port,
    bool use_manual_redirect,
    int expires_in
);

oauth_tokens_t *oauth_refresh_token(
    const char *refresh_token,
    const char **scopes,
    int scope_count
);

oauth_profile_t *oauth_fetch_profile(const char *access_token);

bool oauth_is_token_expired(long long expires_at);

void oauth_store_account_info(
    const char *account_uuid,
    const char *email_address,
    const char *organization_uuid,
    const char *display_name,
    bool has_extra_usage_enabled,
    const char *billing_type,
    const char *account_created_at,
    const char *subscription_created_at
);

char **oauth_parse_scopes(const char *scope_string, int *count);

bool oauth_should_use_claude_ai_auth(const char **scopes, int scope_count);

#endif