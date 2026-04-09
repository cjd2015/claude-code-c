#include <string.h>
#include <stdlib.h>

#include "ccode/app.h"
#include "ccode/generated/manifest_stats.h"
#include "ccode/query.h"
#include "ccode/tool.h"

#include "ccode/utils/stddefs.h"

static char *ccode_duplicate_text(const char *text) {
  size_t length;
  char *copy;

  if (text == NULL) {
    return NULL;
  }

  length = strlen(text);
  copy = (char *)malloc(length + 1);
  if (copy == NULL) {
    return NULL;
  }

  memcpy(copy, text, length + 1);
  return copy;
}

static int ccode_parse_tool_directive(
  const char *text,
  char *tool_name,
  size_t tool_name_size,
  char *tool_payload,
  size_t tool_payload_size
);
static int ccode_query_engine_append_message(
  ccode_query_engine_t *engine,
  ccode_message_role_t role,
  const char *content
);
static char *ccode_tool_result_message(
  const char *tool_name,
  const char *payload,
  const ccode_tool_result_t *tool_result
);
static char *ccode_tool_followup_message(
  const char *tool_name,
  const ccode_tool_result_t *tool_result
);

static const char *ccode_provider_role_for_message(const ccode_message_t *message) {
  if (message == NULL) {
    return "user";
  }

  switch (message->role) {
    case CCODE_MESSAGE_ROLE_SYSTEM:
      return "system";
    case CCODE_MESSAGE_ROLE_USER:
      return "user";
    case CCODE_MESSAGE_ROLE_ASSISTANT:
      return "assistant";
    default:
      return "user";
  }
}

static int ccode_query_engine_provider_reply(
  const ccode_query_engine_t *engine,
  const ccode_provider_state_t *provider_state,
  ccode_provider_response_t *provider_response
) {
  ccode_provider_message_t *provider_messages;
  size_t i;
  int rc;

  if (engine == NULL || provider_state == NULL || provider_response == NULL) {
    return 1;
  }

  if (!provider_state->enabled) {
    return 1;
  }

  provider_messages = (ccode_provider_message_t *)calloc(
    engine->message_count,
    sizeof(ccode_provider_message_t)
  );
  if (provider_messages == NULL) {
    return 1;
  }

  for (i = 0; i < engine->message_count; ++i) {
    provider_messages[i].role = ccode_provider_role_for_message(&engine->messages[i]);
    provider_messages[i].content = engine->messages[i].content != NULL
      ? engine->messages[i].content
      : "";
  }

  rc = ccode_provider_stream_chat(
    provider_state,
    provider_messages,
    engine->message_count,
    provider_response,
    1
  );
  free(provider_messages);
  return rc;
}

static int ccode_process_provider_recursion(
  ccode_query_engine_t *engine,
  struct ccode_app *app,
  const ccode_provider_state_t *provider_state
) {
  ccode_provider_response_t provider_response;
  char provider_tool_name[64];
  char provider_tool_payload[1024];
  int depth;

  memset(&provider_response, 0, sizeof(provider_response));

  for (depth = 0; depth < 3; ++depth) {
    char *tool_message;
    char *followup_message;
    ccode_tool_result_t tool_result;

    if (ccode_query_engine_provider_reply(engine, provider_state, &provider_response) != 0 ||
        provider_response.text == NULL) {
      if (provider_response.error[0] != '\0') {
        fprintf(stderr, "[query-engine] provider_error=%s\n", provider_response.error);
      }
      ccode_provider_response_dispose(&provider_response);
      return 1;
    }

    if (!ccode_parse_tool_directive(
          provider_response.text,
          provider_tool_name,
          sizeof(provider_tool_name),
          provider_tool_payload,
          sizeof(provider_tool_payload)
        )) {
      if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_ASSISTANT, provider_response.text) != 0) {
        ccode_provider_response_dispose(&provider_response);
        return 1;
      }
      ccode_provider_response_dispose(&provider_response);
      return 0;
    }

    printf("[query-engine] provider_tool_directive=%s payload=%s depth=%d\n",
           provider_tool_name,
           provider_tool_payload,
           depth + 1);

    if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_ASSISTANT, provider_response.text) != 0) {
      ccode_provider_response_dispose(&provider_response);
      return 1;
    }
    ccode_provider_response_dispose(&provider_response);

    memset(&tool_result, 0, sizeof(tool_result));
    if (ccode_execute_tool(app, provider_tool_name, provider_tool_payload, &tool_result, 1) != 0) {
      fprintf(stderr, "[query-engine] provider_tool_failed=%s\n", provider_tool_name);
      if (tool_result.output == NULL) {
        tool_result.output = ccode_duplicate_text("Tool execution failed.");
      }
      tool_result.success = 0;
      if (tool_result.exit_code == 0) {
        tool_result.exit_code = 1;
      }
    }

    tool_message = ccode_tool_result_message(
      provider_tool_name,
      provider_tool_payload,
      &tool_result
    );
    if (tool_message != NULL) {
      ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_SYSTEM, tool_message);
      free(tool_message);
    }

    if (!tool_result.success) {
      followup_message = ccode_tool_followup_message(provider_tool_name, &tool_result);
      if (followup_message != NULL) {
        ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_ASSISTANT, followup_message);
        free(followup_message);
      }
      ccode_tool_result_dispose(&tool_result);
      return 0;
    }

    ccode_tool_result_dispose(&tool_result);
  }

  if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_ASSISTANT, "Provider recursion limit reached.") != 0) {
    return 1;
  }

  return 0;
}

