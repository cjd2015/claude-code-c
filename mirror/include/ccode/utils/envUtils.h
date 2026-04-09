#ifndef CCODE_UTILS_ENV_UTILS_H
#define CCODE_UTILS_ENV_UTILS_H

#include <stdbool.h>

const char *ccode_get_claude_config_home_dir(void);
const char *ccode_get_teams_dir(void);
int ccode_has_node_option(const char *flag);
int ccode_is_env_truthy(const char *env_var);
int ccode_is_env_defined_falsy(const char *env_var);
int ccode_is_bare_mode(void);
const char *ccode_get_platform(void);

#endif