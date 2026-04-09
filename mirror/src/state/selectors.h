#ifndef CCODE_STATE_SELECTORS_H
#define CCODE_STATE_SELECTORS_H

#include "ccode/state/AppStateStore.h"

typedef enum {
  CCODE_ACTIVE_AGENT_LEADER,
  CCODE_ACTIVE_AGENT_VIEWED,
  CCODE_ACTIVE_AGENT_NAMED_AGENT
} ccode_active_agent_type_t;

typedef struct {
  ccode_active_agent_type_t type;
  const char *task_id;
} ccode_active_agent_for_input_t;

ccode_active_agent_for_input_t ccode_get_active_agent_for_input(const ccode_app_state_t *state);

#endif