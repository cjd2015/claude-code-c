#ifndef USE_PROMPT_SUGGESTION_H
#define USE_PROMPT_SUGGESTION_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    char *text;
    char *prompt_id;
    int64_t shown_at;
    int64_t accepted_at;
    char *generation_request_id;
} PromptSuggestion;

typedef struct {
    char *suggestion;
    bool (*mark_accepted)(void);
    bool (*mark_shown)(void);
    void (*log_outcome)(const char *final_input, bool skip_reset);
} UsePromptSuggestionResult;

void prompt_suggestion_reset(void);
UsePromptSuggestionResult *use_prompt_suggestion_create(const char *input_value, bool is_assistant_responding);
void use_prompt_suggestion_free(UsePromptSuggestionResult *result);

#endif
