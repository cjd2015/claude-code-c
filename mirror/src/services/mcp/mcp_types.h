#ifndef CCODE_MCP_TYPES_H
#define CCODE_MCP_TYPES_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MCP_MAX_SERVER_NAME 64
#define MCP_MAX_TOOL_NAME 128
#define MCP_MAX_URI 512
#define MCP_MAX_COMMAND 256
#define MCP_MAX_ARGS 32
#define MCP_MAX_ENV_VARS 32
#define MCP_MAX_DESCRIPTION 512
#define MCP_MAX_SCHEMA 4096

typedef enum {
  MCP_TRANSPORT_STDIO = 0,
  MCP_TRANSPORT_SSE,
  MCP_TRANSPORT_HTTP,
  MCP_TRANSPORT_WS,
  MCP_TRANSPORT_SDK
} mcp_transport_t;

typedef enum {
  MCP_CONFIG_SCOPE_LOCAL = 0,
  MCP_CONFIG_SCOPE_USER,
  MCP_CONFIG_SCOPE_PROJECT,
  MCP_CONFIG_SCOPE_DYNAMIC,
  MCP_CONFIG_SCOPE_ENTERPRISE,
  MCP_CONFIG_SCOPE_CLAUDEAI,
  MCP_CONFIG_SCOPE_MANAGED
} mcp_config_scope_t;

typedef enum {
  MCP_SERVER_DISCONNECTED = 0,
  MCP_SERVER_CONNECTING,
  MCP_SERVER_CONNECTED,
  MCP_SERVER_FAILED,
  MCP_SERVER_NEEDS_AUTH,
  MCP_SERVER_PENDING,
  MCP_SERVER_DISABLED
} mcp_server_state_t;

typedef struct {
  char key[64];
  char value[256];
} mcp_env_var_t;

typedef struct {
  char command[MCP_MAX_COMMAND];
  char args[MCP_MAX_ARGS][128];
  int arg_count;
  mcp_env_var_t env_vars[MCP_MAX_ENV_VARS];
  int env_var_count;
} mcp_stdio_config_t;

typedef struct {
  char url[MCP_MAX_URI];
  char headers[16][128];
  int header_count;
  bool use_oauth;
  char oauth_client_id[64];
  int oauth_callback_port;
} mcp_sse_config_t;

typedef struct {
  char url[MCP_MAX_URI];
  char headers[16][128];
  int header_count;
  bool use_oauth;
  char oauth_client_id[64];
  int oauth_callback_port;
} mcp_http_config_t;

typedef struct {
  char url[MCP_MAX_URI];
} mcp_ws_config_t;

typedef struct {
  char name[MCP_MAX_SERVER_NAME];
} mcp_sdk_config_t;

typedef struct {
  char name[MCP_MAX_SERVER_NAME];
  mcp_transport_t transport_type;
  union {
    mcp_stdio_config_t stdio;
    mcp_sse_config_t sse;
    mcp_http_config_t http;
    mcp_ws_config_t ws;
    mcp_sdk_config_t sdk;
  } config;
  mcp_config_scope_t scope;
} mcp_server_config_t;

typedef struct {
  char name[MCP_MAX_TOOL_NAME];
  char description[MCP_MAX_DESCRIPTION];
  char input_schema[MCP_MAX_SCHEMA];
  bool is_mcp;
  char original_name[MCP_MAX_TOOL_NAME];
} mcp_tool_t;

typedef struct {
  char uri[MCP_MAX_URI];
  char name[128];
  char mime_type[64];
  char description[MCP_MAX_DESCRIPTION];
} mcp_resource_t;

typedef struct {
  char server[MCP_MAX_SERVER_NAME];
  char uri[MCP_MAX_URI];
  char name[128];
  char mime_type[64];
} mcp_server_resource_t;

typedef struct {
  char name[MCP_MAX_TOOL_NAME];
  char description[MCP_MAX_DESCRIPTION];
  bool is_error;
  char content[16384];
  size_t content_length;
  char meta[512];
} mcp_tool_result_t;

typedef struct {
  char name[MCP_MAX_SERVER_NAME];
  char version[32];
  char capabilities[512];
  char instructions[1024];
} mcp_server_info_t;

#endif