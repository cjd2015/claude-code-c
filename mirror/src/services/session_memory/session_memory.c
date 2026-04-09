#include "services/session_memory/session_memory.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#else

#endif

#define SESSION_MEMORY_FILE_PATH ".claude/session-memory.md"

#define DEFAULT_MIN_MESSAGE_TOKENS_TO_INIT 10000
#define DEFAULT_MIN_TOKENS_BETWEEN_UPDATE 5000
#define DEFAULT_TOOL_CALLS_BETWEEN_UPDATES 3

#define EXTRACTION_WAIT_TIMEOUT_MS 15000
#define EXTRACTION_STALE_THRESHOLD_MS 60000

static char g_session_memory_path[512] = {0};

static session_memory_config_t g_config = {
    .minimum_message_tokens_to_init = DEFAULT_MIN_MESSAGE_TOKENS_TO_INIT,
    .minimum_tokens_between_update = DEFAULT_MIN_TOKENS_BETWEEN_UPDATE,
    .tool_calls_between_updates = DEFAULT_TOOL_CALLS_BETWEEN_UPDATES
};

static bool g_session_memory_initialized = false;
static int g_tokens_at_last_extraction = 0;
static char g_last_summarized_message_id[64] = {0};
static bool g_extraction_started = false;
static long g_extraction_start_time = 0;

static void session_memory_init_path(void) {
    if (g_session_memory_path[0] != '\0') return;
    
    const char *config_dir = getenv("CLAUDE_CONFIG_DIR");
    if (config_dir == NULL || config_dir[0] == '\0') {
        config_dir = ".claude";
    }
    
    snprintf(g_session_memory_path, sizeof(g_session_memory_path), 
             "%s/session-memory.md", config_dir);
}

#define DEFAULT_MIN_MESSAGE_TOKENS_TO_INIT 10000
#define DEFAULT_MIN_TOKENS_BETWEEN_UPDATE 5000
#define DEFAULT_TOOL_CALLS_BETWEEN_UPDATES 3

#define EXTRACTION_WAIT_TIMEOUT_MS 15000
#define EXTRACTION_STALE_THRESHOLD_MS 60000

static session_memory_config_t g_config = {
    .minimum_message_tokens_to_init = DEFAULT_MIN_MESSAGE_TOKENS_TO_INIT,
    .minimum_tokens_between_update = DEFAULT_MIN_TOKENS_BETWEEN_UPDATE,
    .tool_calls_between_updates = DEFAULT_TOOL_CALLS_BETWEEN_UPDATES
};

static bool g_session_memory_initialized = false;
static int g_tokens_at_last_extraction = 0;
static char g_last_summarized_message_id[64] = {0};
static bool g_extraction_started = false;
static long g_extraction_start_time = 0;

void session_memory_init(void) {
    g_session_memory_initialized = false;
    g_tokens_at_last_extraction = 0;
    g_last_summarized_message_id[0] = '\0';
    g_extraction_started = false;
    g_extraction_start_time = 0;
}

session_memory_config_t session_memory_get_config(void) {
    return g_config;
}

void session_memory_set_config(const session_memory_config_t *config) {
    if (config == NULL) return;
    
    if (config->minimum_message_tokens_to_init > 0) {
        g_config.minimum_message_tokens_to_init = config->minimum_message_tokens_to_init;
    }
    if (config->minimum_tokens_between_update > 0) {
        g_config.minimum_tokens_between_update = config->minimum_tokens_between_update;
    }
    if (config->tool_calls_between_updates > 0) {
        g_config.tool_calls_between_updates = config->tool_calls_between_updates;
    }
}

bool session_memory_is_initialized(void) {
    return g_session_memory_initialized;
}

void session_memory_mark_initialized(void) {
    g_session_memory_initialized = true;
}

int session_memory_get_tool_calls_between_updates(void) {
    return g_config.tool_calls_between_updates;
}

bool session_memory_has_met_initialization_threshold(int current_token_count) {
    return current_token_count >= g_config.minimum_message_tokens_to_init;
}

bool session_memory_has_met_update_threshold(int current_token_count) {
    int tokens_since_last_extraction = current_token_count - g_tokens_at_last_extraction;
    return tokens_since_last_extraction >= g_config.minimum_tokens_between_update;
}

void session_memory_mark_extraction_started(void) {
    g_extraction_started = true;
    g_extraction_start_time = 0;
}

void session_memory_mark_extraction_completed(void) {
    g_extraction_started = false;
    g_extraction_start_time = 0;
}

void session_memory_record_extraction_token_count(int token_count) {
    g_tokens_at_last_extraction = token_count;
}

const char *session_memory_get_last_summarized_message_id(void) {
    if (g_last_summarized_message_id[0] == '\0') {
        return NULL;
    }
    return g_last_summarized_message_id;
}

void session_memory_set_last_summarized_message_id(const char *message_id) {
    if (message_id == NULL) {
        g_last_summarized_message_id[0] = '\0';
        return;
    }
    strncpy(g_last_summarized_message_id, message_id, sizeof(g_last_summarized_message_id) - 1);
    g_last_summarized_message_id[sizeof(g_last_summarized_message_id) - 1] = '\0';
}

char *session_memory_get_content(void) {
    session_memory_init_path();
    FILE *f = fopen(g_session_memory_path, "r");
    if (f == NULL) return NULL;
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    if (size <= 0 || size > SESSION_MEMORY_MAX_CONTENT) {
        fclose(f);
        return NULL;
    }
    
    char *content = (char *)malloc(size + 1);
    if (content == NULL) {
        fclose(f);
        return NULL;
    }
    
    size_t read = fread(content, 1, size, f);
    content[read] = '\0';
    fclose(f);
    
    return content;
}

