#include "ccode/mcp.h"
#include "mcp_types.h"
#include "mcp_config.h"
#include "mcp_client.h"
#include "mcp_utils.h"
#include "mcp_service.h"
#include "ccode/utils/stddefs.h"

static mcp_service_t g_mcp_service;
static int g_initialized = 0;

struct ccode_mcp_client_t {
  mcp_client_t *client;
};

ccode_mcp_client_t *ccode_mcp_client_create(void) {
  ccode_mcp_client_t *client = (ccode_mcp_client_t *)malloc(sizeof(ccode_mcp_client_t));
  if (!client) return NULL;
  memset(client, 0, sizeof(*client));
  client->client = mcp_client_create();
  return client;
}

void ccode_mcp_client_destroy(ccode_mcp_client_t *ccode_client) {
  if (ccode_client) {
    if (ccode_client->client) {
      mcp_client_destroy(ccode_client->client);
    }
    free(ccode_client);
  }
}

int ccode_mcp_add_server(ccode_mcp_client_t *ccode_client, const char *name, const char *uri) {
  if (!ccode_client || !name || !uri) return -1;
  
  mcp_server_config_t config;
  memset(&config, 0, sizeof(config));
  strncpy(config.name, name, sizeof(config.name) - 1);
  config.transport_type = MCP_TRANSPORT_STDIO;
  strncpy(config.config.stdio.command, uri, sizeof(config.config.stdio.command) - 1);
  config.scope = MCP_CONFIG_SCOPE_LOCAL;
  
  return mcp_client_add_server(ccode_client->client, name, &config);
}

int ccode_mcp_connect_server(ccode_mcp_client_t *ccode_client, const char *name) {
  if (!ccode_client || !name) return -1;
  return mcp_client_connect(ccode_client->client, name);
}

int ccode_mcp_disconnect_server(ccode_mcp_client_t *ccode_client, const char *name) {
  if (!ccode_client || !name) return -1;
  return mcp_client_disconnect(ccode_client->client, name);
}

int ccode_mcp_list_tools(ccode_mcp_client_t *ccode_client, const char *server_name,
                          ccode_mcp_tool_t **tools, size_t *count) {
  if (!ccode_client || !server_name || !tools || !count) return -1;
  
  mcp_tool_t *mcp_tools = NULL;
  int mcp_count = 0;
  
  int res = mcp_client_list_tools(ccode_client->client, server_name, &mcp_tools, &mcp_count);
  if (res != MCP_CLIENT_OK) {
    return -1;
  }
  
  *tools = (ccode_mcp_tool_t *)mcp_tools;
  *count = (size_t)mcp_count;
  return 0;
}

int ccode_mcp_execute_tool(ccode_mcp_client_t *ccode_client, const char *server_name,
                          const char *tool_name, const char *arguments,
                          char *result, size_t result_size) {
  if (!ccode_client || !server_name || !tool_name || !result) return -1;
  
  mcp_tool_result_t tool_result;
  memset(&tool_result, 0, sizeof(tool_result));
  int res = mcp_client_call_tool(ccode_client->client, server_name, tool_name, arguments, &tool_result);
  
  if (res == MCP_CLIENT_OK) {
    strncpy(result, tool_result.content, result_size - 1);
    result[result_size - 1] = '\0';
  } else {
    snprintf(result, result_size, "{\"error\":\"%s\"}", mcp_client_error_string(res));
  }
  
  return res == MCP_CLIENT_OK ? 0 : -1;
}

int ccode_mcp_initialize(void) {
  if (g_initialized) return 0;
  g_initialized = 1;
  return mcp_service_init(&g_mcp_service);
}
