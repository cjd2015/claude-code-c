#include "ccode/bridge/sessionRunner.h"
#include "ccode/app.h"
#include "cJSON.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#else

#endif

struct ccode_session_handle {
  char session_id[64];
  char access_token[512];
  char working_dir[1024];
  int pid;
  int running;
  time_t started_at;
};

static void generate_session_id(char *buf, size_t len) {
  time_t now = time(NULL);
  snprintf(buf, len, "sess_%lx", (unsigned long)now);
}

ccode_session_handle_t *ccode_spawn_session(const ccode_session_spawn_opts_t *opts, const char *dir) {
  ccode_session_handle_t *handle = (ccode_session_handle_t *)malloc(sizeof(ccode_session_handle_t));
  if (!handle) return NULL;
  
  memset(handle, 0, sizeof(*handle));
  generate_session_id(handle->session_id, sizeof(handle->session_id));
  
  if (opts && opts->session_id) {
    strncpy(handle->session_id, opts->session_id, sizeof(handle->session_id) - 1);
  }
  if (opts && opts->access_token) {
    strncpy(handle->access_token, opts->access_token, sizeof(handle->access_token) - 1);
  }
  if (dir) {
    strncpy(handle->working_dir, dir, sizeof(handle->working_dir) - 1);
  }
  
  handle->running = 1;
  handle->started_at = time(NULL);
  handle->pid = 0;
  
  return handle;
}

void ccode_session_kill(ccode_session_handle_t *handle) {
  if (handle) {
    handle->running = 0;
  }
}

void ccode_session_force_kill(ccode_session_handle_t *handle) {
  if (handle) {
    handle->running = 0;
#ifdef _WIN32
    if (handle->pid > 0) {
      TerminateProcess((HANDLE)handle->pid, 1);
    }
#endif
  }
}

void ccode_session_write_stdin(ccode_session_handle_t *handle, const char *data) {
  (void)handle;
  (void)data;
}

void ccode_session_update_access_token(ccode_session_handle_t *handle, const char *token) {
  if (handle && token) {
    strncpy(handle->access_token, token, sizeof(handle->access_token) - 1);
  }
}

void ccode_session_handle_destroy(ccode_session_handle_t *handle) {
  if (handle != NULL) {
    if (handle->running) {
      ccode_session_force_kill(handle);
    }
    free(handle);
  }
}