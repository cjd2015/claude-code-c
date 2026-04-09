#ifndef CCODE_BRIDGE_ENV_LESS_CONFIG_H
#define CCODE_BRIDGE_ENV_LESS_CONFIG_H

#include <stdbool.h>

bool ccode_check_env_less_bridge_min_version(const char *min_version);
const char *ccode_get_env_less_bridge_base_url(void);
const char *ccode_get_env_less_bridge_access_token(void);

#endif