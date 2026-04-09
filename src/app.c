#include <string.h>

#include "ccode/app.h"
#include "ccode/tui.h"
#include "ccode/llm.h"
#include "ccode/tool_system.h"

#include "ccode/generated/manifest_stats.h"
#include "ccode/utils/stddefs.h"

int ccode_app_init(ccode_app_t *app) {
  if (app == NULL) {
    return 1;
  }

  memset(app, 0, sizeof(*app));
  if (ccode_bootstrap_state_init(&app->bootstrap) != 0) {
    return 1;
  }
  if (ccode_context_collect(&app->bootstrap, &app->context) != 0) {
    return 1;
  }
  ccode_app_state_init(&app->app_state);
  if (ccode_provider_state_init(&app->provider) != 0) {
    return 1;
  }
  app->commands = ccode_command_registry(&app->command_count);
  app->tools = ccode_tool_registry(&app->tool_count);
  ccode_query_engine_init(&app->engine);
  return 0;
}

void ccode_app_shutdown(ccode_app_t *app) {
  if (app == NULL) {
    return;
  }

  ccode_query_engine_shutdown(&app->engine);
}

int ccode_app_refresh_context(ccode_app_t *app) {
  if (app == NULL) {
    return 1;
  }

  ccode_bootstrap_state_touch(&app->bootstrap);
  return ccode_context_collect(&app->bootstrap, &app->context);
}

void ccode_app_reset_session(ccode_app_t *app) {
  if (app == NULL) {
    return;
  }

  ccode_query_engine_reset(&app->engine);
  ccode_app_state_init(&app->app_state);
}

int ccode_app_save_session(const ccode_app_t *app) {
  return ccode_session_store_save(app);
}

int ccode_app_load_session(ccode_app_t *app, const char *session_id_or_empty) {
  return ccode_session_store_load(app, session_id_or_empty);
}

int ccode_app_submit_prompt(ccode_app_t *app, const char *prompt, int print_state) {
  int rc;

  if (app == NULL || prompt == NULL || *prompt == '\0') {
    return 1;
  }

  if (ccode_app_refresh_context(app) != 0) {
    fprintf(stderr, "failed to refresh runtime context\n");
    return 1;
  }

  rc = ccode_query_engine_submit(
    &app->engine,
    app,
    &app->bootstrap,
    &app->context,
    prompt,
    app->command_count,
    app->tool_count
  );

  if (rc == 0) {
    ccode_app_state_transition_t transition;

    transition.prompt_submitted = 1;
    transition.tool_suggested = app->engine.last_action == CCODE_QUERY_ACTION_SUGGEST_TOOL;
    transition.suggested_tool = app->engine.last_selected_tool;
    transition.transcript_messages = app->engine.message_count;
    ccode_on_change_app_state(&app->app_state, &transition);

    if (print_state) {
      printf("\n");
      ccode_print_app_state(&app->app_state);
    }

    ccode_session_store_save(app);
  }

  return rc;
}

void ccode_app_print_transcript(const ccode_app_t *app) {
  const ccode_message_t *messages;
  size_t count;
  size_t i;

  if (app == NULL) {
    return;
  }

  messages = ccode_query_engine_messages(&app->engine);
  count = ccode_query_engine_message_count(&app->engine);

  printf("transcript (%zu messages)\n", count);
  for (i = 0; i < count; ++i) {
    const char *role = ccode_message_role_name(messages[i].role);
    const char *content = messages[i].content != NULL ? messages[i].content : "";
    size_t preview_length = strlen(content);

    if (preview_length > 240) {
      preview_length = 240;
    }

    printf("  [%zu] %s: %.*s%s\n",
           i + 1,
           role,
           (int)preview_length,
           content,
           strlen(content) > preview_length ? " ... (truncated)" : "");
  }
}

static void ccode_trim_newline(char *text) {
  size_t length;

  if (text == NULL) {
    return;
  }

  length = strlen(text);
  while (length > 0 && (text[length - 1] == '\n' || text[length - 1] == '\r')) {
    text[length - 1] = '\0';
    length -= 1;
  }
}

