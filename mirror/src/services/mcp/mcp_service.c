#include "mcp_service.h"
#include "mcp_types.h"
#include "mcp_config.h"
#include "mcp_client.h"
#include "mcp_utils.h"
#include "ccode/utils/stddefs.h"

int mcp_service_init(mcp_service_t *service) {
  if (!service) return -1;
  memset(service, 0, sizeof(*service));
  service->initialized = true;
  return 0;
}

void mcp_service_shutdown(mcp_service_t *service) {
  if (!service) return;

  for (int i = 0; i < service->client_count; i++) {
    if (service->clients[i]) {
      mcp_client_destroy(service->clients[i]);
      service->clients[i] = NULL;
    }
  }
  service->client_count = 0;
  service->initialized = false;
}

int mcp_service_load_config(mcp_service_t *service, const char *config_path) {
  if (!service || !config_path) return -1;

  mcp_client_t *client = mcp_client_create();
  if (!client) return -1;

  mcp_config_t config;
  mcp_config_init(&config);

  if (mcp_config_load_from_file(&config, config_path) != 0) {
    mcp_config_free(&config);
    mcp_client_destroy(client);
    return -1;
  }

  mcp_server_config_t *servers = NULL;
  int count = 0;
  mcp_config_get_all_servers(&config, &servers, &count);

  for (int i = 0; i < count; i++) {
    mcp_client_add_server(client, servers[i].name, &servers[i]);
  }

  mcp_config_free(&config);

  if (service->client_count < MCP_SERVICE_MAX_CLIENTS) {
    service->clients[service->client_count++] = client;
  } else {
    mcp_client_destroy(client);
    return -1;
  }

  return 0;
}

int mcp_service_add_client(mcp_service_t *service, mcp_client_t *client) {
  if (!service || !client) return -1;
  if (service->client_count >= MCP_SERVICE_MAX_CLIENTS) return -1;

  service->clients[service->client_count++] = client;
  return 0;
}

mcp_client_t *mcp_service_get_client(mcp_service_t *service, int index) {
  if (!service || index < 0 || index >= service->client_count) return NULL;
  return service->clients[index];
}

int mcp_service_get_client_count(mcp_service_t *service) {
  if (!service) return -1;
  return service->client_count;
}

int mcp_service_connect_all(mcp_service_t *service) {
  if (!service) return -1;

  int success_count = 0;
  for (int i = 0; i < service->client_count; i++) {
    if (mcp_client_initialize_all(service->clients[i]) > 0) {
      success_count++;
    }
  }
  return success_count;
}

int mcp_service_disconnect_all(mcp_service_t *service) {
  if (!service) return -1;

  for (int i = 0; i < service->client_count; i++) {
    mcp_client_shutdown_all(service->clients[i]);
  }
  return 0;
}