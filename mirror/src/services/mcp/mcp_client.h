#ifndef CCODE_MCP_CLIENT_H
#define CCODE_MCP_CLIENT_H

#include <stdbool.h>
#include "mcp_types.h"
#include "mcp_config.h"

#define MCP_CLIENT_MAX_SERVERS 16
#define MCP_CLIENT_MAX_TOOLS 256

typedef struct mcp_server_connection mcp_server_connection_t;

typedef enum {
  MCP_CLIENT_OK = 0,
  MCP_CLIENT_ERROR_INVALID_PARAMS,
  MCP_CLIENT_ERROR_NOT_CONNECTED,
  MCP_CLIENT_ERROR_SERVER_NOT_FOUND,
  MCP_CLIENT_ERROR_TOOL_NOT_FOUND,
  MCP_CLIENT_ERROR_CONNECTION_FAILED,
  MCP_CLIENT_ERROR_PROTOCOL_ERROR,
  MCP_CLIENT_ERROR_TIMEOUT,
  MCP_CLIENT_ERROR_OUT_OF_MEMORY
} mcp_client_error_t;

typedef struct {
  mcp_server_connection_t *connection;
  mcp_server_state_t state;
  mcp_server_config_t config;
  mcp_tool_t tools[MCP_CLIENT_MAX_TOOLS];
  int tool_count;
  mcp_resource_t resources[64];
  int resource_count;
  mcp_server_info_t server_info;
  char error_message[512];
} mcp_connected_server_t;

typedef struct {
  mcp_connected_server_t servers[MCP_CLIENT_MAX_SERVERS];
  int server_count;
  mcp_config_t *config;
} mcp_client_t;

mcp_client_t *mcp_client_create(void);
void mcp_client_destroy(mcp_client_t *client);
void mcp_client_free(mcp_client_t *client);

int mcp_client_add_server(mcp_client_t *client, const char *name, const mcp_server_config_t *config);
int mcp_client_remove_server(mcp_client_t *client, const char *name);

int mcp_client_connect(mcp_client_t *client, const char *name);
int mcp_client_disconnect(mcp_client_t *client, const char *name);
int mcp_client_reconnect(mcp_client_t *client, const char *name);

mcp_connected_server_t *mcp_client_get_server(mcp_client_t *client, const char *name);
mcp_server_state_t mcp_client_get_server_state(mcp_client_t *client, const char *name);

int mcp_client_list_tools(mcp_client_t *client, const char *server_name, mcp_tool_t **tools, int *count);
int mcp_client_list_resources(mcp_client_t *client, const char *server_name, mcp_resource_t **resources, int *count);

int mcp_client_call_tool(mcp_client_t *client, const char *server_name, const char *tool_name,
                         const char *arguments, mcp_tool_result_t *result);
int mcp_client_call_tool_async(mcp_client_t *client, const char *server_name, const char *tool_name,
                                const char *arguments, void (*callback)(mcp_tool_result_t *, void *), void *user_data);

int mcp_client_initialize_all(mcp_client_t *client);
int mcp_client_shutdown_all(mcp_client_t *client);

const char *mcp_client_error_string(mcp_client_error_t error);
int mcp_client_get_error_message(mcp_client_t *client, const char *server_name, char *message, size_t size);

#endif