#ifndef CCODE_MCP_CONFIG_H
#define CCODE_MCP_CONFIG_H

#include <stdbool.h>
#include "mcp_types.h"

#define MCP_MAX_SERVERS 64

typedef struct {
  mcp_server_config_t servers[MCP_MAX_SERVERS];
  int server_count;
  char config_path[512];
} mcp_config_t;

int mcp_config_init(mcp_config_t *config);
void mcp_config_free(mcp_config_t *config);
int mcp_config_load_from_file(mcp_config_t *config, const char *path);
int mcp_config_add_server(mcp_config_t *config, const char *name, const mcp_server_config_t *server_config);
int mcp_config_remove_server(mcp_config_t *config, const char *name);
mcp_server_config_t *mcp_config_get_server(mcp_config_t *config, const char *name);
int mcp_config_get_all_servers(mcp_config_t *config, mcp_server_config_t **servers, int *count);
int mcp_config_save_to_file(mcp_config_t *config, const char *path);
char *mcp_config_get_config_path(mcp_config_scope_t scope);
int mcp_config_get_scope_from_string(const char *scope_str, mcp_config_scope_t *scope);

#endif