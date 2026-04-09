#ifndef CCODE_MIRROR_INCLUDE_CCODE_STATE_APPSTATESTORE_H
#define CCODE_MIRROR_INCLUDE_CCODE_STATE_APPSTATESTORE_H

#include <stddef.h>

typedef struct ccode_app_state {
  int verbose;
  char permission_mode[16];
  char expanded_view[16];
  char main_loop_model[32];
  size_t prompt_count;
  size_t suggested_tool_count;
  size_t transcript_messages;
  char last_suggested_tool[64];
  char viewing_agent_task_id[64];
  int thinking_enabled;
  int prompt_suggestion_enabled;
} ccode_app_state_t;

void ccode_app_state_init(ccode_app_state_t *state);
void ccode_print_app_state(const ccode_app_state_t *state);

#endif
