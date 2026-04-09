#ifndef CCODE_MCP_UTILS_H
#define CCODE_MCP_UTILS_H

#include <stdbool.h>
#include <stddef.h>

#define MCP_NORMALIZED_MAX_LEN 128
#define MCP_TOOL_NAME_MAX_LEN 256

char *mcp_normalize_name(const char *name, char *output, size_t output_size);
bool mcp_is_normalized_name(const char *name);
bool mcp_names_match(const char *name1, const char *name2);

int mcp_tool_name_parse(const char *tool_name, char *server_name, size_t server_size,
                        char *tool_name_out, size_t tool_size);
char *mcp_tool_name_build(const char *server_name, const char *tool_name,
                          char *output, size_t output_size);
char *mcp_tool_prefix_get(const char *server_name, char *output, size_t output_size);

char *mcp_display_name_get(const char *full_name, const char *server_name,
                           char *output, size_t output_size);
char *mcp_tool_display_name_extract(const char *user_facing_name, char *output, size_t output_size);

bool mcp_tool_belongs_to_server(const char *tool_name, const char *server_name);
bool mcp_command_belongs_to_server(const char *command_name, const char *server_name);

#endif