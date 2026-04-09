#include "mcp_config.h"
#include "mcp_types.h"
#include "cJSON.h"
#include "ccode/utils/stddefs.h"

static const char *scope_to_string(mcp_config_scope_t scope) {
  switch (scope) {
    case MCP_CONFIG_SCOPE_LOCAL: return "local";
    case MCP_CONFIG_SCOPE_USER: return "user";
    case MCP_CONFIG_SCOPE_PROJECT: return "project";
    case MCP_CONFIG_SCOPE_DYNAMIC: return "dynamic";
    case MCP_CONFIG_SCOPE_ENTERPRISE: return "enterprise";
    case MCP_CONFIG_SCOPE_CLAUDEAI: return "claudeai";
    case MCP_CONFIG_SCOPE_MANAGED: return "managed";
    default: return "local";
  }
}

static mcp_config_scope_t string_to_scope(const char *str) {
  if (strcmp(str, "user") == 0) return MCP_CONFIG_SCOPE_USER;
  if (strcmp(str, "project") == 0) return MCP_CONFIG_SCOPE_PROJECT;
  if (strcmp(str, "dynamic") == 0) return MCP_CONFIG_SCOPE_DYNAMIC;
  if (strcmp(str, "enterprise") == 0) return MCP_CONFIG_SCOPE_ENTERPRISE;
  if (strcmp(str, "claudeai") == 0) return MCP_CONFIG_SCOPE_CLAUDEAI;
  if (strcmp(str, "managed") == 0) return MCP_CONFIG_SCOPE_MANAGED;
  return MCP_CONFIG_SCOPE_LOCAL;
}

int mcp_config_init(mcp_config_t *config) {
  if (!config) return -1;
  memset(config, 0, sizeof(*config));
  return 0;
}

void mcp_config_free(mcp_config_t *config) {
  if (!config) return;
  memset(config, 0, sizeof(*config));
}

int mcp_config_load_from_file(mcp_config_t *config, const char *path) {
  if (!config || !path) return -1;

  FILE *fp = fopen(path, "r");
  if (!fp) return -1;

  fseek(fp, 0, SEEK_END);
  long len = ftell(fp);
  fseek(fp, 0, SEEK_SET);

  if (len <= 0) {
    fclose(fp);
    return -1;
  }

  char *json = (char *)malloc(len + 1);
  if (!json) {
    fclose(fp);
    return -1;
  }

  fread(json, 1, len, fp);
  json[len] = '\0';
  fclose(fp);

  cJSON *root = cJSON_Parse(json);
  free(json);

  if (!root) return -1;

  cJSON *mcpServers = cJSON_GetObjectItem(root, "mcpServers");
  if (!mcpServers || !cJSON_IsObject(mcpServers)) {
    cJSON_Delete(root);
    return -1;
  }

  config->server_count = 0;
  strncpy(config->config_path, path, sizeof(config->config_path) - 1);

  cJSON *server = NULL;
  cJSON_ArrayForEach(server, mcpServers) {
    if (config->server_count >= MCP_MAX_SERVERS) break;

    mcp_server_config_t *cfg = &config->servers[config->server_count];
    memset(cfg, 0, sizeof(*cfg));

    strncpy(cfg->name, server->string, MCP_MAX_SERVER_NAME - 1);

    cJSON *type = cJSON_GetObjectItem(server, "type");
    if (!type) {
      cfg->transport_type = MCP_TRANSPORT_STDIO;
      cJSON *command = cJSON_GetObjectItem(server, "command");
      if (command && cJSON_IsString(command)) {
        strncpy(cfg->config.stdio.command, command->valuestring, MCP_MAX_COMMAND - 1);
      }
      cJSON *args = cJSON_GetObjectItem(server, "args");
      if (args && cJSON_IsArray(args)) {
        cfg->config.stdio.arg_count = cJSON_GetArraySize(args);
        if (cfg->config.stdio.arg_count > MCP_MAX_ARGS) {
          cfg->config.stdio.arg_count = MCP_MAX_ARGS;
        }
        for (int i = 0; i < cfg->config.stdio.arg_count; i++) {
          cJSON *arg = cJSON_GetArrayItem(args, i);
          if (arg && cJSON_IsString(arg)) {
            strncpy(cfg->config.stdio.args[i], arg->valuestring, 127);
          }
        }
      }
    } else if (strcmp(type->valuestring, "stdio") == 0) {
      cfg->transport_type = MCP_TRANSPORT_STDIO;
      cJSON *command = cJSON_GetObjectItem(server, "command");
      if (command && cJSON_IsString(command)) {
        strncpy(cfg->config.stdio.command, command->valuestring, MCP_MAX_COMMAND - 1);
      }
      cJSON *args = cJSON_GetObjectItem(server, "args");
      if (args && cJSON_IsArray(args)) {
        cfg->config.stdio.arg_count = cJSON_GetArraySize(args);
        if (cfg->config.stdio.arg_count > MCP_MAX_ARGS) {
          cfg->config.stdio.arg_count = MCP_MAX_ARGS;
        }
        for (int i = 0; i < cfg->config.stdio.arg_count; i++) {
          cJSON *arg = cJSON_GetArrayItem(args, i);
          if (arg && cJSON_IsString(arg)) {
            strncpy(cfg->config.stdio.args[i], arg->valuestring, 127);
          }
        }
      }
    } else if (strcmp(type->valuestring, "sse") == 0) {
      cfg->transport_type = MCP_TRANSPORT_SSE;
      cJSON *url = cJSON_GetObjectItem(server, "url");
      if (url && cJSON_IsString(url)) {
        strncpy(cfg->config.sse.url, url->valuestring, MCP_MAX_URI - 1);
      }
    } else if (strcmp(type->valuestring, "http") == 0) {
      cfg->transport_type = MCP_TRANSPORT_HTTP;
      cJSON *url = cJSON_GetObjectItem(server, "url");
      if (url && cJSON_IsString(url)) {
        strncpy(cfg->config.http.url, url->valuestring, MCP_MAX_URI - 1);
      }
    } else if (strcmp(type->valuestring, "ws") == 0) {
      cfg->transport_type = MCP_TRANSPORT_WS;
      cJSON *url = cJSON_GetObjectItem(server, "url");
      if (url && cJSON_IsString(url)) {
        strncpy(cfg->config.ws.url, url->valuestring, MCP_MAX_URI - 1);
      }
    }

    cfg->scope = MCP_CONFIG_SCOPE_LOCAL;
    config->server_count++;
  }

  cJSON_Delete(root);
  return 0;
}

