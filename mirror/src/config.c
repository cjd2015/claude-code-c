#include "ccode/config.h"
#include "cJSON.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#define CCODE_MKDIR(path) _mkdir(path)
#define CCODE_GETENV getenv
#define CCODE_GETUSERPROFILE getenv("USERPROFILE")
#else

#define CCODE_MKDIR(path) mkdir(path, 0755)
#define CCODE_GETENV getenv
#define CCODE_GETUSERPROFILE getenv("HOME")
#endif

#define CONFIG_FILE ".claude-code-c.json"

static const char *ccode_config_default_path(void) {
  static char path[CCODE_CONFIG_MAX_PATH];
  
  const char *home = CCODE_GETUSERPROFILE;
  if (home) {
    snprintf(path, sizeof(path), "%s/%s", home, CONFIG_FILE);
    return path;
  }
  
  const char *xdg_config = CCODE_GETENV("XDG_CONFIG_HOME");
  if (xdg_config) {
    snprintf(path, sizeof(path), "%s/%s", xdg_config, CONFIG_FILE);
    return path;
  }
  
  snprintf(path, sizeof(path), "./%s", CONFIG_FILE);
  return path;
}

void ccode_config_init(ccode_config_t *config) {
  if (!config) return;
  
  memset(config, 0, sizeof(*config));
  
  strcpy(config->model, "claude-3-5-sonnet-20241022");
  strcpy(config->provider, "anthropic");
  config->max_tokens = 4096;
  config->temperature = 1.0;
  config->verbose = false;
  config->stream = true;
  strcpy(config->permission_mode, "default");
  strcpy(config->output_style, "auto");
  config->max_line_length = 120;
  config->show_includes = true;
}

int ccode_config_load(ccode_config_t *config) {
  if (!config) return -1;
  
  ccode_config_init(config);
  
  const char *path = ccode_config_default_path();
  
  FILE *f = fopen(path, "r");
  if (!f) {
    return 0;
  }
  
  fseek(f, 0, SEEK_END);
  long len = ftell(f);
  fseek(f, 0, SEEK_SET);
  
  char *content = (char *)malloc(len + 1);
  if (!content) {
    fclose(f);
    return -1;
  }
  
  fread(content, 1, len, f);
  content[len] = '\0';
  fclose(f);
  
  cJSON *json = cJSON_Parse(content);
  free(content);
  
  if (!json) {
    return -1;
  }
  
  cJSON *item;
  
  item = cJSON_GetObjectItem(json, "api_key");
  if (item && cJSON_IsString(item) && item->valuestring) {
    strncpy(config->api_key, item->valuestring, sizeof(config->api_key) - 1);
  }
  
  item = cJSON_GetObjectItem(json, "model");
  if (item && cJSON_IsString(item) && item->valuestring) {
    strncpy(config->model, item->valuestring, sizeof(config->model) - 1);
  }
  
  item = cJSON_GetObjectItem(json, "provider");
  if (item && cJSON_IsString(item) && item->valuestring) {
    strncpy(config->provider, item->valuestring, sizeof(config->provider) - 1);
  }
  
  item = cJSON_GetObjectItem(json, "max_tokens");
  if (item && cJSON_IsNumber(item)) {
    config->max_tokens = item->valueint;
  }
  
  item = cJSON_GetObjectItem(json, "temperature");
  if (item && cJSON_IsNumber(item)) {
    config->temperature = item->valuedouble;
  }
  
  item = cJSON_GetObjectItem(json, "verbose");
  if (item) {
    config->verbose = cJSON_IsTrue(item);
  }
  
  item = cJSON_GetObjectItem(json, "stream");
  if (item) {
    config->stream = cJSON_IsTrue(item);
  }
  
  item = cJSON_GetObjectItem(json, "permission_mode");
  if (item && cJSON_IsString(item) && item->valuestring) {
    strncpy(config->permission_mode, item->valuestring, sizeof(config->permission_mode) - 1);
  }
  
  item = cJSON_GetObjectItem(json, "output_style");
  if (item && cJSON_IsString(item) && item->valuestring) {
    strncpy(config->output_style, item->valuestring, sizeof(config->output_style) - 1);
  }
  
  item = cJSON_GetObjectItem(json, "max_line_length");
  if (item && cJSON_IsNumber(item)) {
    config->max_line_length = item->valueint;
  }
  
  item = cJSON_GetObjectItem(json, "show_includes");
  if (item) {
    config->show_includes = cJSON_IsTrue(item);
  }
  
  item = cJSON_GetObjectItem(json, "custom_instructions");
  if (item && cJSON_IsString(item) && item->valuestring) {
    strncpy(config->custom_instructions, item->valuestring, sizeof(config->custom_instructions) - 1);
  }
  
  cJSON_Delete(json);
  return 0;
}

