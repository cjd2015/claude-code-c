#include "ccode/tui.h"
#include "ccode/app.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#else

#endif

#define MAX_MESSAGES 256
#define MAX_TOOL_CALLS 64
#define MAX_HISTORY 100
#define MAX_INPUT 4096

#ifndef CCODE_TUI_STATUS_STREAMING
#define CCODE_TUI_STATUS_STREAMING 4
#endif

#ifndef CCODE_TUI_PERMISSION_ALLOW
#define CCODE_TUI_PERMISSION_ALLOW 0
#define CCODE_TUI_PERMISSION_DENY 1
#define CCODE_TUI_PERMISSION_BAIL 2
#endif

typedef enum {
  PERM_ALLOW = CCODE_TUI_PERMISSION_ALLOW,
  PERM_DENY = CCODE_TUI_PERMISSION_DENY,
  PERM_BAIL = CCODE_TUI_PERMISSION_BAIL
} permission_result_t;

static volatile int g_interrupt_requested = 0;

#ifdef _WIN32
static BOOL WINAPI console_ctrl_handler(DWORD dwCtrlType) {
  if (dwCtrlType == CTRL_C_EVENT) {
    g_interrupt_requested = 1;
    return TRUE;
  }
  return FALSE;
}
#else
static void signal_handler(int signum) {
  (void)signum;
  g_interrupt_requested = 1;
}
#endif

void ccode_tui_setup_interrupt_handler(void) {
#ifdef _WIN32
  SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
#else
  struct sigaction sa;
  memset(&sa, 0, sizeof(sa));
  sa.sa_handler = signal_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = 0;
  sigaction(SIGINT, &sa, NULL);
  sigaction(SIGTERM, &sa, NULL);
#endif
}

int ccode_tui_check_interrupt(void) {
  if (g_interrupt_requested) {
    g_interrupt_requested = 0;
    return 1;
  }
  return 0;
}

void ccode_tui_clear_interrupt(void) {
  g_interrupt_requested = 0;
}

struct ccode_tui {
  ccode_tui_message_t messages[MAX_MESSAGES];
  int message_count;
  
  ccode_tui_tool_call_t tool_calls[MAX_TOOL_CALLS];
  int tool_call_count;
  
  ccode_tui_state_t state;
  char current_prompt[256];
  char input_buffer[MAX_INPUT];
  
  char *history[MAX_HISTORY];
  int history_count;
  int history_index;
  
  char session_id[64];
  char cwd[1024];
  char model[64];
  
  bool use_colors;
  bool supports_unicode;
  bool is_streaming;
};

static const char *COLOR_RESET = "\033[0m";
static const char *COLOR_BOLD = "\033[1m";
static const char *COLOR_DIM = "\033[2m";
static const char *COLOR_ITALIC = "\033[3m";
static const char *COLOR_UNDERLINE = "\033[4m";

static const char *COLOR_BLACK = "\033[30m";
static const char *COLOR_RED = "\033[31m";
static const char *COLOR_GREEN = "\033[32m";
static const char *COLOR_YELLOW = "\033[33m";
static const char *COLOR_BLUE = "\033[34m";
static const char *COLOR_MAGENTA = "\033[35m";
static const char *COLOR_CYAN = "\033[36m";
static const char *COLOR_WHITE = "\033[37m";

static const char *BG_BLACK = "\033[40m";
static const char *BG_BLUE = "\033[44m";
static const char *BG_CYAN = "\033[46m";

ccode_tui_t *ccode_tui_create(void) {
  ccode_tui_t *tui = (ccode_tui_t *)malloc(sizeof(ccode_tui_t));
  if (tui == NULL) return NULL;
  
  memset(tui, 0, sizeof(ccode_tui_t));
  
  tui->state.status = CCODE_TUI_STATUS_IDLE;
  tui->state.prompt_count = 0;
  tui->state.tool_call_count = 0;
  tui->state.session_cost = 0.0;
  
  strncpy(tui->current_prompt, "> ", sizeof(tui->current_prompt) - 1);
  tui->use_colors = true;
  tui->supports_unicode = true;
  
  return tui;
}

void ccode_tui_destroy(ccode_tui_t *tui) {
  if (tui != NULL) {
    free(tui);
  }
}

