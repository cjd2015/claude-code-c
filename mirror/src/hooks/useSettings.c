#include "useSettings.h"
#include "ccode/config.h"
#include "ccode/utils/stddefs.h"

static settings_t g_settings;

void settings_load(void) {
  ccode_config_t config;
  ccode_config_init(&config);
  ccode_config_load(&config);

  strncpy(g_settings.permission_mode, config.permission_mode, sizeof(g_settings.permission_mode) - 1);
  strncpy(g_settings.output_style, config.output_style, sizeof(g_settings.output_style) - 1);
  g_settings.max_line_length = config.max_line_length;
  g_settings.show_includes = config.show_includes;
  g_settings.verbose = config.verbose;
  g_settings.stream = config.stream;
  strncpy(g_settings.model, config.model, sizeof(g_settings.model) - 1);
  strncpy(g_settings.provider, config.provider, sizeof(g_settings.provider) - 1);
  g_settings.max_tokens = config.max_tokens;
  g_settings.temperature = config.temperature;
  strncpy(g_settings.custom_instructions, config.custom_instructions, sizeof(g_settings.custom_instructions) - 1);
}

const settings_t *use_settings(void) {
  if (g_settings.model[0] == '\0') {
    settings_load();
  }
  return &g_settings;
}

settings_t *use_settings_mutable(void) {
  if (g_settings.model[0] == '\0') {
    settings_load();
  }
  return &g_settings;
}
