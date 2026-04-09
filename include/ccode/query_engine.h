#ifndef CCODE_QUERY_ENGINE_H
#define CCODE_QUERY_ENGINE_H

#include <stddef.h>

#include "ccode/query.h"
#include "ccode/bootstrap_state.h"
#include "ccode/cost_tracker.h"
#include "ccode/context.h"

struct ccode_app;

typedef enum ccode_message_role {
  CCODE_MESSAGE_ROLE_SYSTEM = 0,
  CCODE_MESSAGE_ROLE_USER = 1,
  CCODE_MESSAGE_ROLE_ASSISTANT = 2
} ccode_message_role_t;

typedef struct ccode_message {
  ccode_message_role_t role;
  char *content;
} ccode_message_t;

typedef struct ccode_query_engine {
  size_t submitted_turns;
  ccode_message_t *messages;
  size_t message_count;
  size_t message_capacity;
  ccode_cost_tracker_t cost_tracker;
  ccode_query_action_t last_action;
  char last_selected_tool[64];
  int last_reply_used_provider;
} ccode_query_engine_t;

void ccode_query_engine_init(ccode_query_engine_t *engine);
int ccode_query_engine_add_message(
  ccode_query_engine_t *engine,
  ccode_message_role_t role,
  const char *content
);
void ccode_query_engine_reset(ccode_query_engine_t *engine);
void ccode_query_engine_shutdown(ccode_query_engine_t *engine);
int ccode_query_engine_submit(
  ccode_query_engine_t *engine,
  struct ccode_app *app,
  const ccode_bootstrap_state_t *state,
  const ccode_context_snapshot_t *context,
  const char *prompt,
  size_t command_count,
  size_t tool_count
);
size_t ccode_query_engine_message_count(const ccode_query_engine_t *engine);
const ccode_message_t *ccode_query_engine_messages(const ccode_query_engine_t *engine);
const char *ccode_message_role_name(ccode_message_role_t role);

#endif
