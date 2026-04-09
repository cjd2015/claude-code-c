#ifndef CCODE_BRIDGE_TYPES_H
#define CCODE_BRIDGE_TYPES_H

#include <stdint.h>
#include <stdbool.h>

#define DEFAULT_SESSION_TIMEOUT_MS (24 * 60 * 60 * 1000)

#define BRIDGE_LOGIN_INSTRUCTION \
  "Remote Control is only available with claude.ai subscriptions. Please use `/login` to sign in with your claude.ai account."

#define BRIDGE_LOGIN_ERROR \
  "Error: You must be logged in to use Remote Control.\n\n" BRIDGE_LOGIN_INSTRUCTION

#define REMOTE_CONTROL_DISCONNECTED_MSG "Remote Control disconnected."

typedef enum {
  WORK_TYPE_SESSION,
  WORK_TYPE_HEALTHCHECK
} work_type_t;

typedef struct {
  work_type_t type;
  char id[64];
} work_data_t;

typedef struct {
  char id[64];
  char type[16];
  char environment_id[64];
  char state[32];
  work_data_t data;
  char secret[512];
  char created_at[32];
} work_response_t;

typedef enum {
  SESSION_DONE_COMPLETED,
  SESSION_DONE_FAILED,
  SESSION_DONE_INTERRUPTED
} session_done_status_t;

typedef enum {
  SESSION_ACTIVITY_TOOL_START,
  SESSION_ACTIVITY_TEXT,
  SESSION_ACTIVITY_RESULT,
  SESSION_ACTIVITY_ERROR
} session_activity_type_t;

typedef struct {
  session_activity_type_t type;
  char summary[128];
  int64_t timestamp;
} session_activity_t;

typedef enum {
  SPAWN_MODE_SINGLE_SESSION,
  SPAWN_MODE_WORKTREE,
  SPAWN_MODE_SAME_DIR
} spawn_mode_t;

typedef enum {
  BRIDGE_WORKER_TYPE_CLAUDE_CODE,
  BRIDGE_WORKER_TYPE_CLAUDE_CODE_ASSISTANT
} bridge_worker_type_t;

typedef struct {
  char dir[512];
  char machine_name[128];
  char branch[128];
  char git_repo_url[256];
  int max_sessions;
  spawn_mode_t spawn_mode;
  bool verbose;
  bool sandbox;
  char bridge_id[64];
  char worker_type[64];
  char environment_id[64];
  char reuse_environment_id[64];
  char api_base_url[256];
  char session_ingress_url[256];
  char debug_file[512];
  int64_t session_timeout_ms;
} bridge_config_t;

#endif