int mcp_config_add_server(mcp_config_t *config, const char *name, const mcp_server_config_t *server_config) {
  if (!config || !name || !server_config) return -1;
  if (config->server_count >= MCP_MAX_SERVERS) return -1;

  for (int i = 0; i < config->server_count; i++) {
    if (strcmp(config->servers[i].name, name) == 0) {
      return -1;
    }
  }

  memcpy(&config->servers[config->server_count], server_config, sizeof(mcp_server_config_t));
  config->server_count++;
  return 0;
}

int mcp_config_remove_server(mcp_config_t *config, const char *name) {
  if (!config || !name) return -1;

  for (int i = 0; i < config->server_count; i++) {
    if (strcmp(config->servers[i].name, name) == 0) {
      for (int j = i; j < config->server_count - 1; j++) {
        config->servers[j] = config->servers[j + 1];
      }
      config->server_count--;
      return 0;
    }
  }
  return -1;
}

mcp_server_config_t *mcp_config_get_server(mcp_config_t *config, const char *name) {
  if (!config || !name) return NULL;

  for (int i = 0; i < config->server_count; i++) {
    if (strcmp(config->servers[i].name, name) == 0) {
      return &config->servers[i];
    }
  }
  return NULL;
}

int mcp_config_get_all_servers(mcp_config_t *config, mcp_server_config_t **servers, int *count) {
  if (!config || !servers || !count) return -1;
  *servers = config->servers;
  *count = config->server_count;
  return 0;
}

int mcp_config_save_to_file(mcp_config_t *config, const char *path) {
  if (!config || !path) return -1;

  cJSON *root = cJSON_CreateObject();
  if (!root) return -1;

  cJSON *mcpServers = cJSON_CreateObject();
  if (!mcpServers) {
    cJSON_Delete(root);
    return -1;
  }
  cJSON_AddItemToObject(root, "mcpServers", mcpServers);

  for (int i = 0; i < config->server_count; i++) {
    mcp_server_config_t *srv = &config->servers[i];
    cJSON *server = cJSON_CreateObject();
    if (!server) continue;

    switch (srv->transport_type) {
      case MCP_TRANSPORT_STDIO:
        cJSON_AddStringToObject(server, "type", "stdio");
        if (srv->config.stdio.command[0]) {
          cJSON_AddStringToObject(server, "command", srv->config.stdio.command);
        }
        if (srv->config.stdio.arg_count > 0) {
          cJSON *args = cJSON_CreateArray();
          for (int j = 0; j < srv->config.stdio.arg_count; j++) {
            cJSON_AddItemToArray(args, cJSON_CreateString(srv->config.stdio.args[j]));
          }
          cJSON_AddItemToObject(server, "args", args);
        }
        break;
      case MCP_TRANSPORT_SSE:
        cJSON_AddStringToObject(server, "type", "sse");
        if (srv->config.sse.url[0]) {
          cJSON_AddStringToObject(server, "url", srv->config.sse.url);
        }
        break;
      case MCP_TRANSPORT_HTTP:
        cJSON_AddStringToObject(server, "type", "http");
        if (srv->config.http.url[0]) {
          cJSON_AddStringToObject(server, "url", srv->config.http.url);
        }
        break;
      case MCP_TRANSPORT_WS:
        cJSON_AddStringToObject(server, "type", "ws");
        if (srv->config.ws.url[0]) {
          cJSON_AddStringToObject(server, "url", srv->config.ws.url);
        }
        break;
      default:
        break;
    }

    cJSON_AddItemToObject(mcpServers, srv->name, server);
  }

  char *json = cJSON_PrintUnformatted(root);
  cJSON_Delete(root);

  if (!json) return -1;

  FILE *fp = fopen(path, "w");
  if (!fp) {
    free(json);
    return -1;
  }

  fputs(json, fp);
  fclose(fp);
  free(json);

  return 0;
}

char *mcp_config_get_config_path(mcp_config_scope_t scope) {
  static char path[512] = {0};

  const char *home = getenv("USERPROFILE");
  if (!home) home = getenv("HOME");
  if (!home) home = ".";

  switch (scope) {
    case MCP_CONFIG_SCOPE_USER:
      snprintf(path, sizeof(path), "%s/.claude.json", home);
      break;
    case MCP_CONFIG_SCOPE_PROJECT:
    case MCP_CONFIG_SCOPE_LOCAL:
      snprintf(path, sizeof(path), ".mcp.json");
      break;
    case MCP_CONFIG_SCOPE_ENTERPRISE:
      snprintf(path, sizeof(path), "%s/.claude/managed-mcp.json", home);
      break;
    default:
      snprintf(path, sizeof(path), ".mcp.json");
      break;
  }

  return path;
}

int mcp_config_get_scope_from_string(const char *scope_str, mcp_config_scope_t *scope) {
  if (!scope_str || !scope) return -1;
  *scope = string_to_scope(scope_str);
  return 0;
}