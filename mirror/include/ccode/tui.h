#ifndef CCODE_TUI_H
#define CCODE_TUI_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_TUI_MAX_MESSAGE_LENGTH 4096
#define CCODE_TUI_MAX_TOOL_NAME 64
#define CCODE_TUI_MAX_TOOL_ARGS 8192
#define CCODE_TUI_MAX_HISTORY 100
#define CCODE_TUI_MAX_LINES 1000

typedef enum {
  CCODE_TUI_MESSAGE_USER,
  CCODE_TUI_MESSAGE_ASSISTANT,
  CCODE_TUI_MESSAGE_SYSTEM,
  CCODE_TUI_MESSAGE_TOOL_RESULT,
  CCODE_TUI_MESSAGE_TOOL_USE
} ccode_tui_message_type_t;

typedef enum {
  CCODE_TUI_PERMISSION_ALLOW,
  CCODE_TUI_PERMISSION_DENY,
  CCODE_TUI_PERMISSION_BAIL
} ccode_tui_permission_result_t;

typedef struct {
  ccode_tui_message_type_t type;
  char content[CCODE_TUI_MAX_MESSAGE_LENGTH];
  size_t content_length;
  bool is_thinking;
  char tool_name[CCODE_TUI_MAX_TOOL_NAME];
  bool is_error;
} ccode_tui_message_t;

typedef struct {
  char tool_name[CCODE_TUI_MAX_TOOL_NAME];
  char tool_args[CCODE_TUI_MAX_TOOL_ARGS];
  bool is_running;
  bool is_complete;
  bool has_error;
} ccode_tui_tool_call_t;

typedef enum {
  CCODE_TUI_STATUS_IDLE,
  CCODE_TUI_STATUS_THINKING,
  CCODE_TUI_STATUS_WORKING,
  CCODE_TUI_STATUS_WAITING,
  CCODE_TUI_STATUS_STREAMING
} ccode_tui_status_t;

typedef struct {
  ccode_tui_status_t status;
  char current_tool[CCODE_TUI_MAX_TOOL_NAME];
  int prompt_count;
  int tool_call_count;
  double session_cost;
  double input_tokens;
  double output_tokens;
} ccode_tui_state_t;

typedef struct ccode_tui ccode_tui_t;

ccode_tui_t *ccode_tui_create(void);
void ccode_tui_destroy(ccode_tui_t *tui);

void ccode_tui_clear_screen(ccode_tui_t *tui);
void ccode_tui_render(ccode_tui_t *tui);
void ccode_tui_refresh(ccode_tui_t *tui);

void ccode_tui_add_message(ccode_tui_t *tui, const ccode_tui_message_t *message);
void ccode_tui_add_tool_call(ccode_tui_t *tui, const ccode_tui_tool_call_t *tool_call);
void ccode_tui_update_tool_status(ccode_tui_t *tui, const char *tool_name, bool complete, bool has_error);
void ccode_tui_update_status(ccode_tui_t *tui, ccode_tui_status_t status);
void ccode_tui_set_streaming(ccode_tui_t *tui, bool streaming);

void ccode_tui_set_prompt(ccode_tui_t *tui, const char *prompt);
char *ccode_tui_read_input(ccode_tui_t *tui);

void ccode_tui_print_welcome(ccode_tui_t *tui);
void ccode_tui_print_help(ccode_tui_t *tui);
void ccode_tui_print_message(ccode_tui_t *tui, const char *message);
void ccode_tui_print_statusline(ccode_tui_t *tui);

int ccode_tui_init_colors(ccode_tui_t *tui);

void ccode_tui_get_state(ccode_tui_t *tui, ccode_tui_state_t *state);
void ccode_tui_inc_prompt_count(ccode_tui_t *tui);

int ccode_tui_prompt_permission(
  ccode_tui_t *tui,
  const char *title,
  const char *message,
  const char *details
);

void ccode_tui_set_model(ccode_tui_t *tui, const char *model);
void ccode_tui_set_session_info(ccode_tui_t *tui, const char *session_id, const char *cwd);

int ccode_tui_add_to_history(ccode_tui_t *tui, const char *command);
const char *ccode_tui_get_history(ccode_tui_t *tui, int index);
int ccode_tui_history_size(ccode_tui_t *tui);

void ccode_tui_setup_interrupt_handler(void);
int ccode_tui_check_interrupt(void);
void ccode_tui_clear_interrupt(void);

int ccode_tui_read_line(ccode_tui_t *tui, char *buffer, size_t size);
int ccode_tui_get_terminal_width(void);
int ccode_tui_get_terminal_height(void);

#endif