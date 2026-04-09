#ifndef USE_API_KEY_VERIFICATION_H
#define USE_API_KEY_VERIFICATION_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    VERIFICATION_STATUS_LOADING,
    VERIFICATION_STATUS_VALID,
    VERIFICATION_STATUS_INVALID,
    VERIFICATION_STATUS_MISSING,
    VERIFICATION_STATUS_ERROR
} verification_status_t;

typedef struct {
    verification_status_t status;
    char *error_message;
} api_key_verification_result_t;

api_key_verification_result_t *api_key_verification_create(void);
void api_key_verification_destroy(api_key_verification_result_t *result);
void api_key_verification_verify(api_key_verification_result_t *result);

bool is_anthropic_auth_enabled(void);
bool is_claude_ai_subscriber(void);

#endif