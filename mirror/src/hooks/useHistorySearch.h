#ifndef USE_HISTORY_SEARCH_H
#define USE_HISTORY_SEARCH_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    char *display;
    char *pasted_contents;
} HistoryEntry;

typedef struct {
    char *history_query;
    HistoryEntry *history_match;
    bool history_failed_match;
} UseHistorySearchResult;

void use_history_search_free(UseHistorySearchResult *result);

#endif
