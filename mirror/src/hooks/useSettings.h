#ifndef USE_SETTINGS_H
#define USE_SETTINGS_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
  char permission_mode[64];
  char output_style[32];
  int max_line_length;
  bool show_includes;
  bool verbose;
  bool stream;
  char model[128];
  char provider[64];
  int max_tokens;
  double temperature;
  char custom_instructions[4096];
} settings_t;

const settings_t *use_settings(void);
settings_t *use_settings_mutable(void);

#endif
