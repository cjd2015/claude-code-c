#include "ccode/bridge/jwtUtils.h"
#include "ccode/utils/stddefs.h"

struct ccode_token_refresh_scheduler {
  ccode_get_access_token_fn get_access_token;
  ccode_on_refresh_fn on_refresh;
  char label[64];
};

ccode_token_refresh_scheduler_t *ccode_create_token_refresh_scheduler(
  ccode_get_access_token_fn get_access_token,
  ccode_on_refresh_fn on_refresh,
  const char *label
) {
  ccode_token_refresh_scheduler_t *scheduler = malloc(sizeof(ccode_token_refresh_scheduler_t));
  if (scheduler == NULL) return NULL;
  
  scheduler->get_access_token = get_access_token;
  scheduler->on_refresh = on_refresh;
  if (label != NULL) {
    size_t len = strlen(label);
    if (len >= sizeof(scheduler->label)) len = sizeof(scheduler->label) - 1;
    memcpy(scheduler->label, label, len);
    scheduler->label[len] = '\0';
  } else {
    scheduler->label[0] = '\0';
  }
  
  return scheduler;
}

void ccode_token_refresh_scheduler_destroy(ccode_token_refresh_scheduler_t *scheduler) {
  if (scheduler != NULL) {
    free(scheduler);
  }
}

void ccode_token_refresh_schedule(ccode_token_refresh_scheduler_t *scheduler, const char *session_id, const char *token) {
  (void)scheduler;
  (void)session_id;
  (void)token;
}

void ccode_token_refresh_schedule_from_expires_in(ccode_token_refresh_scheduler_t *scheduler, const char *session_id, int expires_in_seconds) {
  (void)scheduler;
  (void)session_id;
  (void)expires_in_seconds;
}

void ccode_token_refresh_cancel(ccode_token_refresh_scheduler_t *scheduler, const char *session_id) {
  (void)scheduler;
  (void)session_id;
}

void ccode_token_refresh_cancel_all(ccode_token_refresh_scheduler_t *scheduler) {
  (void)scheduler;
}

int ccode_decode_jwt_payload(const char *token, char *output, size_t output_size) {
  (void)token;
  (void)output;
  (void)output_size;
  return -1;
}

int ccode_decode_jwt_expiry(const char *token, long *expiry) {
  (void)token;
  (void)expiry;
  return -1;
}