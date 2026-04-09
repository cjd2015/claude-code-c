#ifndef CCODE_MIRROR_INCLUDE_CCODE_CONTEXT_H
#define CCODE_MIRROR_INCLUDE_CCODE_CONTEXT_H

#include "ccode/bootstrap/state.h"

typedef struct ccode_context_snapshot {
  char current_date[16];
  char cwd[CCODE_BOOTSTRAP_PATH_MAX];
  char project_root[CCODE_BOOTSTRAP_PATH_MAX];
  char session_id[CCODE_SESSION_ID_LENGTH];
  char claude_md_path[CCODE_BOOTSTRAP_PATH_MAX];
  int is_git_repo;
  int has_claude_md;
} ccode_context_snapshot_t;

int ccode_context_collect(
  const ccode_bootstrap_state_t *state,
  ccode_context_snapshot_t *snapshot
);
void ccode_print_context_snapshot(const ccode_context_snapshot_t *snapshot);

#endif
