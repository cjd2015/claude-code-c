#include "ccode/app_state_reducer.h"

#include "ccode/utils/stddefs.h"

void ccode_on_change_app_state(
  ccode_app_state_t *state,
  const ccode_app_state_transition_t *transition
) {
  if (state == NULL || transition == NULL) {
    return;
  }

  if (transition->prompt_submitted) {
    state->prompt_count += 1;
  }

  if (transition->tool_suggested) {
    state->suggested_tool_count += 1;
    if (transition->suggested_tool != NULL && *transition->suggested_tool != '\0') {
      snprintf(
        state->last_suggested_tool,
        sizeof(state->last_suggested_tool),
        "%s",
        transition->suggested_tool
      );
      snprintf(state->expanded_view, sizeof(state->expanded_view), "%s", "tasks");
    }
  } else {
    state->last_suggested_tool[0] = '\0';
    snprintf(state->expanded_view, sizeof(state->expanded_view), "%s", "none");
  }

  state->transcript_messages = transition->transcript_messages;
}