static void ccode_free_message(ccode_message_t *message) {
  if (message == NULL) {
    return;
  }

  free(message->content);
  message->content = NULL;
}

static int ccode_parse_tool_directive(
  const char *text,
  char *tool_name,
  size_t tool_name_size,
  char *tool_payload,
  size_t tool_payload_size
) {
  const char *start;
  const char *separator;
  const char *end;
  size_t tool_length;
  size_t payload_length;

  if (text == NULL || tool_name == NULL || tool_payload == NULL) {
    return 0;
  }

  tool_name[0] = '\0';
  tool_payload[0] = '\0';

  start = strstr(text, "[[TOOL:");
  if (start == NULL) {
    return 0;
  }
  start += 7;

  separator = strchr(start, '|');
  end = strstr(start, "]]");
  if (separator == NULL || end == NULL || separator > end) {
    return 0;
  }

  tool_length = (size_t)(separator - start);
  payload_length = (size_t)(end - separator - 1);
  if (tool_length == 0 || tool_length >= tool_name_size) {
    return 0;
  }
  if (payload_length >= tool_payload_size) {
    payload_length = tool_payload_size - 1;
  }

  memcpy(tool_name, start, tool_length);
  tool_name[tool_length] = '\0';
  memcpy(tool_payload, separator + 1, payload_length);
  tool_payload[payload_length] = '\0';
  return 1;
}

static const ccode_message_t *ccode_find_latest_message_by_role(
  const ccode_query_engine_t *engine,
  ccode_message_role_t role
) {
  size_t i;

  if (engine == NULL || engine->message_count == 0) {
    return NULL;
  }

  for (i = engine->message_count; i > 0; --i) {
    if (engine->messages[i - 1].role == role) {
      return &engine->messages[i - 1];
    }
  }

  return NULL;
}

static const ccode_message_t *ccode_find_latest_tool_result_message(
  const ccode_query_engine_t *engine
) {
  size_t i;

  if (engine == NULL || engine->message_count == 0) {
    return NULL;
  }

  for (i = engine->message_count; i > 0; --i) {
    const ccode_message_t *message = &engine->messages[i - 1];

    if (message->role == CCODE_MESSAGE_ROLE_SYSTEM &&
        message->content != NULL &&
        strncmp(message->content, "[tool-result] ", 14) == 0) {
      return message;
    }
  }

  return NULL;
}

static void ccode_extract_tool_result_field(
  const char *content,
  const char *field_name,
  char *buffer,
  size_t buffer_size
) {
  const char *field_start;
  const char *field_end;
  size_t field_name_length;
  size_t length;

  if (buffer == NULL || buffer_size == 0) {
    return;
  }

  buffer[0] = '\0';
  if (content == NULL || field_name == NULL) {
    return;
  }

  field_start = strstr(content, field_name);
  if (field_start == NULL) {
    return;
  }

  field_name_length = strlen(field_name);
  field_start += field_name_length;
  field_end = strchr(field_start, ' ');
  if (field_end == NULL) {
    field_end = strchr(field_start, '\n');
  }
  if (field_end == NULL) {
    field_end = field_start + strlen(field_start);
  }

  length = (size_t)(field_end - field_start);
  if (length >= buffer_size) {
    length = buffer_size - 1;
  }

  memcpy(buffer, field_start, length);
  buffer[length] = '\0';
}

