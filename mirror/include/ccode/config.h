#ifndef CCODE_CONFIG_H
#define CCODE_CONFIG_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_CONFIG_MAX_PATH 512
#define CCODE_CONFIG_MAX_KEY 64
#define CCODE_CONFIG_MAX_VALUE 256

typedef struct {
  char api_key[256];
  char model[64];
  char provider[64];
  int max_tokens;
  double temperature;
  bool verbose;
  bool stream;
  char permission_mode[32];
  char output_style[32];
  int max_line_length;
  bool show_includes;
  char custom_instructions[1024];
} ccode_config_t;

int ccode_config_load(ccode_config_t *config);
int ccode_config_save(const ccode_config_t *config);
void ccode_config_init(ccode_config_t *config);

const char *ccode_config_get(const ccode_config_t *config, const char *key);
int ccode_config_set(ccode_config_t *config, const char *key, const char *value);

int ccode_config_get_int(const ccode_config_t *config, const char *key, int default_value);
double ccode_config_get_double(const ccode_config_t *config, const char *key, double default_value);
bool ccode_config_get_bool(const ccode_config_t *config, const char *key, bool default_value);

#endif
