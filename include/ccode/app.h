#ifndef CCODE_APP_H
#define CCODE_APP_H

#include <stddef.h>

#include "ccode/app_state_reducer.h"
#include "ccode/app_state_store.h"
#include "ccode/bootstrap_state.h"
#include "ccode/command.h"
#include "ccode/context.h"
#include "ccode/port_status.h"
#include "ccode/provider.h"
#include "ccode/query_engine.h"
#include "ccode/session_store.h"
#include "ccode/tool.h"

#define CCODE_VERSION "0.1.0"

typedef struct ccode_app {
  ccode_bootstrap_state_t bootstrap;
  ccode_context_snapshot_t context;
  ccode_app_state_t app_state;
  ccode_provider_state_t provider;
  ccode_query_engine_t engine;
  const ccode_command_t *commands;
  size_t command_count;
  const ccode_tool_t *tools;
  size_t tool_count;
} ccode_app_t;

int ccode_app_init(ccode_app_t *app);
void ccode_app_shutdown(ccode_app_t *app);
int ccode_app_refresh_context(ccode_app_t *app);
void ccode_app_reset_session(ccode_app_t *app);
int ccode_app_save_session(const ccode_app_t *app);
int ccode_app_load_session(ccode_app_t *app, const char *session_id_or_empty);
int ccode_app_submit_prompt(ccode_app_t *app, const char *prompt, int print_state);
void ccode_app_print_transcript(const ccode_app_t *app);
int ccode_app_run_repl(ccode_app_t *app);
int ccode_app_run(ccode_app_t *app, int argc, char **argv);
void ccode_app_print_usage(const ccode_app_t *app, const char *program_name);

#endif
