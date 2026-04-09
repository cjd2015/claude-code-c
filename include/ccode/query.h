#ifndef CCODE_QUERY_H
#define CCODE_QUERY_H

#include <stddef.h>

#include "ccode/tool.h"

typedef enum ccode_query_action {
  CCODE_QUERY_ACTION_REPLY = 0,
  CCODE_QUERY_ACTION_SUGGEST_TOOL = 1
} ccode_query_action_t;

typedef struct ccode_query_request {
  const char *prompt;
  const char *session_id;
  const char *cwd;
  const char *current_date;
  const char *claude_md_path;
  const char *last_assistant_message;
  const char *last_tool_name;
  const char *last_tool_payload;
  const char *last_tool_output;
  int is_git_repo;
  int has_claude_md;
  size_t command_count;
  size_t tool_count;
  size_t transcript_message_count;
} ccode_query_request_t;

typedef struct ccode_query_result {
  ccode_query_action_t action;
  const ccode_tool_t *selected_tool;
  char *assistant_text;
  char *tool_payload;
  int should_auto_execute;
  int should_query_provider;
} ccode_query_result_t;

const char *ccode_query_action_name(ccode_query_action_t action);
int ccode_query_run(
  const ccode_query_request_t *request,
  ccode_query_result_t *result
);
void ccode_query_result_dispose(ccode_query_result_t *result);

#endif
