#ifndef CCODE_MIRROR_INCLUDE_CCODE_QUERYENGINE_H
#define CCODE_MIRROR_INCLUDE_CCODE_QUERYENGINE_H

#include <stddef.h>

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
} ccode_query_engine_t;

void ccode_query_engine_init(ccode_query_engine_t *engine);
void ccode_query_engine_shutdown(ccode_query_engine_t *engine);
int ccode_query_engine_submit(
  ccode_query_engine_t *engine,
  const char *prompt,
  size_t command_count,
  size_t tool_count
);
size_t ccode_query_engine_message_count(const ccode_query_engine_t *engine);
const ccode_message_t *ccode_query_engine_messages(const ccode_query_engine_t *engine);
const char *ccode_message_role_name(ccode_message_role_t role);

#endif