static void ccode_extract_tool_result_output(
  const char *content,
  char *buffer,
  size_t buffer_size
) {
  const char *body;
  size_t length;

  if (buffer == NULL || buffer_size == 0) {
    return;
  }

  buffer[0] = '\0';
  if (content == NULL) {
    return;
  }

  body = strchr(content, '\n');
  if (body == NULL) {
    return;
  }
  body += 1;

  length = strlen(body);
  if (length >= buffer_size) {
    length = buffer_size - 1;
  }

  memcpy(buffer, body, length);
  buffer[length] = '\0';
}

static char *ccode_tool_result_message(
  const char *tool_name,
  const char *payload,
  const ccode_tool_result_t *tool_result
) {
  const char *safe_tool_name = tool_name != NULL ? tool_name : "(unknown)";
  const char *safe_payload = payload != NULL ? payload : "";
  const char *safe_output = (tool_result != NULL && tool_result->output != NULL)
    ? tool_result->output
    : "(no output)";
  size_t output_length = strlen(safe_output);
  size_t capped_output_length = output_length > 2048 ? 2048 : output_length;
  size_t needed = strlen(safe_tool_name) + strlen(safe_payload) + capped_output_length + 160;
  char *message = (char *)malloc(needed);

  if (message == NULL) {
    return NULL;
  }

  snprintf(
    message,
    needed,
    "[tool-result] name=%s payload=%s success=%s exit_code=%d\n%s%s",
    safe_tool_name,
    safe_payload,
    (tool_result != NULL && tool_result->success) ? "true" : "false",
    tool_result != NULL ? tool_result->exit_code : 1,
    safe_output,
    output_length > capped_output_length ? "\n... (tool result message truncated)" : ""
  );

  if (output_length > capped_output_length) {
    message[strlen(message) - strlen("\n... (tool result message truncated)")] = '\0';
    snprintf(
      message,
      needed,
      "[tool-result] name=%s payload=%s success=%s exit_code=%d\n%.*s\n... (tool result message truncated)",
      safe_tool_name,
      safe_payload,
      (tool_result != NULL && tool_result->success) ? "true" : "false",
      tool_result != NULL ? tool_result->exit_code : 1,
      (int)capped_output_length,
      safe_output
    );
  }

  return message;
}