static char *ccode_trim_whitespace(char *text) {
  char *start = text;
  char *end;

  if (text == NULL) {
    return NULL;
  }

  while (*start != '\0' && isspace((unsigned char)*start)) {
    start++;
  }

  end = start + strlen(start);
  while (end > start && isspace((unsigned char)*(end - 1))) {
    end--;
  }
  *end = '\0';

  return start;
}

static int ccode_equals_ignore_case(const char *left, const char *right) {
  if (left == NULL || right == NULL) {
    return 0;
  }

  while (*left != '\0' && *right != '\0') {
    if (tolower((unsigned char)*left) != tolower((unsigned char)*right)) {
      return 0;
    }
    left++;
    right++;
  }

  return *left == '\0' && *right == '\0';
}

static void process_tool_command(ccode_tui_t *tui, ccode_tool_system_t *tools, char *input) {
  char *space = strchr(input, ' ');
  if (space == NULL) {
    ccode_tui_print_message(tui, "Tool command format: <tool> <args>");
    return;
  }
  
  *space = '\0';
  char *args = space + 1;
  
  ccode_tool_call_t result;
  int rc = ccode_tool_system_execute(tools, input, args, &result);
  
  if (rc == 0) {
    ccode_tui_print_message(tui, "\n--- Tool Result ---");
    ccode_tui_print_message(tui, result.result);
  } else {
    ccode_tui_print_message(tui, "\n[Tool execution failed]");
  }
}

static void stream_output_callback(const char *text, size_t len, void *user_data) {
  (void)user_data;
  if (text && len > 0) {
    printf("%.*s", (int)len, text);
    fflush(stdout);
  }
}

static void process_llm_response(ccode_tui_t *tui, ccode_llm_t *llm, char *input) {
  if (ccode_llm_has_api_key(llm)) {
    printf("\n");
    
    ccode_llm_response_t response;
    int rc = ccode_llm_chat_stream(llm, NULL, input, NULL, 
                                   &stream_output_callback, 
                                   NULL, &response);
    
    if (rc == 0) {
      printf("\n");
      ccode_tui_inc_prompt_count(tui);
    } else {
      printf("\n[Error calling LLM]\n");
    }
  } else {
    ccode_llm_response_t response;
    int rc = ccode_llm_chat(llm, NULL, input, NULL, &response);
    
    if (rc == 0) {
      ccode_tui_print_message(tui, "\n");
      ccode_tui_print_message(tui, response.content);
      ccode_tui_inc_prompt_count(tui);
    } else {
      ccode_tui_print_message(tui, "\n[Error calling LLM]");
    }
  }
}

