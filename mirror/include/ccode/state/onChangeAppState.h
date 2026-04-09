#ifndef CCODE_MIRROR_INCLUDE_CCODE_STATE_ONCHANGEAPPSTATE_H
#define CCODE_MIRROR_INCLUDE_CCODE_STATE_ONCHANGEAPPSTATE_H

#include <stddef.h>

#include "ccode/state/AppStateStore.h"

typedef struct ccode_app_state_transition {
  int prompt_submitted;
  int tool_suggested;
  const char *suggested_tool;
  size_t transcript_messages;
} ccode_app_state_transition_t;

void ccode_on_change_app_state(
  ccode_app_state_t *state,
  const ccode_app_state_transition_t *transition
);

#endif
