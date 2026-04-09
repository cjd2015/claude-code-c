#include <string.h>
#include <stdlib.h>

#include "ccode/app.h"

#include "ccode/generated/manifest_stats.h"

#include "ccode/utils/stddefs.h"

static char *join_arguments(int argc, char **argv, int start_index) {
  int i;
  size_t total = 1;
  char *joined;
  char *cursor;

  for (i = start_index; i < argc; ++i) {
    total += strlen(argv[i]) + 1;
  }

  joined = (char *)malloc(total);
  if (joined == NULL) {
    return NULL;
  }

  cursor = joined;
  cursor[0] = '\0';

  for (i = start_index; i < argc; ++i) {
    size_t len = strlen(argv[i]);

    memcpy(cursor, argv[i], len);
    cursor += len;

    if (i + 1 < argc) {
      *cursor = ' ';
      cursor += 1;
    }
  }

  *cursor = '\0';
  return joined;
}

static void print_version(void) {
  printf("claude-code-c %s\n", CCODE_VERSION);
  printf("mapped source files: %d\n", CCODE_PORT_SOURCE_FILE_COUNT);
}

static void print_doctor(const ccode_app_t *app) {
  printf("claude-code-c doctor\n");
  printf("  mapped source files : %d\n", CCODE_PORT_SOURCE_FILE_COUNT);
  printf("  registered commands : %zu\n", app->command_count);
  printf("  registered tools    : %zu\n", app->tool_count);
  printf("  core modules        : %d\n", CCODE_PORT_CORE_MODULE_COUNT);
  printf("  session id          : %s\n", app->context.session_id);
  printf("  cwd                 : %s\n", app->context.cwd);
  printf("  project root        : %s\n", app->context.project_root);
  printf("  git repo            : %s\n", app->context.is_git_repo ? "yes" : "no");
  printf("  provider enabled    : %s\n", app->provider.enabled ? "yes" : "no");
  printf("  provider            : %s\n", app->provider.active_provider[0] != '\0' ? app->provider.active_provider : "(unset)");
  printf("  model               : %s\n", app->provider.active_model[0] != '\0' ? app->provider.active_model : "(provider default)");
  printf("  TypeScript files    : %d\n", CCODE_PORT_TS_FILE_COUNT);
  printf("  TSX files           : %d\n", CCODE_PORT_TSX_FILE_COUNT);
  printf("  JavaScript files    : %d\n", CCODE_PORT_JS_FILE_COUNT);
  printf("  manifest            : %s\n", CCODE_PORT_MANIFEST_PATH);
  printf("  summary             : %s\n", CCODE_PORT_SUMMARY_PATH);
}

static int handle_prompt(ccode_app_t *app, int argc, char **argv) {
  char *prompt;
  int rc;

  if (argc < 2) {
    fprintf(stderr, "prompt command requires text\n");
    return 1;
  }

  prompt = join_arguments(argc, argv, 1);
  if (prompt == NULL) {
    fprintf(stderr, "failed to allocate prompt buffer\n");
    return 1;
  }

  rc = ccode_app_submit_prompt(app, prompt, 1);
  free(prompt);
  return rc;
}

static int handle_invoke_tool(ccode_app_t *app, int argc, char **argv) {
  char *payload = NULL;
  int rc;

  if (argc < 2) {
    fprintf(stderr, "invoke-tool requires a tool name\n");
    return 1;
  }

  if (argc > 2) {
    payload = join_arguments(argc, argv, 2);
    if (payload == NULL) {
      fprintf(stderr, "failed to allocate tool payload buffer\n");
      return 1;
    }
  }

  rc = ccode_invoke_tool(app, argv[1], payload != NULL ? payload : "");
  free(payload);
  return rc;
}

static int handle_stub_command(const ccode_command_t *command) {
  printf("command '%s' is mapped to %s but is not ported yet\n",
         command->name,
         command->source_module);
  return 0;
}

int ccode_dispatch_command(struct ccode_app *app, int argc, char **argv) {
  const char *name;
  const ccode_command_t *command;

  if (app == NULL || argc <= 0 || argv == NULL) {
    return 1;
  }

  name = argv[0];

  if (strcmp(name, "help") == 0 || strcmp(name, "--help") == 0 || strcmp(name, "-h") == 0) {
    ccode_app_print_usage(app, "claude-code-c");
    return 0;
  }

  if (strcmp(name, "version") == 0) {
    print_version();
    return 0;
  }

  if (strcmp(name, "doctor") == 0) {
    if (ccode_app_refresh_context(app) != 0) {
      return 1;
    }
    print_doctor(app);
    return 0;
  }

  if (strcmp(name, "context") == 0) {
    if (ccode_app_refresh_context(app) != 0) {
      return 1;
    }
    ccode_print_context_snapshot(&app->context);
    return 0;
  }

  if (strcmp(name, "status") == 0) {
    ccode_print_port_status();
    printf("\n");
    ccode_print_app_state(&app->app_state);
    return 0;
  }

  if (strcmp(name, "module") == 0) {
    if (argc < 2) {
      fprintf(stderr, "module command requires a core module key\n");
      return 1;
    }
    return ccode_print_core_module_detail(argv[1]);
  }

  if (strcmp(name, "commands") == 0) {
    ccode_print_command_list();
    return 0;
  }

  if (strcmp(name, "tools") == 0) {
    ccode_print_tool_list();
    return 0;
  }

  if (strcmp(name, "sessions") == 0) {
    ccode_session_store_list();
    return 0;
  }

  if (strcmp(name, "resume") == 0) {
    const char *session_id = argc >= 2 ? argv[1] : "";
    if (ccode_app_load_session(app, session_id) != 0) {
      fprintf(stderr, "failed to resume session\n");
      return 1;
    }
    printf("session resumed: %s\n", app->bootstrap.session_id);
    ccode_print_app_state(&app->app_state);
    return 0;
  }

  if (strcmp(name, "save") == 0) {
    if (ccode_app_save_session(app) != 0) {
      fprintf(stderr, "failed to save session\n");
      return 1;
    }
    printf("session saved: %s\n", app->bootstrap.session_id);
    return 0;
  }

  if (strcmp(name, "provider") == 0) {
    if (argc >= 3 && strcmp(argv[1], "use") == 0) {
      if (ccode_provider_set_active_provider(&app->provider, argv[2]) != 0) {
        return 1;
      }
      ccode_provider_print_status(&app->provider);
      return 0;
    }
    ccode_provider_print_status(&app->provider);
    return 0;
  }

  if (strcmp(name, "model") == 0) {
    if (argc < 2) {
      fprintf(stderr, "model command requires a model name\n");
      return 1;
    }
    if (ccode_provider_set_model(&app->provider, argv[1]) != 0) {
      return 1;
    }
    ccode_provider_print_status(&app->provider);
    return 0;
  }

  if (strcmp(name, "repl") == 0) {
    return ccode_app_run_repl(app);
  }

  if (strcmp(name, "prompt") == 0) {
    return handle_prompt(app, argc, argv);
  }

  if (strcmp(name, "invoke-tool") == 0) {
    return handle_invoke_tool(app, argc, argv);
  }

  command = ccode_find_command(name);
  if (command != NULL) {
    return handle_stub_command(command);
  }

  fprintf(stderr, "unknown command: %s\n", name);
  ccode_app_print_usage(app, "claude-code-c");
  return 1;
}