int ccode_app_run_repl(ccode_app_t *app) {
  ccode_tui_t *tui;
  ccode_llm_t *llm;
  ccode_tool_system_t *tools;
  int running = 1;

  if (app == NULL) {
    return 1;
  }

  // Initialize components
  tui = ccode_tui_create();
  if (tui == NULL) {
    fprintf(stderr, "failed to create TUI\n");
    return 1;
  }
  
  llm = ccode_llm_create();
  if (llm == NULL) {
    fprintf(stderr, "failed to create LLM\n");
    ccode_tui_destroy(tui);
    return 1;
  }
  
  const char *active_provider = app->provider.active_provider;
  const char *api_key_env = NULL;
  const char *base_url = NULL;
  
  char *env_base_url = getenv("CCODE_BASE_URL");
  char *env_api_key = getenv("CCODE_API_KEY");
  char *env_provider_type = getenv("CCODE_PROVIDER_TYPE");
  
  if (env_base_url != NULL && strlen(env_base_url) > 0) {
    base_url = env_base_url;
    ccode_llm_set_provider(llm, CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE);
    ccode_llm_set_api_url(llm, base_url);
    if (env_api_key != NULL && strlen(env_api_key) > 0) {
      ccode_llm_set_api_key(llm, env_api_key);
    } else if (env_provider_type != NULL) {
      api_key_env = getenv("CCODE_API_KEY_ENV");
      if (api_key_env != NULL) {
        char *api_key = getenv(api_key_env);
        if (api_key != NULL) {
          ccode_llm_set_api_key(llm, api_key);
        }
      }
    }
    char *env_model = getenv("CCODE_MODEL");
    if (env_model != NULL && strlen(env_model) > 0) {
      ccode_llm_set_model_name(llm, env_model);
    }
  } else if (strcmp(active_provider, "deepseek") == 0) {
    api_key_env = "DEEPSEEK_API_KEY";
    base_url = "https://api.deepseek.com/v1";
    ccode_llm_set_provider(llm, CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE);
    ccode_llm_set_api_url(llm, base_url);
    if (app->provider.active_model[0]) {
      ccode_llm_set_model_name(llm, app->provider.active_model);
    } else {
      ccode_llm_set_model_name(llm, "deepseek-chat");
    }
    char *api_key = getenv(api_key_env);
    if (api_key != NULL) {
      ccode_llm_set_api_key(llm, api_key);
    }
  } else if (strcmp(active_provider, "openai") == 0) {
    api_key_env = "OPENAI_API_KEY";
    base_url = "https://api.openai.com/v1";
    ccode_llm_set_provider(llm, CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE);
    ccode_llm_set_api_url(llm, base_url);
    if (app->provider.active_model[0]) {
      ccode_llm_set_model_name(llm, app->provider.active_model);
    } else {
      ccode_llm_set_model_name(llm, "gpt-4o-mini");
    }
    char *api_key = getenv(api_key_env);
    if (api_key != NULL) {
      ccode_llm_set_api_key(llm, api_key);
    }
  } else if (strcmp(active_provider, "qwen") == 0) {
    api_key_env = "DASHSCOPE_API_KEY";
    base_url = "https://dashscope.aliyuncs.com/compatible-mode/v1";
    ccode_llm_set_provider(llm, CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE);
    ccode_llm_set_api_url(llm, base_url);
    if (app->provider.active_model[0]) {
      ccode_llm_set_model_name(llm, app->provider.active_model);
    } else {
      ccode_llm_set_model_name(llm, "qwen-plus");
    }
    char *api_key = getenv(api_key_env);
    if (api_key != NULL) {
      ccode_llm_set_api_key(llm, api_key);
    }
  } else if (strcmp(active_provider, "moonshot") == 0) {
    api_key_env = "MOONSHOT_API_KEY";
    base_url = "https://api.moonshot.cn/v1";
    ccode_llm_set_provider(llm, CCODE_LLM_PROVIDER_OPENAI_COMPATIBLE);
    ccode_llm_set_api_url(llm, base_url);
    if (app->provider.active_model[0]) {
      ccode_llm_set_model_name(llm, app->provider.active_model);
    } else {
      ccode_llm_set_model_name(llm, "moonshot-v1-8k");
    }
    char *api_key = getenv(api_key_env);
    if (api_key != NULL) {
      ccode_llm_set_api_key(llm, api_key);
    }
  } else {
    api_key_env = "ANTHROPIC_API_KEY";
    base_url = "https://api.anthropic.com";
    ccode_llm_set_provider(llm, CCODE_LLM_PROVIDER_ANTHROPIC);
    ccode_llm_set_api_url(llm, base_url);
    char *api_key = getenv(api_key_env);
    if (api_key != NULL) {
      ccode_llm_set_api_key(llm, api_key);
    }
  }
  
  tools = ccode_tool_system_create();
  if (tools == NULL) {
    fprintf(stderr, "failed to create tool system\n");
    ccode_llm_destroy(llm);
    ccode_tui_destroy(tui);
    return 1;
  }

  ccode_tui_init_colors(tui);
  ccode_bootstrap_state_set_interactive(&app->bootstrap, 1);

  ccode_tui_print_welcome(tui);
  
  printf("Tool system: %d tools available\n", ccode_tool_system_get_tool_count(tools));
  printf("LLM: %s\n", ccode_llm_has_api_key(llm) ? "API key configured" : "No API key (stub mode)");
  printf("\n");

  while (running) {
    char *input = ccode_tui_read_input(tui);
    
    if (input == NULL) {
      printf("\n");
      break;
    }

    if (input[0] == '\0') {
      continue;
    }

    if (input[0] == '/') {
      if (strcmp(input, "/quit") == 0 || strcmp(input, "/exit") == 0) {
        printf("Goodbye!\n");
        running = 0;
      } else if (strcmp(input, "/help") == 0) {
        ccode_tui_print_help(tui);
        printf("\n=== Tool Commands ===\n");
        printf("  run <command>   - Execute shell command\n");
        printf("  read <file>    - Read file contents\n");
        printf("  list <pattern>- Find files\n");
        printf("  grep <pattern>|<filename> - Search in files\n");
        printf("  tools          - List available tools\n");
      } else if (strcmp(input, "/clear") == 0) {
        ccode_tui_clear_screen(tui);
      } else if (strcmp(input, "/status") == 0) {
        ccode_tui_update_status(tui, CCODE_TUI_STATUS_IDLE);
        printf("Session: %s\n", app->bootstrap.session_id);
        printf("Turns: %zu\n", app->engine.submitted_turns);
        printf("LLM: %s\n", ccode_llm_has_api_key(llm) ? "Configured" : "Not configured");
        } else if (strcmp(input, "/doctor") == 0) {
        if (ccode_app_refresh_context(app) == 0) {
          printf("claude-code-c doctor\n");
          printf("  session id   : %s\n", app->context.session_id);
          printf("  cwd          : %s\n", app->context.cwd);
          printf("  API key      : %s\n", 
                 ccode_llm_has_api_key(llm) ? "configured" : "(not set)");
        }
      } else if (strcmp(input, "/sessions") == 0) {
        ccode_session_store_list();
      } else if (strcmp(input, "/tools") == 0) {
        ccode_tool_system_list_tools(tools);
      } else if (strcmp(input, "/commands") == 0) {
        ccode_print_command_list();
      } else if (strcmp(input, "/messages") == 0) {
        ccode_app_print_transcript(app);
      } else if (strcmp(input, "/api-key") == 0) {
        printf("API key: %s\n", ccode_llm_has_api_key(llm) ? "configured" : "(not set)");
        printf("Set with: set ANTHROPIC_API_KEY=your_key\n");
      } else if (strcmp(input, "/history") == 0) {
        printf("Command history:\n");
        int count = ccode_tui_history_size(tui);
        for (int i = 0; i < count; i++) {
          const char *cmd = ccode_tui_get_history(tui, i);
          if (cmd) printf("  %d: %s\n", i + 1, cmd);
        }
      } else if (strcmp(input, "/tokens") == 0) {
        printf("Token usage:\n");
        printf("  Prompts: %zu\n", app->engine.submitted_turns);
        printf("  Messages: %zu\n", app->engine.message_count);
      } else if (strcmp(input, "/cost") == 0) {
        ccode_tui_state_t tstate;
        ccode_tui_get_state(tui, &tstate);
        printf("Session cost: $%.4f\n", tstate.session_cost);
      } else if (strcmp(input, "/models") == 0) {
        printf("Available models:\n");
        printf("  - claude-3-5-sonnet (default)\n");
        printf("  - claude-3-opus\n");
        printf("  - claude-3-haiku\n");
        printf("  - claude-3-5-haiku\n");
      } else if (strcmp(input, "/resume") == 0) {
        printf("Loading previous session...\n");
        if (ccode_app_load_session(app, "") == 0) {
          printf("Session loaded successfully\n");
        } else {
          printf("No previous session found\n");
        }
      } else if (strcmp(input, "/save") == 0) {
        if (ccode_app_save_session(app) == 0) {
          printf("Session saved\n");
        } else {
          printf("Failed to save session\n");
        }
      } else if (strcmp(input, "/model") == 0) {
        printf("Current model: %s\n", 
               app->provider.active_model[0] ? app->provider.active_model : "claude-3-5-sonnet");
      } else {
        printf("Unknown command: %s\n", input);
        printf("Type /help for available commands\n");
      }
      continue;
    }
    
    // Handle tool commands (run, read, list, grep)
    if (strncmp(input, "run ", 4) == 0) {
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_WORKING);
      process_tool_command(tui, tools, input + 4);
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_IDLE);
      continue;
    }
    
    if (strncmp(input, "read ", 5) == 0) {
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_WORKING);
      char result[8192] = {0};
      ccode_tool_system_execute_read(tools, input + 5, result, sizeof(result));
      ccode_tui_print_message(tui, "\n--- File Contents ---");
      ccode_tui_print_message(tui, result);
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_IDLE);
      continue;
    }
    
    if (strncmp(input, "list ", 5) == 0) {
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_WORKING);
      char result[4096] = {0};
      ccode_tool_system_execute_glob(tools, input + 5, result, sizeof(result));
      ccode_tui_print_message(tui, "\n--- Files Found ---");
      ccode_tui_print_message(tui, result);
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_IDLE);
      continue;
    }
    
    if (strncmp(input, "grep ", 5) == 0) {
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_WORKING);
      char result[4096] = {0};
      char *pipe = strchr(input + 5, ' ');
      if (pipe != NULL) {
        *pipe = '\0';
        ccode_tool_system_execute_grep(tools, input + 5, pipe + 1, result, sizeof(result));
      } else {
        ccode_tool_system_execute_grep(tools, input + 5, ".", result, sizeof(result));
      }
      ccode_tui_print_message(tui, "\n--- Search Results ---");
      ccode_tui_print_message(tui, result);
      ccode_tui_update_status(tui, CCODE_TUI_STATUS_IDLE);
      continue;
    }

    ccode_tui_update_status(tui, CCODE_TUI_STATUS_THINKING);
    ccode_tui_render(tui);

    // Use LLM to process the input
    process_llm_response(tui, llm, input);

    ccode_tui_update_status(tui, CCODE_TUI_STATUS_IDLE);
    ccode_tui_render(tui);
  }

  ccode_tool_system_destroy(tools);
  ccode_llm_destroy(llm);
  ccode_tui_destroy(tui);
  return 0;
}

