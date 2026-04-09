#ifndef CCODE_BRIDGE_JWT_UTILS_H
#define CCODE_BRIDGE_JWT_UTILS_H

#include <stddef.h>

#define TOKEN_REFRESH_BUFFER_MS (5 * 60 * 1000)
#define FALLBACK_REFRESH_INTERVAL_MS (30 * 60 * 1000)
#define MAX_REFRESH_FAILURES 3
#define REFRESH_RETRY_DELAY_MS 60000

typedef struct ccode_token_refresh_scheduler ccode_token_refresh_scheduler_t;

typedef const char *(*ccode_get_access_token_fn)(void);
typedef void (*ccode_on_refresh_fn)(const char *session_id, const char *oauth_token);

ccode_token_refresh_scheduler_t *ccode_create_token_refresh_scheduler(
  ccode_get_access_token_fn get_access_token,
  ccode_on_refresh_fn on_refresh,
  const char *label
);

void ccode_token_refresh_scheduler_destroy(ccode_token_refresh_scheduler_t *scheduler);

void ccode_token_refresh_schedule(ccode_token_refresh_scheduler_t *scheduler, const char *session_id, const char *token);
void ccode_token_refresh_schedule_from_expires_in(ccode_token_refresh_scheduler_t *scheduler, const char *session_id, int expires_in_seconds);
void ccode_token_refresh_cancel(ccode_token_refresh_scheduler_t *scheduler, const char *session_id);
void ccode_token_refresh_cancel_all(ccode_token_refresh_scheduler_t *scheduler);

int ccode_decode_jwt_payload(const char *token, char *output, size_t output_size);
int ccode_decode_jwt_expiry(const char *token, long *expiry);

#endif