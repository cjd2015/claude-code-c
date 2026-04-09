#include "ccode/bridge/bridgeEnabled.h"
#include "ccode/utils/stddefs.h"

bool ccode_is_bridge_enabled(void) {
  return false;
}

bool ccode_is_bridge_enabled_blocking(void) {
  return false;
}

const char *ccode_get_bridge_disabled_reason(void) {
  return "Remote Control is not available in this build.";
}

bool ccode_is_env_less_bridge_enabled(void) {
  return false;
}

bool ccode_is_cse_shim_enabled(void) {
  return true;
}

const char *ccode_check_bridge_min_version(void) {
  return NULL;
}

bool ccode_get_ccr_auto_connect_default(void) {
  return false;
}

bool ccode_is_ccr_mirror_enabled(void) {
  return false;
}