void ccode_app_print_usage(const ccode_app_t *app, const char *program_name) {
  const char *name = program_name != NULL ? program_name : "claude-code-c";

  printf("%s %s\n", name, CCODE_VERSION);
  printf("C port of Claude Code (%d mapped source files)\n\n",
         CCODE_PORT_SOURCE_FILE_COUNT);
  printf("Usage:\n");
  printf("  %s help\n", name);
  printf("  %s doctor\n", name);
  printf("  %s context\n", name);
  printf("  %s status\n", name);
  printf("  %s module <key>\n", name);
  printf("  %s commands\n", name);
  printf("  %s tools\n", name);
  printf("  %s sessions\n", name);
  printf("  %s save\n", name);
  printf("  %s resume [session_id]\n", name);
  printf("  %s provider [use <name>]\n", name);
  printf("  %s model <name>\n", name);
  printf("  %s repl\n", name);
  printf("  %s prompt <text>\n", name);
  printf("  %s invoke-tool <name> [payload]\n\n", name);
  printf("Interactive mode:\n");
  printf("  %s              Start REPL\n", name);
  printf("  %s repl          Start REPL\n\n", name);
  printf("Tool commands:\n");
  printf("  run <cmd>       Execute shell command\n");
  printf("  read <file>     Read file\n");
  printf("  list <pattern>  Find files\n");
  printf("  grep <pat> <f>  Search in files\n\n", name);

  if (app != NULL) {
    printf("Currently loaded: %zu commands, %zu tools\n",
           app->command_count,
           app->tool_count);
  }
}

int ccode_app_run(ccode_app_t *app, int argc, char **argv) {
  if (app == NULL) {
    return 1;
  }

  ccode_bootstrap_state_set_interactive(&app->bootstrap, 1);

  if (argc <= 1 || argv == NULL) {
    return ccode_app_run_repl(app);
  }

  return ccode_dispatch_command(app, argc - 1, argv + 1);
}