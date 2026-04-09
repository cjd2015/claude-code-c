#ifndef CCODE_TUI_H
#define CCODE_TUI_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_TUI_MAX_MESSAGE_LENGTH 4096
#define CCODE_TUI_MAX_TOOL_NAME 64
#define CCODE_TUI_MAX_TOOL_ARGS 8192

typedef enum {
  CCODE_TUI_MESSAGE_USER,
  CCODE_TUI_MESSAGE_ASSISTANT,
  CCODE_TUI_MESSAGE_SYSTEM,
  CCODE_TUI_MESSAGE_TOOL_RESULT
} ccode_tui_message_type_t;

typedef struct {
  ccode_tui_message_type_t type;
  char content[CCODE_TUI_MAX_MESSAGE_LENGTH];
  size_t content_length;
  bool is_thinking;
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
  CCODE_TUI_STATUS_WAITING
} ccode_tui_status_t;

typedef struct {
  ccode_tui_status_t status;
  char current_tool[CCODE_TUI_MAX_TOOL_NAME];
  int prompt_count;
  int tool_call_count;
  double session_cost;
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

void ccode_tui_set_prompt(ccode_tui_t *tui, const char *prompt);
char *ccode_tui_read_input(ccode_tui_t *tui);

void ccode_tui_print_welcome(ccode_tui_t *tui);
void ccode_tui_print_help(ccode_tui_t *tui);
void ccode_tui_print_message(ccode_tui_t *tui, const char *message);

int ccode_tui_init_colors(ccode_tui_t *tui);

#endif