static char *ccode_tool_followup_message(
  const char *tool_name,
  const ccode_tool_result_t *tool_result
) {
  const char *safe_tool_name = tool_name != NULL ? tool_name : "(unknown)";
  const char *safe_output = (tool_result != NULL && tool_result->output != NULL)
    ? tool_result->output
    : "(no output)";
  const char *first_newline = strchr(safe_output, '\n');
  const char *body = first_newline != NULL ? first_newline + 1 : safe_output;
  const char *preview_source = body != NULL && *body != '\0' ? body : safe_output;
  if (strncmp(preview_source, "[tool-runtime] ", 15) == 0) {
    preview_source += 15;
  }
  while (*preview_source == '\n' || *preview_source == '\r') {
    preview_source++;
  }
  size_t output_length = strlen(preview_source);
  size_t preview_length = output_length > 240 ? 240 : output_length;
  size_t result_count = 0;
  const char *cursor = body;
  size_t needed = strlen(safe_tool_name) + preview_length + 160;
  char *message = (char *)malloc(needed);
  char *path = NULL;
  char *path_end = NULL;
  char *title = NULL;
  char *url_line = NULL;
  char *status_line = NULL;

  if (message == NULL) {
    return NULL;
  }

  if (tool_result != NULL && !tool_result->success) {
    snprintf(
      message,
      needed,
      "Auto-execution of %s failed. %.*s%s",
      safe_tool_name,
      (int)preview_length,
      preview_source,
      output_length > preview_length ? "\n... (preview truncated)" : ""
    );
    return message;
  }

  while (cursor != NULL && *cursor != '\0') {
    if (*cursor == '[' && cursor[1] >= '0' && cursor[1] <= '9') {
      result_count += 1;
    }
    cursor = strchr(cursor, '\n');
    if (cursor != NULL) {
      cursor += 1;
    }
  }

  if (strcmp(safe_tool_name, "glob") == 0 || strcmp(safe_tool_name, "grep") == 0 || strcmp(safe_tool_name, "web-search") == 0) {
    snprintf(
      message,
      needed,
      "Auto-executed %s successfully. Matched %zu result%s.",
      safe_tool_name,
      result_count,
      result_count == 1 ? "" : "s"
    );
    return message;
  }

  if (strcmp(safe_tool_name, "file-read") == 0) {
    const char *path_marker = strstr(safe_output, "path=");
    const char *content_start = strchr(safe_output, '\n');

    if (path_marker != NULL) {
      path_marker += 5;
      path_end = strchr(path_marker, '\n');
      if (path_end != NULL) {
        path = ccode_duplicate_text(path_marker);
        if (path != NULL) {
          path[path_end - path_marker] = '\0';
        }
      }
    }

    if (content_start != NULL) {
      content_start += 1;
      while (*content_start == '\n' || *content_start == '\r') {
        content_start++;
      }
      title = ccode_duplicate_text(content_start);
      if (title != NULL) {
        char *line_end = strchr(title, '\n');
        if (line_end != NULL) {
          *line_end = '\0';
        }
      }
    }

    snprintf(
      message,
      needed,
      "Read %s. First content line: %s",
      path != NULL ? path : "(unknown path)",
      title != NULL && *title != '\0' ? title : "(empty file)"
    );
    free(path);
    free(title);
    return message;
  }

  if (strcmp(safe_tool_name, "file-write") == 0 || strcmp(safe_tool_name, "file-edit") == 0) {
    const char *path_marker = strstr(preview_source, "path=");
    const char *backup_marker = strstr(preview_source, "backup=");

    if (path_marker != NULL) {
      path_marker += 5;
      path = ccode_duplicate_text(path_marker);
      if (path != NULL) {
        char *separator = strchr(path, ' ');
        if (separator != NULL) {
          *separator = '\0';
        }
      }
    }

    if (backup_marker != NULL) {
      backup_marker += 7;
      title = ccode_duplicate_text(backup_marker);
      if (title != NULL) {
        char *separator = strchr(title, ' ');
        if (separator != NULL) {
          *separator = '\0';
        }
      }
    }

    snprintf(
      message,
      needed,
      "Auto-executed %s successfully on %s%s%s",
      safe_tool_name,
      path != NULL ? path : "(unknown path)",
      title != NULL ? ". Backup: " : "",
      title != NULL ? title : ""
    );
    free(path);
    free(title);
    return message;
  }

  if (strcmp(safe_tool_name, "web-search") == 0) {
    const char *first_result = strstr(preview_source, "[1]");

    snprintf(
      message,
      needed,
      "Auto-executed %s successfully. Matched %zu results. First result: %.*s",
      safe_tool_name,
      result_count,
      (int)preview_length,
      first_result != NULL ? first_result : preview_source
    );
    return message;
  }

  if (strcmp(safe_tool_name, "web-fetch") == 0) {
    const char *url_marker = strstr(preview_source, "URL: ");
    const char *status_marker = strstr(preview_source, "Status: ");
    const char *title_marker = strstr(preview_source, "<title>");
    const char *title_end = title_marker != NULL ? strstr(title_marker, "</title>") : NULL;

    if (title_marker != NULL) {
      title_marker += 7;
    }
    if (title_marker != NULL && title_end != NULL && title_end > title_marker) {
      title = ccode_duplicate_text(title_marker);
      if (title != NULL) {
        title[title_end - title_marker] = '\0';
      }
    }

    if (url_marker != NULL) {
      url_line = ccode_duplicate_text(url_marker);
      if (url_line != NULL) {
        char *line_end = strchr(url_line, '\n');
        if (line_end != NULL) {
          *line_end = '\0';
        }
      }
    }

    if (status_marker != NULL) {
      status_line = ccode_duplicate_text(status_marker);
      if (status_line != NULL) {
        char *line_end = strchr(status_line, '\n');
        if (line_end != NULL) {
          *line_end = '\0';
        }
      }
    }

    snprintf(
      message,
      needed,
      "Auto-executed %s successfully. %s%s%s%s%s",
      safe_tool_name,
      url_line != NULL ? url_line : "",
      url_line != NULL && status_line != NULL ? " " : "",
      status_line != NULL ? status_line : "",
      title != NULL ? " title=" : "",
      title != NULL ? title : ""
    );
    free(url_line);
    free(status_line);
    free(title);
    return message;
  }

  snprintf(
    message,
    needed,
    "Auto-executed %s successfully. Result preview:\n%.*s%s",
    safe_tool_name,
    (int)preview_length,
    preview_source,
    output_length > preview_length ? "\n... (preview truncated)" : ""
  );

  return message;
}

