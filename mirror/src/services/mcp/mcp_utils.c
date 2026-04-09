#include "mcp_utils.h"
#include "mcp_types.h"
#include "ccode/utils/stddefs.h"

static const char *CLAUDEAI_SERVER_PREFIX = "claude.ai ";

char *mcp_normalize_name(const char *name, char *output, size_t output_size) {
  if (!name || !output || output_size == 0) return NULL;

  size_t j = 0;
  bool is_claude_ai = (strncmp(name, CLAUDEAI_SERVER_PREFIX, strlen(CLAUDEAI_SERVER_PREFIX)) == 0);

  for (size_t i = 0; name[i] && j < output_size - 1; i++) {
    char c = name[i];
    if (isalnum((unsigned char)c) || c == '_' || c == '-') {
      output[j++] = c;
    } else {
      output[j++] = '_';
    }
  }
  output[j] = '\0';

  if (is_claude_ai) {
    char *start = output;
    char *end = output + strlen(output) - 1;
    while (start < end && *start == '_') start++;
    while (end > start && *end == '_') *end-- = '\0';
    if (start != output) memmove(output, start, strlen(start) + 1);
  }

  return output;
}

bool mcp_is_normalized_name(const char *name) {
  if (!name) return false;
  for (size_t i = 0; name[i]; i++) {
    char c = name[i];
    if (!isalnum((unsigned char)c) && c != '_' && c != '-') {
      return false;
    }
  }
  return true;
}

bool mcp_names_match(const char *name1, const char *name2) {
  if (!name1 || !name2) return false;

  char normalized1[MCP_NORMALIZED_MAX_LEN];
  char normalized2[MCP_NORMALIZED_MAX_LEN];

  mcp_normalize_name(name1, normalized1, sizeof(normalized1));
  mcp_normalize_name(name2, normalized2, sizeof(normalized2));

  return strcmp(normalized1, normalized2) == 0;
}

int mcp_tool_name_parse(const char *tool_name, char *server_name, size_t server_size,
                        char *tool_name_out, size_t tool_size) {
  if (!tool_name || !server_name || !tool_name_out) return -1;

  if (strncmp(tool_name, "mcp__", 5) != 0) {
    return -1;
  }

  const char *ptr = tool_name + 5;
  const char *delim = strstr(ptr, "__");
  if (!delim) {
    return -1;
  }

  size_t server_len = delim - ptr;
  if (server_len >= server_size) server_len = server_size - 1;
  strncpy(server_name, ptr, server_len);
  server_name[server_len] = '\0';

  const char *tool_ptr = delim + 2;
  strncpy(tool_name_out, tool_ptr, tool_size - 1);
  tool_name_out[tool_size - 1] = '\0';

  return 0;
}

char *mcp_tool_name_build(const char *server_name, const char *tool_name,
                            char *output, size_t output_size) {
  if (!server_name || !tool_name || !output || output_size == 0) return NULL;

  char normalized_server[MCP_NORMALIZED_MAX_LEN];
  char normalized_tool[MCP_NORMALIZED_MAX_LEN];

  mcp_normalize_name(server_name, normalized_server, sizeof(normalized_server));
  mcp_normalize_name(tool_name, normalized_tool, sizeof(normalized_tool));

  snprintf(output, output_size, "mcp__%s__%s", normalized_server, normalized_tool);
  return output;
}

char *mcp_tool_prefix_get(const char *server_name, char *output, size_t output_size) {
  if (!server_name || !output || output_size == 0) return NULL;

  char normalized[MCP_NORMALIZED_MAX_LEN];
  mcp_normalize_name(server_name, normalized, sizeof(normalized));

  snprintf(output, output_size, "mcp__%s__", normalized);
  return output;
}

char *mcp_display_name_get(const char *full_name, const char *server_name,
                           char *output, size_t output_size) {
  if (!full_name || !server_name || !output || output_size == 0) return NULL;

  char prefix[MCP_TOOL_NAME_MAX_LEN];
  mcp_tool_prefix_get(server_name, prefix, sizeof(prefix));

  size_t prefix_len = strlen(prefix);
  if (strncmp(full_name, prefix, prefix_len) == 0) {
    strncpy(output, full_name + prefix_len, output_size - 1);
    output[output_size - 1] = '\0';
  } else {
    strncpy(output, full_name, output_size - 1);
    output[output_size - 1] = '\0';
  }

  return output;
}

char *mcp_tool_display_name_extract(const char *user_facing_name, char *output, size_t output_size) {
  if (!user_facing_name || !output || output_size == 0) return NULL;

  strncpy(output, user_facing_name, output_size - 1);
  output[output_size - 1] = '\0';

  char *mcp_pos = strstr(output, "(MCP)");
  if (mcp_pos) {
    *mcp_pos = '\0';
  }

  char *dash_pos = strstr(output, " - ");
  if (dash_pos) {
    memmove(output, dash_pos + 3, strlen(dash_pos + 3) + 1);
  }

  char *start = output;
  while (*start == ' ') start++;
  if (start != output) memmove(output, start, strlen(start) + 1);

  size_t len = strlen(output);
  while (len > 0 && (output[len - 1] == ' ' || output[len - 1] == '\n')) {
    output[--len] = '\0';
  }

  return output;
}

bool mcp_tool_belongs_to_server(const char *tool_name, const char *server_name) {
  if (!tool_name || !server_name) return false;

  char server[MCP_NORMALIZED_MAX_LEN];
  mcp_normalize_name(server_name, server, sizeof(server));

  char prefix[MCP_TOOL_NAME_MAX_LEN];
  mcp_tool_prefix_get(server_name, prefix, sizeof(prefix));

  return strncmp(tool_name, prefix, strlen(prefix)) == 0;
}

bool mcp_command_belongs_to_server(const char *command_name, const char *server_name) {
  if (!command_name || !server_name) return false;

  char prefix[MCP_TOOL_NAME_MAX_LEN];
  mcp_tool_prefix_get(server_name, prefix, sizeof(prefix));

  if (strncmp(command_name, prefix, strlen(prefix)) == 0) {
    return true;
  }

  char normalized[MCP_NORMALIZED_MAX_LEN];
  mcp_normalize_name(server_name, normalized, sizeof(normalized));
  size_t prefix_len = strlen(normalized);

  return strncmp(command_name, normalized, prefix_len) == 0 && command_name[prefix_len] == ':';
}