int ccode_tui_init_colors(ccode_tui_t *tui) {
  if (tui == NULL) return -1;
  
#ifdef _WIN32
  DWORD mode;
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  if (GetConsoleMode(hConsole, &mode)) {
    SetConsoleMode(hConsole, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
    tui->use_colors = true;
  } else {
    tui->use_colors = false;
  }
#else
  const char *term = getenv("TERM");
  if (term != NULL && (strcmp(term, "xterm") == 0 || 
                       strcmp(term, "xterm-256color") == 0 ||
                       strcmp(term, "screen") == 0 ||
                       strcmp(term, "tmux") == 0)) {
    tui->use_colors = true;
  } else {
    tui->use_colors = false;
  }
#endif
  return 0;
}

void ccode_tui_clear_screen(ccode_tui_t *tui) {
  if (tui == NULL) return;
  
  if (tui->use_colors) {
    printf("\033[2J\033[H");
  } else {
    printf("\n");
  }
  fflush(stdout);
}

void ccode_tui_print_welcome(ccode_tui_t *tui) {
  if (tui == NULL) return;
  
  printf("\n");
  
  if (tui->use_colors) {
    printf("%s  _______                  _             _   _                 _  %s\n", COLOR_CYAN, COLOR_RESET);
    printf("%s |__   __|                (_)           | | (_)               | | %s\n", COLOR_CYAN, COLOR_RESET);
    printf("%s    | | ___ _ __ _ __ ___  _ _ __   __ _| |_ _  ___  _ __   __| | %s\n", COLOR_CYAN, COLOR_RESET);
    printf("%s    | |/ _ \\ '__| '_ ` _ \\| | '_ \\ / _` | __| |/ _ \\| '_ \\ / _` | %s\n", COLOR_CYAN, COLOR_RESET);
    printf("%s    | |  __/ |  | | | | | | | | | | (_| | |_| | (_) | | | | (_| | %s\n", COLOR_CYAN, COLOR_RESET);
    printf("%s    |_|\\___|_|  |_| |_| |_|_|_| |_|\\__,_|\\__|_|\\___/|_| |_|\\__,_| %s\n", COLOR_CYAN, COLOR_RESET);
    printf("\n");
    printf("%s%sClaude Code C - Terminal Interface%s\n", COLOR_BOLD, COLOR_GREEN, COLOR_RESET);
    printf("%sVersion: 0.1.0%s\n", COLOR_DIM, COLOR_RESET);
  } else {
    printf("  _______                  _             _   _                 _  \n");
    printf(" |__   __|                (_)           | | (_)               | | \n");
    printf("    | | ___ _ __ _ __ ___  _ _ __   __ _| |_ _  ___  _ __   __| | \n");
    printf("    | |/ _ \\ '__| '_ ` _ \\| | '_ \\ / _` | __| |/ _ \\| '_ \\ / _` | \n");
    printf("    | |  __/ |  | | | | | | | | | | (_| | |_| | (_) | | | | (_| | \n");
    printf("    |_|\\___|_|  |_| |_| |_|_|_| |_|\\__,_|\\__|_|\\___/|_| |_|\\__,_| \n");
    printf("\n");
    printf("Claude Code C - Terminal Interface\n");
    printf("Version: 0.1.0\n");
  }
  
  printf("\n");
  printf("Type '/help' for available commands\n");
  printf("Type '/quit' or Ctrl+C to exit\n");
  printf("\n");
  printf("----------------------------------------\n");
  printf("\n");
  
  fflush(stdout);
}

void ccode_tui_print_help(ccode_tui_t *tui) {
  if (tui == NULL) return;
  
  printf("\n%s=== Available Commands ===%s\n\n", COLOR_BOLD, COLOR_RESET);
  
  printf("%s/help%s      - Show this help message\n", COLOR_CYAN, COLOR_RESET);
  printf("%s/clear%s     - Clear the screen\n", COLOR_CYAN, COLOR_RESET);
  printf("%s/history%s   - Show command history\n", COLOR_CYAN, COLOR_RESET);
  printf("%s/status%s    - Show session status\n", COLOR_CYAN, COLOR_RESET);
  printf("%s/models%s    - List available models\n", COLOR_CYAN, COLOR_RESET);
  printf("%s/tokens%s    - Show token usage\n", COLOR_CYAN, COLOR_RESET);
  printf("%s/cost%s      - Show session cost\n", COLOR_CYAN, COLOR_RESET);
  printf("%s/quit%s      - Exit Claude Code C\n\n", COLOR_CYAN, COLOR_RESET);
  
  printf("%s=== Tips ===%s\n\n", COLOR_BOLD, COLOR_RESET);
  printf("- Press Tab for auto-complete\n");
  printf("- Use Up/Down arrows for history\n");
  printf("- Multi-line input with Shift+Enter\n");
  printf("- Use Ctrl+C to interrupt current operation\n");
  printf("\n");
  
  fflush(stdout);
}

void ccode_tui_print_message(ccode_tui_t *tui, const char *message) {
  if (tui == NULL || message == NULL) return;
  
  printf("%s\n", message);
  fflush(stdout);
}

void ccode_tui_add_message(ccode_tui_t *tui, const ccode_tui_message_t *message) {
  if (tui == NULL || message == NULL) return;
  
  if (tui->message_count >= MAX_MESSAGES) {
    memmove(tui->messages, tui->messages + 1, 
            (MAX_MESSAGES - 1) * sizeof(ccode_tui_message_t));
    tui->message_count = MAX_MESSAGES - 1;
  }
  
  tui->messages[tui->message_count++] = *message;
}

void ccode_tui_add_tool_call(ccode_tui_t *tui, const ccode_tui_tool_call_t *tool_call) {
  if (tui == NULL || tool_call == NULL) return;
  
  if (tui->tool_call_count >= MAX_TOOL_CALLS) {
    memmove(tui->tool_calls, tui->tool_calls + 1,
            (MAX_TOOL_CALLS - 1) * sizeof(ccode_tui_tool_call_t));
    tui->tool_call_count = MAX_TOOL_CALLS - 1;
  }
  
  tui->tool_calls[tui->tool_call_count++] = *tool_call;
  tui->state.tool_call_count++;
}

void ccode_tui_update_tool_status(ccode_tui_t *tui, const char *tool_name, bool complete, bool has_error) {
  if (tui == NULL || tool_name == NULL) return;
  
  for (int i = 0; i < tui->tool_call_count; i++) {
    if (strcmp(tui->tool_calls[i].tool_name, tool_name) == 0) {
      tui->tool_calls[i].is_complete = complete;
      tui->tool_calls[i].has_error = has_error;
      tui->tool_calls[i].is_running = false;
      break;
    }
  }
}

void ccode_tui_update_status(ccode_tui_t *tui, ccode_tui_status_t status) {
  if (tui == NULL) return;
  tui->state.status = status;
}

void ccode_tui_set_prompt(ccode_tui_t *tui, const char *prompt) {
  if (tui == NULL || prompt == NULL) return;
  strncpy(tui->current_prompt, prompt, sizeof(tui->current_prompt) - 1);
  tui->current_prompt[sizeof(tui->current_prompt) - 1] = '\0';
}

char *ccode_tui_read_input(ccode_tui_t *tui) {
  if (tui == NULL) return NULL;
  
  printf("%s", tui->current_prompt);
  fflush(stdout);
  
  if (fgets(tui->input_buffer, sizeof(tui->input_buffer), stdin) != NULL) {
    size_t len = strlen(tui->input_buffer);
    if (len > 0 && tui->input_buffer[len - 1] == '\n') {
      tui->input_buffer[len - 1] = '\0';
    }
    return tui->input_buffer;
  }
  
  return NULL;
}

void ccode_tui_render(ccode_tui_t *tui) {
  if (tui == NULL) return;
  
  const char *status_icon = "*";
  const char *status_text = "Idle";
  const char *status_color = COLOR_WHITE;
  
  switch (tui->state.status) {
    case CCODE_TUI_STATUS_IDLE:
      status_icon = "o";
      status_text = "Ready";
      status_color = COLOR_GREEN;
      break;
    case CCODE_TUI_STATUS_THINKING:
      status_icon = "~";
      status_text = "Thinking";
      status_color = COLOR_YELLOW;
      break;
    case CCODE_TUI_STATUS_WORKING:
      status_icon = "*";
      status_text = "Working";
      status_color = COLOR_CYAN;
      break;
    case CCODE_TUI_STATUS_WAITING:
      status_icon = ".";
      status_text = "Waiting";
      status_color = COLOR_MAGENTA;
      break;
    case CCODE_TUI_STATUS_STREAMING:
      status_icon = ">";
      status_text = "Streaming";
      status_color = COLOR_CYAN;
      break;
  }
  
  printf("\r[%s%s%s] Prompts: %d | Tools: %d | Cost: $%.4f",
         status_color, status_icon, status_text,
         tui->state.prompt_count, tui->state.tool_call_count,
         tui->state.session_cost);
  
  if (tui->state.current_tool[0] != '\0') {
    printf(" | %s%s", COLOR_CYAN, tui->state.current_tool);
  }
  
  printf("%s\n", COLOR_RESET);
  fflush(stdout);
}

void ccode_tui_refresh(ccode_tui_t *tui) {
  if (tui == NULL) return;
  ccode_tui_render(tui);
}

void ccode_tui_get_state(ccode_tui_t *tui, ccode_tui_state_t *state) {
  if (tui == NULL || state == NULL) return;
  *state = tui->state;
}

void ccode_tui_inc_prompt_count(ccode_tui_t *tui) {
  if (tui == NULL) return;
  tui->state.prompt_count++;
}

void ccode_tui_set_streaming(ccode_tui_t *tui, bool streaming) {
  if (tui == NULL) return;
  tui->is_streaming = streaming;
  if (streaming) {
    tui->state.status = CCODE_TUI_STATUS_STREAMING;
  } else {
    tui->state.status = CCODE_TUI_STATUS_IDLE;
  }
}

void ccode_tui_set_model(ccode_tui_t *tui, const char *model) {
  if (tui && model) {
    strncpy(tui->model, model, sizeof(tui->model) - 1);
  }
}

void ccode_tui_set_session_info(ccode_tui_t *tui, const char *session_id, const char *cwd) {
  if (tui) {
    if (session_id) {
      strncpy(tui->session_id, session_id, sizeof(tui->session_id) - 1);
    }
    if (cwd) {
      strncpy(tui->cwd, cwd, sizeof(tui->cwd) - 1);
    }
  }
}

int ccode_tui_add_to_history(ccode_tui_t *tui, const char *command) {
  if (!tui || !command || !*command) return -1;
  
  if (tui->history_count >= MAX_HISTORY) {
    free(tui->history[0]);
    memmove(tui->history, tui->history + 1,
            (MAX_HISTORY - 1) * sizeof(char *));
    tui->history_count--;
  }
  
  tui->history[tui->history_count] = strdup(command);
  if (tui->history[tui->history_count]) {
    tui->history_count++;
    tui->history_index = tui->history_count;
  }
  
  return 0;
}

const char *ccode_tui_get_history(ccode_tui_t *tui, int index) {
  if (!tui || index < 0 || index >= tui->history_count) {
    return NULL;
  }
  return tui->history[tui->history_count - 1 - index];
}

int ccode_tui_history_size(ccode_tui_t *tui) {
  return tui ? tui->history_count : 0;
}

void ccode_tui_print_statusline(ccode_tui_t *tui) {
  if (!tui) return;
  
  const char *status_color = COLOR_WHITE;
  const char *status_text = "idle";
  
  switch (tui->state.status) {
    case CCODE_TUI_STATUS_IDLE:
      status_color = COLOR_GREEN;
      status_text = "idle";
      break;
    case CCODE_TUI_STATUS_THINKING:
      status_color = COLOR_YELLOW;
      status_text = "thinking";
      break;
    case CCODE_TUI_STATUS_WORKING:
      status_color = COLOR_CYAN;
      status_text = "working";
      break;
    case CCODE_TUI_STATUS_WAITING:
      status_color = COLOR_MAGENTA;
      status_text = "waiting";
      break;
    case CCODE_TUI_STATUS_STREAMING:
      status_color = COLOR_CYAN;
      status_text = "streaming";
      break;
  }
  
  printf("\r%s[%s%s]%s %s | prompts: %d | tools: %d",
         COLOR_DIM, status_color, status_text, COLOR_RESET,
         tui->model[0] ? tui->model : "claude-3.5-sonnet",
         tui->state.prompt_count,
         tui->state.tool_call_count);
  
  if (tui->state.session_cost > 0) {
    printf(" | cost: $%.4f", tui->state.session_cost);
  }
  
  printf(" | %s", tui->cwd[0] ? tui->cwd : ".");
  
  printf("%s", COLOR_RESET);
  fflush(stdout);
}

int ccode_tui_prompt_permission(
  ccode_tui_t *tui,
  const char *title,
  const char *message,
  const char *details
) {
  (void)tui;
  
  printf("\n");
  printf("========================================\n");
  if (title) printf("%s%s%s\n", COLOR_BOLD, title, COLOR_RESET);
  if (message) printf("%s\n", message);
  if (details) printf("%s%s%s\n", COLOR_DIM, details, COLOR_RESET);
  printf("========================================\n");
  printf("[a] Allow  [d] Deny  [A] Always Allow: ");
  fflush(stdout);
  
  int ch = getchar();
  printf("\n");
  
  switch (ch) {
    case 'a':
    case 'A':
    case '\n':
    case '\r':
      return CCODE_TUI_PERMISSION_ALLOW;
    case 'd':
    case 'D':
      return CCODE_TUI_PERMISSION_DENY;
    default:
      return CCODE_TUI_PERMISSION_BAIL;
  }
}

int ccode_tui_read_line(ccode_tui_t *tui, char *buffer, size_t size) {
  if (!tui || !buffer || size == 0) return -1;
  
  buffer[0] = '\0';
  size_t pos = 0;
  int history_idx = -1;
  
#ifdef _WIN32
  while (pos < size - 1) {
    if (ccode_tui_check_interrupt()) {
      printf("^C\n");
      return -1;
    }
    
    int ch = _getch();
    
    if (ch == 0 || ch == 224) {
      ch = _getch();
      if (ch == 72 && history_idx < ccode_tui_history_size(tui) - 1) {
        if (history_idx == -1 && pos > 0) {
          history_idx = 0;
        } else {
          history_idx++;
        }
        const char *hist = ccode_tui_get_history(tui, history_idx);
        if (hist) {
          while (pos > 0) {
            printf("\b \b");
            pos--;
          }
          printf("%s", hist);
          strncpy(buffer, hist, size - 1);
          buffer[size - 1] = '\0';
          pos = strlen(hist);
        }
      }
      continue;
    }
    
    if (ch == '\r' || ch == '\n') {
      printf("\n");
      buffer[pos] = '\0';
      return pos > 0 ? 0 : -1;
    }
    
    if (ch == '\b' || ch == 127) {
      if (pos > 0) {
        printf("\b \b");
        pos--;
        buffer[pos] = '\0';
      }
      continue;
    }
    
    if (ch == 3) {
      printf("^C\n");
      return -1;
    }
    
    if (ch >= 32 && ch < 127) {
      buffer[pos++] = (char)ch;
      buffer[pos] = '\0';
      printf("%c", ch);
    }
  }
#else
  struct termios old, new;
  tcgetattr(STDIN_FILENO, &old);
  new = old;
  new.c_lflag &= ~(ICANON | ECHO);
  tcsetattr(STDIN_FILENO, TCSANOW, &new);
  
  while (pos < size - 1) {
    if (ccode_tui_check_interrupt()) {
      printf("^C\n");
      tcsetattr(STDIN_FILENO, TCSANOW, &old);
      return -1;
    }
    
    int ch = getchar();
    
    if (ch == '\033') {
      if (getchar() == '[') {
        char seq = getchar();
        if (seq == 'A' && history_idx < ccode_tui_history_size(tui) - 1) {
          history_idx++;
          const char *hist = ccode_tui_get_history(tui, history_idx);
          if (hist) {
            while (pos > 0) {
              printf("\b \b");
              pos--;
            }
            printf("%s", hist);
            strncpy(buffer, hist, size - 1);
            buffer[size - 1] = '\0';
            pos = strlen(hist);
          }
        }
      }
      continue;
    }
    
    if (ch == '\n' || ch == '\r') {
      printf("\n");
      buffer[pos] = '\0';
      tcsetattr(STDIN_FILENO, TCSANOW, &old);
      return pos > 0 ? 0 : -1;
    }
    
    if (ch == 4) {
      tcsetattr(STDIN_FILENO, TCSANOW, &old);
      return -1;
    }
    
    if (ch == '\b' || ch == 127) {
      if (pos > 0) {
        printf("\b \b");
        pos--;
        buffer[pos] = '\0';
      }
      continue;
    }
    
    if (ch >= 32) {
      buffer[pos++] = (char)ch;
      buffer[pos] = '\0';
      printf("%c", ch);
    }
  }
  
  tcsetattr(STDIN_FILENO, TCSANOW, &old);
#endif
  
  buffer[size - 1] = '\0';
  return 0;
}

int ccode_tui_get_terminal_width(void) {
#ifdef _WIN32
  CONSOLE_SCREEN_BUFFER_INFO csbi;
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  if (GetConsoleScreenBufferInfo(hConsole, &csbi)) {
    return csbi.srWindow.Right - csbi.srWindow.Left + 1;
  }
  return 80;
#else
  struct winsize w;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
    return w.ws_col;
  }
  return 80;
#endif
}

int ccode_tui_get_terminal_height(void) {
#ifdef _WIN32
  CONSOLE_SCREEN_BUFFER_INFO csbi;
  HANDLE hConsole = GetStdHandle(STD_OUTPUT_HANDLE);
  if (GetConsoleScreenBufferInfo(hConsole, &csbi)) {
    return csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
  }
  return 24;
#else
  struct winsize w;
  if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &w) == 0) {
    return w.ws_row;
  }
  return 24;
#endif
}