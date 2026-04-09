#include "useHistorySearch.h"
#include "ccode/utils/stddefs.h"

static HistoryEntry *history_entries = NULL;
static size_t history_count = 0;
static size_t history_capacity = 0;

void history_search_add_entry(const char *display, const char *pasted_contents) {
    if (history_count >= history_capacity) {
        history_capacity = history_capacity == 0 ? 32 : history_capacity * 2;
        HistoryEntry *new_entries = realloc(history_entries, history_capacity * sizeof(HistoryEntry));
        if (!new_entries) return;
        history_entries = new_entries;
    }
    
    history_entries[history_count].display = strdup(display);
    history_entries[history_count].pasted_contents = pasted_contents ? strdup(pasted_contents) : NULL;
    history_count++;
}

UseHistorySearchResult *use_history_search_create(void) {
    UseHistorySearchResult *result = calloc(1, sizeof(UseHistorySearchResult));
    return result;
}

void use_history_search_free(UseHistorySearchResult *result) {
    if (!result) return;
    free(result->history_query);
    if (result->history_match) {
        free(result->history_match->display);
        free(result->history_match->pasted_contents);
        free(result->history_match);
    }
    free(result);
}

void history_search_free_all(void) {
    if (history_entries) {
        for (size_t i = 0; i < history_count; i++) {
            free(history_entries[i].display);
            free(history_entries[i].pasted_contents);
        }
        free(history_entries);
    }
    history_entries = NULL;
    history_count = 0;
    history_capacity = 0;
}
