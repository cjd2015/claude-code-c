#include "ccode/context.h"

#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#define CCODE_PATH_SEP "\\"
#else

#define CCODE_PATH_SEP "/"
#endif

static int ccode_path_exists(const char *path) {
  struct _stat stat_buffer;
  return path != NULL && _stat(path, &stat_buffer) == 0;
}

static void ccode_format_current_date(char output[16]) {
  time_t now = time(NULL);
  struct tm local_time;

#ifdef _WIN32
  localtime_s(&local_time, &now);
#else
  localtime_r(&now, &local_time);
#endif

  snprintf(output, 16, "%04d-%02d-%02d",
           local_time.tm_year + 1900,
           local_time.tm_mon + 1,
           local_time.tm_mday);
}

static void ccode_detect_claude_md(
  const ccode_bootstrap_state_t *state,
  ccode_context_snapshot_t *snapshot
) {
  char candidate[CCODE_BOOTSTRAP_PATH_MAX];

  snprintf(candidate, sizeof(candidate), "%s%sCLAUDE.md",
           state->cwd,
           CCODE_PATH_SEP);
  if (ccode_path_exists(candidate)) {
    snprintf(snapshot->claude_md_path, sizeof(snapshot->claude_md_path), "%s", candidate);
    snapshot->has_claude_md = 1;
    return;
  }

  snprintf(candidate, sizeof(candidate), "%s%s.claude%sCLAUDE.md",
           state->cwd,
           CCODE_PATH_SEP,
           CCODE_PATH_SEP);
  if (ccode_path_exists(candidate)) {
    snprintf(snapshot->claude_md_path, sizeof(snapshot->claude_md_path), "%s", candidate);
    snapshot->has_claude_md = 1;
  }
}

int ccode_context_collect(
  const ccode_bootstrap_state_t *state,
  ccode_context_snapshot_t *snapshot
) {
  char git_candidate[CCODE_BOOTSTRAP_PATH_MAX];

  if (state == NULL || snapshot == NULL) {
    return 1;
  }

  memset(snapshot, 0, sizeof(*snapshot));
  ccode_format_current_date(snapshot->current_date);
  snprintf(snapshot->cwd, sizeof(snapshot->cwd), "%s", state->cwd);
  snprintf(snapshot->project_root, sizeof(snapshot->project_root), "%s", state->project_root);
  snprintf(snapshot->session_id, sizeof(snapshot->session_id), "%s", state->session_id);

  snprintf(git_candidate, sizeof(git_candidate), "%s%s.git",
           state->cwd,
           CCODE_PATH_SEP);
  snapshot->is_git_repo = ccode_path_exists(git_candidate);

  ccode_detect_claude_md(state, snapshot);
  return 0;
}

void ccode_print_context_snapshot(const ccode_context_snapshot_t *snapshot) {
  if (snapshot == NULL) {
    return;
  }

  printf("context snapshot\n");
  printf("  date         : %s\n", snapshot->current_date);
  printf("  cwd          : %s\n", snapshot->cwd);
  printf("  project_root : %s\n", snapshot->project_root);
  printf("  session_id   : %s\n", snapshot->session_id);
  printf("  git_repo     : %s\n", snapshot->is_git_repo ? "yes" : "no");
  printf("  claude_md    : %s\n",
         snapshot->has_claude_md ? snapshot->claude_md_path : "(not found)");
}
