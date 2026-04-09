#ifndef CCODE_MIRROR_INCLUDE_CCODE_BOOTSTRAP_STATE_H
#define CCODE_MIRROR_INCLUDE_CCODE_BOOTSTRAP_STATE_H

#include <stddef.h>
#include <time.h>

#define CCODE_BOOTSTRAP_PATH_MAX 1024
#define CCODE_SESSION_ID_LENGTH 37

typedef struct ccode_bootstrap_state {
  char original_cwd[CCODE_BOOTSTRAP_PATH_MAX];
  char project_root[CCODE_BOOTSTRAP_PATH_MAX];
  char cwd[CCODE_BOOTSTRAP_PATH_MAX];
  char session_id[CCODE_SESSION_ID_LENGTH];
  char client_type[32];
  time_t start_time_utc;
  time_t last_interaction_time_utc;
  int is_interactive;
} ccode_bootstrap_state_t;

int ccode_bootstrap_state_init(ccode_bootstrap_state_t *state);
void ccode_bootstrap_state_touch(ccode_bootstrap_state_t *state);
void ccode_bootstrap_state_set_interactive(ccode_bootstrap_state_t *state, int is_interactive);
const char *ccode_bootstrap_state_session_id(const ccode_bootstrap_state_t *state);
const char *ccode_bootstrap_state_cwd(const ccode_bootstrap_state_t *state);
const char *ccode_bootstrap_state_project_root(const ccode_bootstrap_state_t *state);

#endif
