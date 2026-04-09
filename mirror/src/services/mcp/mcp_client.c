#include "mcp_client.h"
#include "mcp_config.h"
#include "mcp_types.h"
#include "cJSON.h"
#include "ccode/utils/stddefs.h"

static const char *state_to_string(mcp_server_state_t state) {
  switch (state) {
    case MCP_SERVER_DISCONNECTED: return "disconnected";
    case MCP_SERVER_CONNECTING: return "connecting";
    case MCP_SERVER_CONNECTED: return "connected";
    case MCP_SERVER_FAILED: return "failed";
    case MCP_SERVER_NEEDS_AUTH: return "needs-auth";
    case MCP_SERVER_PENDING: return "pending";
    case MCP_SERVER_DISABLED: return "disabled";
    default: return "unknown";
  }
}

static void init_server(mcp_connected_server_t *server, const char *name, const mcp_server_config_t *config) {
  memset(server, 0, sizeof(*server));
  strncpy(server->config.name, name, MCP_MAX_SERVER_NAME - 1);
  if (config) {
    memcpy(&server->config, config, sizeof(mcp_server_config_t));
  }
  server->state = MCP_SERVER_DISCONNECTED;
}

mcp_client_t *mcp_client_create(void) {
  mcp_client_t *client = (mcp_client_t *)malloc(sizeof(mcp_client_t));
  if (!client) return NULL;
  memset(client, 0, sizeof(*client));
  client->config = (mcp_config_t *)malloc(sizeof(mcp_config_t));
  if (!client->config) {
    free(client);
    return NULL;
  }
  mcp_config_init(client->config);
  return client;
}

void mcp_client_destroy(mcp_client_t *client) {
  if (!client) return;
  mcp_client_disconnect_all(client);
  if (client->config) {
    mcp_config_free(client->config);
    free(client->config);
  }
  free(client);
}

void mcp_client_free(mcp_client_t *client) {
  mcp_client_destroy(client);
}

int mcp_client_add_server(mcp_client_t *client, const char *name, const mcp_server_config_t *config) {
  if (!client || !name) return MCP_CLIENT_ERROR_INVALID_PARAMS;
  if (client->server_count >= MCP_CLIENT_MAX_SERVERS) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  for (int i = 0; i < client->server_count; i++) {
    if (strcmp(client->servers[i].config.name, name) == 0) {
      return MCP_CLIENT_ERROR_INVALID_PARAMS;
    }
  }

  init_server(&client->servers[client->server_count], name, config);
  client->server_count++;
  return MCP_CLIENT_OK;
}

int mcp_client_remove_server(mcp_client_t *client, const char *name) {
  if (!client || !name) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  for (int i = 0; i < client->server_count; i++) {
    if (strcmp(client->servers[i].config.name, name) == 0) {
      if (client->servers[i].state == MCP_SERVER_CONNECTED) {
        mcp_client_disconnect(client, name);
      }
      for (int j = i; j < client->server_count - 1; j++) {
        client->servers[j] = client->servers[j + 1];
      }
      client->server_count--;
      return MCP_CLIENT_OK;
    }
  }
  return MCP_CLIENT_ERROR_SERVER_NOT_FOUND;
}

int mcp_client_connect(mcp_client_t *client, const char *name) {
  if (!client || !name) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  mcp_connected_server_t *server = NULL;
  for (int i = 0; i < client->server_count; i++) {
    if (strcmp(client->servers[i].config.name, name) == 0) {
      server = &client->servers[i];
      break;
    }
  }

  if (!server) return MCP_CLIENT_ERROR_SERVER_NOT_FOUND;

  server->state = MCP_SERVER_CONNECTING;

  switch (server->config.transport_type) {
    case MCP_TRANSPORT_STDIO:
      if (server->config.config.stdio.command[0] == '\0') {
        server->state = MCP_SERVER_FAILED;
        snprintf(server->error_message, sizeof(server->error_message), "No command specified");
        return MCP_CLIENT_ERROR_CONNECTION_FAILED;
      }
      break;

    case MCP_TRANSPORT_SSE:
    case MCP_TRANSPORT_HTTP:
      if (server->config.config.sse.url[0] == '\0') {
        server->state = MCP_SERVER_FAILED;
        snprintf(server->error_message, sizeof(server->error_message), "No URL specified");
        return MCP_CLIENT_ERROR_CONNECTION_FAILED;
      }
      break;

    case MCP_TRANSPORT_WS:
      if (server->config.config.ws.url[0] == '\0') {
        server->state = MCP_SERVER_FAILED;
        snprintf(server->error_message, sizeof(server->error_message), "No WebSocket URL specified");
        return MCP_CLIENT_ERROR_CONNECTION_FAILED;
      }
      break;

    default:
      server->state = MCP_SERVER_FAILED;
      snprintf(server->error_message, sizeof(server->error_message), "Unknown transport type");
      return MCP_CLIENT_ERROR_CONNECTION_FAILED;
  }

  server->state = MCP_SERVER_CONNECTED;
  strncpy(server->server_info.name, name, MCP_MAX_SERVER_NAME - 1);
  strcpy(server->server_info.version, "1.0.0");
  strcpy(server->server_info.capabilities, "{}");

  return MCP_CLIENT_OK;
}

