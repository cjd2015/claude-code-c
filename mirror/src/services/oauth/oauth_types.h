#ifndef OAUTH_TYPES_H
#define OAUTH_TYPES_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    OAUTH_SUCCESS,
    OAUTH_ERROR_NETWORK,
    OAUTH_ERROR_AUTH,
    OAUTH_ERROR_TIMEOUT,
    OAUTH_ERROR_INVALID_REQUEST,
    OAUTH_ERROR_SERVER
} oauth_error_t;

typedef enum {
    SUBSCRIPTION_NONE,
    SUBSCRIPTION_PRO,
    SUBSCRIPTION_MAX,
    SUBSCRIPTION_TEAM,
    SUBSCRIPTION_ENTERPRISE
} oauth_subscription_type_t;

typedef enum {
    RATE_LIMIT_TIER_STANDARD,
    RATE_LIMIT_TIER_HIGH,
    RATE_LIMIT_TIER_PREMIUM
} oauth_rate_limit_tier_t;

typedef struct {
    char *access_token;
    char *refresh_token;
    long long expires_at;
    char **scopes;
    int scope_count;
    oauth_subscription_type_t subscription_type;
    oauth_rate_limit_tier_t rate_limit_tier;
    char *account_uuid;
    char *email_address;
    char *organization_uuid;
} oauth_tokens_t;

typedef struct {
    char *code;
    char *state;
    char *redirect_uri;
    char *client_id;
    char *code_verifier;
} oauth_authorization_request_t;

typedef struct {
    char *access_token;
    char *refresh_token;
    int expires_in;
    char *scope;
    char *account_uuid;
    char *email_address;
    char *organization_uuid;
} oauth_token_response_t;

typedef struct {
    char *display_name;
    char *email;
    char *account_uuid;
    char *organization_uuid;
    char *organization_type;
    oauth_rate_limit_tier_t rate_limit_tier;
    bool has_extra_usage_enabled;
    char *billing_type;
    char *account_created_at;
    char *subscription_created_at;
} oauth_profile_t;

oauth_tokens_t *oauth_tokens_create(void);
void oauth_tokens_destroy(oauth_tokens_t *tokens);
oauth_profile_t *oauth_profile_create(void);
void oauth_profile_destroy(oauth_profile_t *profile);

char *oauth_generate_code_verifier(void);
char *oauth_generate_code_challenge(const char *verifier);
char *oauth_generate_state(void);

#endif