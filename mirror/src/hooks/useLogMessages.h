#ifndef USE_LOG_MESSAGES_H
#define USE_LOG_MESSAGES_H

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    char *uuid;
    char *content;
    char *sender;
    int64_t timestamp;
} LogMessage;

typedef struct {
    LogMessage *messages;
    size_t count;
    size_t capacity;
} MessageArray;

void log_messages_init(void);
void log_messages_free(void);
bool log_messages_record(const char *conversation_id, MessageArray *msgs, bool ignore);
MessageArray *log_messages_get(const char *conversation_id);
void log_messages_clear(const char *conversation_id);

#endif