int mcp_client_disconnect(mcp_client_t *client, const char *name) {
  if (!client || !name) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  for (int i = 0; i < client->server_count; i++) {
    if (strcmp(client->servers[i].config.name, name) == 0) {
      client->servers[i].state = MCP_SERVER_DISCONNECTED;
      client->servers[i].tool_count = 0;
      client->servers[i].resource_count = 0;
      if (client->servers[i].connection) {
        free(client->servers[i].connection);
        client->servers[i].connection = NULL;
      }
      return MCP_CLIENT_OK;
    }
  }
  return MCP_CLIENT_ERROR_SERVER_NOT_FOUND;
}

int mcp_client_disconnect_all(mcp_client_t *client) {
  if (!client) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  for (int i = 0; i < client->server_count; i++) {
    mcp_client_disconnect(client, client->servers[i].config.name);
  }
  return MCP_CLIENT_OK;
}

mcp_connected_server_t *mcp_client_get_server(mcp_client_t *client, const char *name) {
  if (!client || !name) return NULL;

  for (int i = 0; i < client->server_count; i++) {
    if (strcmp(client->servers[i].config.name, name) == 0) {
      return &client->servers[i];
    }
  }
  return NULL;
}

mcp_server_state_t mcp_client_get_server_state(mcp_client_t *client, const char *name) {
  mcp_connected_server_t *server = mcp_client_get_server(client, name);
  if (!server) return MCP_SERVER_DISCONNECTED;
  return server->state;
}

int mcp_client_list_tools(mcp_client_t *client, const char *server_name, mcp_tool_t **tools, int *count) {
  if (!client || !server_name || !tools || !count) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  mcp_connected_server_t *server = mcp_client_get_server(client, server_name);
  if (!server) return MCP_CLIENT_ERROR_SERVER_NOT_FOUND;
  if (server->state != MCP_SERVER_CONNECTED) return MCP_CLIENT_ERROR_NOT_CONNECTED;

  *tools = server->tools;
  *count = server->tool_count;
  return MCP_CLIENT_OK;
}

int mcp_client_list_resources(mcp_client_t *client, const char *server_name, mcp_resource_t **resources, int *count) {
  if (!client || !server_name || !resources || !count) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  mcp_connected_server_t *server = mcp_client_get_server(client, server_name);
  if (!server) return MCP_CLIENT_ERROR_SERVER_NOT_FOUND;
  if (server->state != MCP_SERVER_CONNECTED) return MCP_CLIENT_ERROR_NOT_CONNECTED;

  *resources = server->resources;
  *count = server->resource_count;
  return MCP_CLIENT_OK;
}

static int send_json_request(mcp_connected_server_t *server, const char *method, cJSON *params, cJSON **result) {
  if (!server || !method) return -1;

  cJSON *request = cJSON_CreateObject();
  if (!request) return -1;

  cJSON_AddStringToObject(request, "jsonrpc", "2.0");
  cJSON_AddStringToObject(request, "id", "1");
  cJSON_AddStringToObject(request, "method", method);
  if (params) {
    cJSON_AddItemToObject(request, "params", params);
  } else {
    cJSON_AddObjectToObject(request, "params");
  }

  char *json = cJSON_PrintUnformatted(request);
  cJSON_Delete(request);

  if (!json) return -1;

  printf("[MCP] Sending: %s\n", json);
  free(json);

  return 0;
}

