#ifndef CCODE_MCP_SERVICE_H
#define CCODE_MCP_SERVICE_H

#include "mcp_types.h"
#include "mcp_config.h"
#include "mcp_client.h"
#include "mcp_utils.h"

#define MCP_SERVICE_MAX_CLIENTS 8

typedef struct {
  mcp_client_t *clients[MCP_SERVICE_MAX_CLIENTS];
  int client_count;
  bool initialized;
} mcp_service_t;

int mcp_service_init(mcp_service_t *service);
void mcp_service_shutdown(mcp_service_t *service);

int mcp_service_load_config(mcp_service_t *service, const char *config_path);
int mcp_service_add_client(mcp_service_t *service, mcp_client_t *client);
mcp_client_t *mcp_service_get_client(mcp_service_t *service, int index);
int mcp_service_get_client_count(mcp_service_t *service);

int mcp_service_connect_all(mcp_service_t *service);
int mcp_service_disconnect_all(mcp_service_t *service);

#endif