static int ccode_query_engine_reserve(
  ccode_query_engine_t *engine,
  size_t required_capacity
) {
  ccode_message_t *next_messages;
  size_t next_capacity;

  if (engine->message_capacity >= required_capacity) {
    return 0;
  }

  next_capacity = engine->message_capacity == 0 ? 8 : engine->message_capacity;
  while (next_capacity < required_capacity) {
    next_capacity *= 2;
  }

  next_messages = (ccode_message_t *)realloc(
    engine->messages,
    next_capacity * sizeof(ccode_message_t)
  );
  if (next_messages == NULL) {
    return 1;
  }

  engine->messages = next_messages;
  engine->message_capacity = next_capacity;
  return 0;
}

static int ccode_query_engine_append_message(
  ccode_query_engine_t *engine,
  ccode_message_role_t role,
  const char *content
) {
  ccode_message_t *message;
  char *copy;

  if (engine == NULL || content == NULL) {
    return 1;
  }

  if (ccode_query_engine_reserve(engine, engine->message_count + 1) != 0) {
    return 1;
  }

  copy = ccode_duplicate_text(content);
  if (copy == NULL) {
    return 1;
  }

  message = &engine->messages[engine->message_count];
  message->role = role;
  message->content = copy;
  engine->message_count += 1;
  return 0;
}

int ccode_query_engine_add_message(
  ccode_query_engine_t *engine,
  ccode_message_role_t role,
  const char *content
) {
  return ccode_query_engine_append_message(engine, role, content);
}

const char *ccode_message_role_name(ccode_message_role_t role) {
  switch (role) {
    case CCODE_MESSAGE_ROLE_SYSTEM:
      return "system";
    case CCODE_MESSAGE_ROLE_USER:
      return "user";
    case CCODE_MESSAGE_ROLE_ASSISTANT:
      return "assistant";
    default:
      return "unknown";
  }
}

size_t ccode_query_engine_message_count(const ccode_query_engine_t *engine) {
  if (engine == NULL) {
    return 0;
  }

  return engine->message_count;
}

const ccode_message_t *ccode_query_engine_messages(const ccode_query_engine_t *engine) {
  if (engine == NULL) {
    return NULL;
  }

  return engine->messages;
}

void ccode_query_engine_init(ccode_query_engine_t *engine) {
  if (engine == NULL) {
    return;
  }

  memset(engine, 0, sizeof(*engine));
  ccode_cost_tracker_init(&engine->cost_tracker);
  engine->last_action = CCODE_QUERY_ACTION_REPLY;
  engine->last_selected_tool[0] = '\0';
}

void ccode_query_engine_reset(ccode_query_engine_t *engine) {
  size_t i;

  if (engine == NULL) {
    return;
  }

  for (i = 0; i < engine->message_count; ++i) {
    ccode_free_message(&engine->messages[i]);
  }

  free(engine->messages);
  engine->messages = NULL;
  engine->message_count = 0;
  engine->message_capacity = 0;
  engine->submitted_turns = 0;
  ccode_cost_tracker_init(&engine->cost_tracker);
  engine->last_action = CCODE_QUERY_ACTION_REPLY;
  engine->last_selected_tool[0] = '\0';
  engine->last_reply_used_provider = 0;
}

void ccode_query_engine_shutdown(ccode_query_engine_t *engine) {
  size_t i;

  if (engine == NULL) {
    return;
  }

  for (i = 0; i < engine->message_count; ++i) {
    ccode_free_message(&engine->messages[i]);
  }

  free(engine->messages);
  memset(engine, 0, sizeof(*engine));
}

