#include "ccode/app_state_store.h"

#include "ccode/utils/stddefs.h"

void ccode_app_state_init(ccode_app_state_t *state) {
  if (state == NULL) {
    return;
  }

  memset(state, 0, sizeof(*state));
  snprintf(state->permission_mode, sizeof(state->permission_mode), "%s", "default");
  snprintf(state->expanded_view, sizeof(state->expanded_view), "%s", "none");
  snprintf(state->main_loop_model, sizeof(state->main_loop_model), "%s", "stub");
}

void ccode_print_app_state(const ccode_app_state_t *state) {
  if (state == NULL) {
    return;
  }

  printf("app state\n");
  printf("  verbose            : %s\n", state->verbose ? "true" : "false");
  printf("  permission_mode    : %s\n", state->permission_mode);
  printf("  expanded_view      : %s\n", state->expanded_view);
  printf("  main_loop_model    : %s\n", state->main_loop_model);
  printf("  prompt_count       : %zu\n", state->prompt_count);
  printf("  tool_suggestions   : %zu\n", state->suggested_tool_count);
  printf("  transcript_msgs    : %zu\n", state->transcript_messages);
  printf("  last_suggested_tool: %s\n",
         state->last_suggested_tool[0] != '\0' ? state->last_suggested_tool : "(none)");
}