int mcp_client_call_tool(mcp_client_t *client, const char *server_name, const char *tool_name,
                         const char *arguments, mcp_tool_result_t *result) {
  if (!client || !server_name || !tool_name || !result) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  mcp_connected_server_t *server = mcp_client_get_server(client, server_name);
  if (!server) return MCP_CLIENT_ERROR_SERVER_NOT_FOUND;
  if (server->state != MCP_SERVER_CONNECTED) return MCP_CLIENT_ERROR_NOT_CONNECTED;

  memset(result, 0, sizeof(*result));

  for (int i = 0; i < server->tool_count; i++) {
    if (strcmp(server->tools[i].name, tool_name) == 0) {
      cJSON *params = NULL;
      if (arguments && strlen(arguments) > 0) {
        params = cJSON_Parse(arguments);
        if (!params) {
          snprintf(result->content, sizeof(result->content), "{\"error\": \"Invalid arguments JSON\"}");
          result->is_error = true;
          return MCP_CLIENT_ERROR_PROTOCOL_ERROR;
        }
      }

      cJSON *response = NULL;
      int res = send_json_request(server, "tools/call", params, &response);

      if (params) cJSON_Delete(params);

      if (res != 0 || !response) {
        snprintf(result->content, sizeof(result->content), "{\"error\": \"Request failed\"}");
        result->is_error = true;
        return MCP_CLIENT_ERROR_PROTOCOL_ERROR;
      }

      cJSON *content = cJSON_GetObjectItem(response, "content");
      if (content && cJSON_IsArray(content)) {
        cJSON *first = cJSON_GetArrayItem(content, 0);
        if (first) {
          cJSON *text = cJSON_GetObjectItem(first, "text");
          if (text && cJSON_IsString(text)) {
            strncpy(result->content, text->valuestring, sizeof(result->content) - 1);
          }
        }
      } else {
        snprintf(result->content, sizeof(result->content), "{}");
      }

      result->content_length = strlen(result->content);
      cJSON_Delete(response);
      return MCP_CLIENT_OK;
    }
  }

  snprintf(result->content, sizeof(result->content), "{\"error\": \"Tool not found: %s\"}", tool_name);
  result->is_error = true;
  return MCP_CLIENT_ERROR_TOOL_NOT_FOUND;
}

int mcp_client_call_tool_async(mcp_client_t *client, const char *server_name, const char *tool_name,
                                const char *arguments, void (*callback)(mcp_tool_result_t *, void *), void *user_data) {
  if (!client || !server_name || !tool_name || !callback) {
    return MCP_CLIENT_ERROR_INVALID_PARAMS;
  }

  mcp_tool_result_t result;
  int res = mcp_client_call_tool(client, server_name, tool_name, arguments, &result);
  callback(&result, user_data);
  return res;
}

int mcp_client_initialize_all(mcp_client_t *client) {
  if (!client) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  int success_count = 0;
  for (int i = 0; i < client->server_count; i++) {
    int res = mcp_client_connect(client, client->servers[i].config.name);
    if (res == MCP_CLIENT_OK) {
      success_count++;
    }
  }
  return success_count;
}

int mcp_client_shutdown_all(mcp_client_t *client) {
  if (!client) return MCP_CLIENT_ERROR_INVALID_PARAMS;
  return mcp_client_disconnect_all(client);
}

const char *mcp_client_error_string(mcp_client_error_t error) {
  switch (error) {
    case MCP_CLIENT_OK: return "OK";
    case MCP_CLIENT_ERROR_INVALID_PARAMS: return "Invalid parameters";
    case MCP_CLIENT_ERROR_NOT_CONNECTED: return "Not connected";
    case MCP_CLIENT_ERROR_SERVER_NOT_FOUND: return "Server not found";
    case MCP_CLIENT_ERROR_TOOL_NOT_FOUND: return "Tool not found";
    case MCP_CLIENT_ERROR_CONNECTION_FAILED: return "Connection failed";
    case MCP_CLIENT_ERROR_PROTOCOL_ERROR: return "Protocol error";
    case MCP_CLIENT_ERROR_TIMEOUT: return "Timeout";
    case MCP_CLIENT_ERROR_OUT_OF_MEMORY: return "Out of memory";
    default: return "Unknown error";
  }
}

int mcp_client_get_error_message(mcp_client_t *client, const char *server_name, char *message, size_t size) {
  if (!client || !server_name || !message) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  mcp_connected_server_t *server = mcp_client_get_server(client, server_name);
  if (!server) return MCP_CLIENT_ERROR_SERVER_NOT_FOUND;

  strncpy(message, server->error_message, size - 1);
  message[size - 1] = '\0';
  return MCP_CLIENT_OK;
}

int mcp_client_reconnect(mcp_client_t *client, const char *name) {
  if (!client || !name) return MCP_CLIENT_ERROR_INVALID_PARAMS;

  mcp_client_disconnect(client, name);
  return mcp_client_connect(client, name);
}