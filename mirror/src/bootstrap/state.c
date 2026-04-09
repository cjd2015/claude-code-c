#include "ccode/bootstrap_state.h"

#include "ccode/utils/stddefs.h"
#include <inttypes.h>

#ifdef _WIN32

#define CCODE_GETCWD _getcwd
#else

#define CCODE_GETCWD getcwd
#endif

static unsigned long ccode_bootstrap_seed(const void *pointer) {
  unsigned long value = (unsigned long)(size_t)pointer;
  value ^= (unsigned long)time(NULL);
  value ^= (unsigned long)clock();
  return value;
}

static void ccode_bootstrap_generate_session_id(
  const ccode_bootstrap_state_t *state,
  char output[CCODE_SESSION_ID_LENGTH]
) {
  uint64_t a = (uint64_t)ccode_bootstrap_seed(state);
  uint64_t b = a * 1103515245ULL + 12345ULL;
  uint64_t c = b * 1103515245ULL + 12345ULL;
  uint64_t d = c * 1103515245ULL + 12345ULL;

  snprintf(
    output,
    CCODE_SESSION_ID_LENGTH,
    "%08" PRIx64 "-%04" PRIx64 "-%04" PRIx64 "-%04" PRIx64 "-%012" PRIx64,
    a & 0xffffffffULL,
    b & 0xffffULL,
    c & 0xffffULL,
    d & 0xffffULL,
    (a ^ b ^ c ^ d) & 0xffffffffffffULL
  );
}

int ccode_bootstrap_state_init(ccode_bootstrap_state_t *state) {
  char cwd[CCODE_BOOTSTRAP_PATH_MAX];

  if (state == NULL) {
    return 1;
  }

  memset(state, 0, sizeof(*state));
  if (CCODE_GETCWD(cwd, sizeof(cwd)) == NULL) {
    return 1;
  }

  snprintf(state->original_cwd, sizeof(state->original_cwd), "%s", cwd);
  snprintf(state->project_root, sizeof(state->project_root), "%s", cwd);
  snprintf(state->cwd, sizeof(state->cwd), "%s", cwd);
  snprintf(state->client_type, sizeof(state->client_type), "%s", "cli");
  state->start_time_utc = time(NULL);
  state->last_interaction_time_utc = state->start_time_utc;
  state->is_interactive = 0;
  ccode_bootstrap_generate_session_id(state, state->session_id);
  return 0;
}

void ccode_bootstrap_state_touch(ccode_bootstrap_state_t *state) {
  if (state == NULL) {
    return;
  }

  state->last_interaction_time_utc = time(NULL);
}

void ccode_bootstrap_state_set_interactive(ccode_bootstrap_state_t *state, int is_interactive) {
  if (state == NULL) {
    return;
  }

  state->is_interactive = is_interactive != 0;
}

const char *ccode_bootstrap_state_session_id(const ccode_bootstrap_state_t *state) {
  if (state == NULL) {
    return "";
  }

  return state->session_id;
}

const char *ccode_bootstrap_state_cwd(const ccode_bootstrap_state_t *state) {
  if (state == NULL) {
    return "";
  }

  return state->cwd;
}

const char *ccode_bootstrap_state_project_root(const ccode_bootstrap_state_t *state) {
  if (state == NULL) {
    return "";
  }

  return state->project_root;
}