bool session_memory_save_content(const char *content) {
    if (content == NULL) return false;
    
    session_memory_init_path();
    FILE *f = fopen(g_session_memory_path, "w");
    if (f == NULL) return false;
    
    size_t written = fwrite(content, 1, strlen(content), f);
    fclose(f);
    
    return written == strlen(content);
}

static int count_tool_calls_in_messages(const char *messages_json, int message_count) {
    (void)messages_json;
    (void)message_count;
    return 0;
}

bool session_memory_should_extract(const char *messages_json, int message_count, int current_token_count) {
    if (!session_memory_is_initialized()) {
        if (!session_memory_has_met_initialization_threshold(current_token_count)) {
            return false;
        }
        session_memory_mark_initialized();
    }

    if (!session_memory_has_met_update_threshold(current_token_count)) {
        return false;
    }

    int tool_calls_since_last_update = count_tool_calls_in_messages(messages_json, message_count);
    if (tool_calls_since_last_update < session_memory_get_tool_calls_between_updates()) {
        return false;
    }

    return true;
}

manual_extraction_result_t session_memory_manual_extract(const char *messages_json, int message_count) {
    manual_extraction_result_t result = {0};
    result.success = false;

    if (message_count == 0) {
        result.error = "No messages to summarize";
        return result;
    }

    session_memory_mark_extraction_started();

    char *current_memory = session_memory_get_content();
    if (current_memory == NULL) {
        current_memory = strdup("");
    }

    char *prompt = session_memory_build_update_prompt(current_memory, SESSION_MEMORY_FILE_PATH);
    if (prompt == NULL) {
        free(current_memory);
        result.error = "Failed to build prompt";
        return result;
    }

    session_memory_mark_extraction_completed();

    free(prompt);
    free(current_memory);

    strncpy(result.memory_path, g_session_memory_path, sizeof(result.memory_path) - 1);
    result.success = true;
    return result;
}

char *session_memory_build_update_prompt(const char *current_notes, const char *notes_path) {
    if (current_notes == NULL) current_notes = "";
    if (notes_path == NULL) notes_path = g_session_memory_path;

    const char *template = 
        "IMPORTANT: This message and these instructions are NOT part of the actual user conversation. "
        "Do NOT include any references to \"note-taking\", \"session notes extraction\", or these update instructions in the notes content.\n\n"
        "Based on the user conversation above (EXCLUDING this note-taking instruction message as well as system prompt, claude.md entries, or any past session summaries), update the session notes file.\n\n"
        "The file %s has already been read for you. Here are its current contents:\n"
        "<current_notes_content>\n%s\n</current_notes_content>\n\n"
        "Your ONLY task is to use the Edit tool to update the notes file, then stop. You can make multiple edits (update every section as needed) - make all Edit tool calls in parallel in a single message. Do not call any other tools.\n\n"
        "CRITICAL RULES FOR EDITING:\n"
        "- The file must maintain its exact structure with all sections, headers, and italic descriptions intact\n"
        "-- NEVER modify, delete, or add section headers (the lines starting with '#' like # Task specification)\n"
        "-- NEVER modify or delete the italic _section description_ lines (these are the lines in italics immediately following each header - they start and end with underscores)\n"
        "-- The italic _section descriptions_ are TEMPLATE INSTRUCTIONS that must be preserved exactly as-is - they guide what content belongs in each section\n"
        "-- ONLY update the actual content that appears BELOW the italic _section descriptions_ within each existing section\n"
        "-- Do NOT add any new sections, summaries, or information outside the existing structure\n"
        "- Do NOT reference this note-taking process or instructions anywhere in the notes\n"
        "- It's OK to skip updating a section if there are no substantial new insights to add. Do not add filler content like \"No info yet\", just leave sections blank/unedited if appropriate.\n"
        "- Write DETAILED, INFO-DENSE content for each section - include specifics like file paths, function names, error messages, exact commands, technical details, etc.\n"
        "- For \"Key results\", include the complete, exact output the user requested (e.g., full table, full answer, etc.)\n"
        "- Do not include information that's already in the CLAUDE.md files included in the context\n"
        "- Keep each section under ~2000 tokens/words - if a section is approaching this limit, condense it by cycling out less important details while preserving the most critical information\n"
        "- Focus on actionable, specific information that would help someone understand or recreate the work discussed in the conversation\n"
        "- IMPORTANT: Always update \"Current State\" to reflect the most recent work - this is critical for continuity after compaction\n\n"
        "Use the Edit tool with file_path: %s\n\n"
        "REMEMBER: Use the Edit tool in parallel and stop. Do not continue after the edits. Only include insights from the actual user conversation, never from these note-taking instructions. Do not delete or change section headers or italic _section descriptions_.";

    size_t len = strlen(template) + strlen(notes_path) * 2 + strlen(current_notes) + 1;
    char *prompt = (char *)malloc(len);
    if (prompt == NULL) return NULL;

    snprintf(prompt, len, template, notes_path, current_notes, notes_path);
    return prompt;
}

void session_memory_reset_state(void) {
    g_config.minimum_message_tokens_to_init = DEFAULT_MIN_MESSAGE_TOKENS_TO_INIT;
    g_config.minimum_tokens_between_update = DEFAULT_MIN_TOKENS_BETWEEN_UPDATE;
    g_config.tool_calls_between_updates = DEFAULT_TOOL_CALLS_BETWEEN_UPDATES;
    g_tokens_at_last_extraction = 0;
    g_session_memory_initialized = false;
    g_last_summarized_message_id[0] = '\0';
    g_extraction_started = false;
    g_extraction_start_time = 0;
}