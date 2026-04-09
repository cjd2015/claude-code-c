#ifndef CCODE_BRIDGE_SESSION_RUNNER_H
#define CCODE_BRIDGE_SESSION_RUNNER_H

#include "ccode/bridge/types.h"
#include <stdbool.h>

typedef struct ccode_session_handle ccode_session_handle_t;

typedef void (*ccode_session_spawn_callback)(const char *session_id, const char *first_message);

typedef struct {
  char session_id[64];
  char sdk_url[512];
  char access_token[512];
  bool use_ccr_v2;
  int worker_epoch;
  ccode_session_spawn_callback on_first_user_message;
} ccode_session_spawn_opts_t;

ccode_session_handle_t *ccode_spawn_session(const ccode_session_spawn_opts_t *opts, const char *dir);
void ccode_session_kill(ccode_session_handle_t *handle);
void ccode_session_force_kill(ccode_session_handle_t *handle);
void ccode_session_write_stdin(ccode_session_handle_t *handle, const char *data);
void ccode_session_update_access_token(ccode_session_handle_t *handle, const char *token);
void ccode_session_handle_destroy(ccode_session_handle_t *handle);

#endif