#ifndef CCODE_APP_STATE_STORE_H
#define CCODE_APP_STATE_STORE_H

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
} ccode_app_state_t;

void ccode_app_state_init(ccode_app_state_t *state);
void ccode_print_app_state(const ccode_app_state_t *state);

#endif
