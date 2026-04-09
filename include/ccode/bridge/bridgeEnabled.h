#ifndef CCODE_BRIDGE_ENABLED_H
#define CCODE_BRIDGE_ENABLED_H

#include <stdbool.h>

bool ccode_is_bridge_enabled(void);
bool ccode_is_bridge_enabled_blocking(void);
const char *ccode_get_bridge_disabled_reason(void);
bool ccode_is_env_less_bridge_enabled(void);
bool ccode_is_cse_shim_enabled(void);
const char *ccode_check_bridge_min_version(void);
bool ccode_get_ccr_auto_connect_default(void);
bool ccode_is_ccr_mirror_enabled(void);

#endif