int ccode_query_engine_submit(
  ccode_query_engine_t *engine,
  struct ccode_app *app,
  const ccode_bootstrap_state_t *state,
  const ccode_context_snapshot_t *context,
  const char *prompt,
  size_t command_count,
  size_t tool_count
) {
  ccode_cost_snapshot_t cost_snapshot;
  ccode_query_request_t request;
  ccode_query_result_t result;
  ccode_tool_result_t tool_result;
  char last_tool_name[64];
  char last_tool_payload[512];
  char last_tool_output[4096];
  char last_assistant_message[1024];
  const ccode_message_t *latest_assistant;
  const ccode_message_t *latest_tool_result;
  int debug_output = (app != NULL) ? app->app_state.verbose : 0;

  if (engine == NULL || prompt == NULL || *prompt == '\0') {
    fprintf(stderr, "query-engine: prompt is required\n");
    return 1;
  }

  latest_assistant = ccode_find_latest_message_by_role(engine, CCODE_MESSAGE_ROLE_ASSISTANT);
  latest_tool_result = ccode_find_latest_tool_result_message(engine);

  last_tool_name[0] = '\0';
  last_tool_payload[0] = '\0';
  last_tool_output[0] = '\0';
  last_assistant_message[0] = '\0';

  if (latest_assistant != NULL && latest_assistant->content != NULL) {
    snprintf(last_assistant_message, sizeof(last_assistant_message), "%s", latest_assistant->content);
  }
  if (latest_tool_result != NULL && latest_tool_result->content != NULL) {
    ccode_extract_tool_result_field(latest_tool_result->content, "name=", last_tool_name, sizeof(last_tool_name));
    ccode_extract_tool_result_field(latest_tool_result->content, "payload=", last_tool_payload, sizeof(last_tool_payload));
    ccode_extract_tool_result_output(latest_tool_result->content, last_tool_output, sizeof(last_tool_output));
  }

  memset(&result, 0, sizeof(result));
  request.prompt = prompt;
  request.session_id = state != NULL ? state->session_id : "";
  request.cwd = context != NULL ? context->cwd : "";
  request.current_date = context != NULL ? context->current_date : "";
  request.claude_md_path = (context != NULL && context->has_claude_md)
    ? context->claude_md_path
    : "";
  request.last_assistant_message = last_assistant_message;
  request.last_tool_name = last_tool_name;
  request.last_tool_payload = last_tool_payload;
  request.last_tool_output = last_tool_output;
  request.is_git_repo = context != NULL ? context->is_git_repo : 0;
  request.has_claude_md = context != NULL ? context->has_claude_md : 0;
  request.command_count = command_count;
  request.tool_count = tool_count;
  request.transcript_message_count = engine->message_count;

  if (ccode_query_run(&request, &result) != 0) {
    fprintf(stderr, "query-engine: query planning failed\n");
    return 1;
  }

  engine->last_action = result.action;
  if (result.selected_tool != NULL) {
    snprintf(engine->last_selected_tool,
             sizeof(engine->last_selected_tool),
             "%s",
             result.selected_tool->name);
  } else {
    engine->last_selected_tool[0] = '\0';
  }

  if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_USER, prompt) != 0) {
    fprintf(stderr, "query-engine: failed to append user message\n");
    ccode_query_result_dispose(&result);
    return 1;
  }

  if (result.should_query_provider && app != NULL && app->provider.enabled) {
    if (debug_output) {
      printf("[query-engine] provider_request=true provider=%s model=%s\n",
             app->provider.active_provider,
             app->provider.active_model[0] != '\0' ? app->provider.active_model : "(default)");
    }
    if (ccode_process_provider_recursion(engine, app, &app->provider) == 0) {
      if (debug_output) {
        printf("\n");
      }
      engine->last_reply_used_provider = 1;
    } else {
      if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_ASSISTANT, result.assistant_text) != 0) {
        ccode_query_result_dispose(&result);
        return 1;
      }
      engine->last_reply_used_provider = 0;
    }
  } else {
    if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_ASSISTANT, result.assistant_text) != 0) {
      fprintf(stderr, "query-engine: failed to append assistant message\n");
      ccode_query_result_dispose(&result);
      return 1;
    }
    engine->last_reply_used_provider = 0;
  }

  ccode_cost_tracker_record_turn(
    &engine->cost_tracker,
    strlen(prompt),
    strlen(result.assistant_text),
    &cost_snapshot
  );

  engine->submitted_turns += 1;

  if (debug_output) {
    printf("[query-engine] turn=%zu\n", engine->submitted_turns);
    printf("[query-engine] session_id=%s\n", state != NULL ? state->session_id : "");
    printf("[query-engine] prompt=%s\n", prompt);
    printf("[query-engine] mapped_modules=%d commands=%zu tools=%zu\n",
           CCODE_PORT_SOURCE_FILE_COUNT,
           command_count,
           tool_count);
    printf("[query-engine] action=%s\n", ccode_query_action_name(result.action));
    if (result.selected_tool != NULL) {
      printf("[query-engine] selected_tool=%s\n", result.selected_tool->name);
    }
    printf("[query-engine] auto_execute=%s\n", result.should_auto_execute ? "true" : "false");
    if (result.tool_payload != NULL && *result.tool_payload != '\0') {
      printf("[query-engine] tool_payload=%s\n", result.tool_payload);
    }
    printf("[query-engine] estimated_input_tokens=%zu\n", cost_snapshot.turn_input_tokens_estimate);
    printf("[query-engine] estimated_output_tokens=%zu\n", cost_snapshot.turn_output_tokens_estimate);
    printf("[query-engine] estimated_turn_cost_usd=%.6f\n", cost_snapshot.turn_cost_usd);
    printf("[query-engine] estimated_total_cost_usd=%.6f\n", cost_snapshot.total_cost_usd);
    printf("[query-engine] transcript_messages=%zu\n", engine->message_count);
    printf("[query-engine] last_message_role=%s\n",
           ccode_message_role_name(engine->messages[engine->message_count - 1].role));
    printf("[query-engine] last_message=%s\n",
           engine->messages[engine->message_count - 1].content);
  } else if (!engine->last_reply_used_provider && !result.should_auto_execute) {
    printf("%s\n", engine->messages[engine->message_count - 1].content);
  }

  if (result.should_auto_execute && result.selected_tool != NULL && result.tool_payload != NULL) {
    char *followup_message;
    char *tool_message;
    ccode_provider_response_t post_tool_provider_response;

    memset(&tool_result, 0, sizeof(tool_result));
    memset(&post_tool_provider_response, 0, sizeof(post_tool_provider_response));
    if (debug_output) {
      printf("[query-engine] auto_execute_start=%s\n", result.selected_tool->name);
    }
    if (ccode_execute_tool(app, result.selected_tool->name, result.tool_payload, &tool_result, 1) != 0) {
      if (debug_output) {
        fprintf(stderr, "[query-engine] auto_execute_failed=%s\n", result.selected_tool->name);
      }
      if (tool_result.output == NULL) {
        tool_result.output = ccode_duplicate_text("Tool execution failed.");
      }
      tool_result.success = 0;
      if (tool_result.exit_code == 0) {
        tool_result.exit_code = 1;
      }
    }
    tool_message = ccode_tool_result_message(
      result.selected_tool->name,
      result.tool_payload,
      &tool_result
    );
    if (tool_message != NULL) {
      if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_SYSTEM, tool_message) == 0) {
        if (debug_output) {
          printf("[query-engine] transcript_messages=%zu\n", engine->message_count);
        }
      }
      free(tool_message);
    }

    followup_message = NULL;
    if (app != NULL && app->provider.enabled && tool_result.success) {
      if (ccode_query_engine_provider_reply(engine, &app->provider, &post_tool_provider_response) == 0 &&
          post_tool_provider_response.text != NULL) {
        followup_message = ccode_duplicate_text(post_tool_provider_response.text);
        engine->last_reply_used_provider = 1;
      } else if (post_tool_provider_response.error[0] != '\0') {
        fprintf(stderr, "[query-engine] provider_error=%s\n", post_tool_provider_response.error);
      }
      ccode_provider_response_dispose(&post_tool_provider_response);
    }
    if (followup_message == NULL) {
      followup_message = ccode_tool_followup_message(
        result.selected_tool->name,
        &tool_result
      );
      engine->last_reply_used_provider = 0;
    }
    if (followup_message != NULL) {
      if (ccode_query_engine_append_message(engine, CCODE_MESSAGE_ROLE_ASSISTANT, followup_message) == 0) {
        if (debug_output) {
          printf("[query-engine] transcript_messages=%zu\n", engine->message_count);
          printf("[query-engine] followup_message=%s\n", followup_message);
        } else if (!engine->last_reply_used_provider) {
          printf("%s\n", followup_message);
        }
      }
      free(followup_message);
    }
    if (debug_output) {
      if (tool_result.success) {
        printf("[query-engine] auto_execute_done=%s\n", result.selected_tool->name);
      } else {
        printf("[query-engine] auto_execute_done=%s status=failed\n", result.selected_tool->name);
      }
    }
    ccode_tool_result_dispose(&tool_result);
  }

  ccode_query_result_dispose(&result);
  return 0;
}
