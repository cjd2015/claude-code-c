#include "ccode/utils/envUtils.h"
#include "ccode/utils/stddefs.h"

static int str_equal_ignore_case(const char *a, const char *b) {
  while (*a && *b) {
    if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
    a++; b++;
  }
  return *a == *b;
}

static char config_home_dir[512] = {0};
static char teams_dir[512] = {0};

const char *ccode_get_claude_config_home_dir(void) {
  if (config_home_dir[0] == '\0') {
    const char *env_dir = getenv("CLAUDE_CONFIG_DIR");
    if (env_dir != NULL && env_dir[0] != '\0') {
      strncpy(config_home_dir, env_dir, sizeof(config_home_dir) - 1);
    } else {
      strcpy(config_home_dir, ".claude");
    }
    config_home_dir[sizeof(config_home_dir) - 1] = '\0';
  }
  return config_home_dir;
}

const char *ccode_get_teams_dir(void) {
  if (teams_dir[0] == '\0') {
    const char *home = ccode_get_claude_config_home_dir();
    size_t len = strlen(home);
    size_t remaining = sizeof(teams_dir) - len;
    if (remaining > 6) {
      strcpy(teams_dir, home);
      strcat(teams_dir, "/teams");
    }
  }
  return teams_dir;
}

int ccode_has_node_option(const char *flag) {
  const char *node_options = getenv("NODE_OPTIONS");
  if (node_options == NULL) return 0;
  return strstr(node_options, flag) != NULL;
}

int ccode_is_env_truthy(const char *env_var) {
  if (env_var == NULL || env_var[0] == '\0') return 0;
  const char *p = env_var;
  while (*p == ' ' || *p == '\t') p++;
  if (strcmp(p, "1") == 0) return 1;
  if (str_equal_ignore_case(p, "true")) return 1;
  if (str_equal_ignore_case(p, "yes")) return 1;
  if (str_equal_ignore_case(p, "on")) return 1;
  return 0;
}

int ccode_is_env_defined_falsy(const char *env_var) {
  if (env_var == NULL || env_var[0] == '\0') return 0;
  const char *p = env_var;
  while (*p == ' ' || *p == '\t') p++;
  if (strcmp(p, "0") == 0) return 1;
  if (str_equal_ignore_case(p, "false")) return 1;
  if (str_equal_ignore_case(p, "no")) return 1;
  if (str_equal_ignore_case(p, "off")) return 1;
  return 0;
}

int ccode_is_bare_mode(void) {
  const char *simple = getenv("CLAUDE_CODE_SIMPLE");
  if (simple != NULL && ccode_is_env_truthy(simple)) return 1;
  return 0;
}

const char *ccode_get_platform(void) {
  const char *os = getenv("OS");
  if (os != NULL && strstr(os, "Windows") != NULL) return "win32";
  return "unknown";
}