int ccode_config_save(const ccode_config_t *config) {
  if (!config) return -1;
  
  cJSON *json = cJSON_CreateObject();
  if (!json) return -1;
  
  if (config->api_key[0]) {
    cJSON_AddStringToObject(json, "api_key", config->api_key);
  }
  
  cJSON_AddStringToObject(json, "model", config->model);
  cJSON_AddStringToObject(json, "provider", config->provider);
  cJSON_AddNumberToObject(json, "max_tokens", config->max_tokens);
  cJSON_AddNumberToObject(json, "temperature", config->temperature);
  cJSON_AddBoolToObject(json, "verbose", config->verbose);
  cJSON_AddBoolToObject(json, "stream", config->stream);
  cJSON_AddStringToObject(json, "permission_mode", config->permission_mode);
  cJSON_AddStringToObject(json, "output_style", config->output_style);
  cJSON_AddNumberToObject(json, "max_line_length", config->max_line_length);
  cJSON_AddBoolToObject(json, "show_includes", config->show_includes);
  
  if (config->custom_instructions[0]) {
    cJSON_AddStringToObject(json, "custom_instructions", config->custom_instructions);
  }
  
  const char *path = ccode_config_default_path();
  
  FILE *f = fopen(path, "w");
  if (!f) {
    cJSON_Delete(json);
    return -1;
  }
  
  char *str = cJSON_Print(json);
  if (str) {
    fprintf(f, "%s\n", str);
    free(str);
  }
  
  fclose(f);
  cJSON_Delete(json);
  
  return 0;
}

const char *ccode_config_get(const ccode_config_t *config, const char *key) {
  if (!config || !key) return NULL;
  
  if (strcmp(key, "api_key") == 0) return config->api_key;
  if (strcmp(key, "model") == 0) return config->model;
  if (strcmp(key, "provider") == 0) return config->provider;
  if (strcmp(key, "permission_mode") == 0) return config->permission_mode;
  if (strcmp(key, "output_style") == 0) return config->output_style;
  if (strcmp(key, "custom_instructions") == 0) return config->custom_instructions;
  
  return NULL;
}

int ccode_config_set(ccode_config_t *config, const char *key, const char *value) {
  if (!config || !key || !value) return -1;
  
  if (strcmp(key, "api_key") == 0) {
    strncpy(config->api_key, value, sizeof(config->api_key) - 1);
  } else if (strcmp(key, "model") == 0) {
    strncpy(config->model, value, sizeof(config->model) - 1);
  } else if (strcmp(key, "provider") == 0) {
    strncpy(config->provider, value, sizeof(config->provider) - 1);
  } else if (strcmp(key, "permission_mode") == 0) {
    strncpy(config->permission_mode, value, sizeof(config->permission_mode) - 1);
  } else if (strcmp(key, "output_style") == 0) {
    strncpy(config->output_style, value, sizeof(config->output_style) - 1);
  } else if (strcmp(key, "custom_instructions") == 0) {
    strncpy(config->custom_instructions, value, sizeof(config->custom_instructions) - 1);
  } else if (strcmp(key, "max_tokens") == 0) {
    config->max_tokens = atoi(value);
  } else if (strcmp(key, "temperature") == 0) {
    config->temperature = atof(value);
  } else if (strcmp(key, "max_line_length") == 0) {
    config->max_line_length = atoi(value);
  } else if (strcmp(key, "verbose") == 0) {
    config->verbose = (strcmp(value, "true") == 0 || strcmp(value, "1") == 0);
  } else if (strcmp(key, "stream") == 0) {
    config->stream = (strcmp(value, "true") == 0 || strcmp(value, "1") == 0);
  } else if (strcmp(key, "show_includes") == 0) {
    config->show_includes = (strcmp(value, "true") == 0 || strcmp(value, "1") == 0);
  } else {
    return -1;
  }
  
  return ccode_config_save(config);
}

int ccode_config_get_int(const ccode_config_t *config, const char *key, int default_value) {
  if (!config || !key) return default_value;
  
  if (strcmp(key, "max_tokens") == 0) return config->max_tokens;
  if (strcmp(key, "max_line_length") == 0) return config->max_line_length;
  
  return default_value;
}

double ccode_config_get_double(const ccode_config_t *config, const char *key, double default_value) {
  if (!config || !key) return default_value;
  
  if (strcmp(key, "temperature") == 0) return config->temperature;
  
  return default_value;
}

bool ccode_config_get_bool(const ccode_config_t *config, const char *key, bool default_value) {
  if (!config || !key) return default_value;
  
  if (strcmp(key, "verbose") == 0) return config->verbose;
  if (strcmp(key, "stream") == 0) return config->stream;
  if (strcmp(key, "show_includes") == 0) return config->show_includes;
  
  return default_value;
}
