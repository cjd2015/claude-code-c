#ifndef CCODE_MCP_H
#define CCODE_MCP_H

#include <stdbool.h>
#include <stddef.h>
#include "mcp_types.h"
#include "mcp_config.h"
#include "mcp_client.h"

typedef struct ccode_mcp_client_t ccode_mcp_client_t;

ccode_mcp_client_t *ccode_mcp_client_create(void);
void ccode_mcp_client_destroy(ccode_mcp_client_t *client);

int ccode_mcp_add_server(ccode_mcp_client_t *client, const char *name, const char *uri);
int ccode_mcp_connect_server(ccode_mcp_client_t *client, const char *name);
int ccode_mcp_disconnect_server(ccode_mcp_client_t *client, const char *name);

int ccode_mcp_list_tools(ccode_mcp_client_t *client, const char *server_name,
                          ccode_mcp_tool_t **tools, size_t *count);

int ccode_mcp_execute_tool(ccode_mcp_client_t *client, const char *server_name,
                          const char *tool_name, const char *arguments,
                          char *result, size_t result_size);

int ccode_mcp_initialize(void);

#endif
