#ifndef CCODE_APP_STATE_REDUCER_H
#define CCODE_APP_STATE_REDUCER_H

#include <stddef.h>

#include "ccode/app_state_store.h"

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
