#include "useLogMessages.h"
#include "ccode/utils/stddefs.h"

typedef struct {
    char *conversation_id;
    MessageArray *messages;
} ConversationMessages;

static ConversationMessages *conversations = NULL;
static size_t conversation_count = 0;
static size_t conversation_capacity = 0;

static ConversationMessages *find_conversation(const char *conversation_id) {
    for (size_t i = 0; i < conversation_count; i++) {
        if (conversations[i].conversation_id && 
            strcmp(conversations[i].conversation_id, conversation_id) == 0) {
            return &conversations[i];
        }
    }
    return NULL;
}

void log_messages_init(void) {
    conversations = NULL;
    conversation_count = 0;
    conversation_capacity = 0;
}

void log_messages_free(void) {
    if (conversations) {
        for (size_t i = 0; i < conversation_count; i++) {
            free(conversations[i].conversation_id);
            if (conversations[i].messages) {
                for (size_t j = 0; j < conversations[i].messages->count; j++) {
                    free(conversations[i].messages->messages[j].uuid);
                    free(conversations[i].messages->messages[j].content);
                    free(conversations[i].messages->messages[j].sender);
                }
                free(conversations[i].messages->messages);
                free(conversations[i].messages);
            }
        }
        free(conversations);
    }
}

bool log_messages_record(const char *conversation_id, MessageArray *msgs, bool ignore) {
    if (ignore) return true;
    
    ConversationMessages *conv = find_conversation(conversation_id);
    if (!conv) {
        if (conversation_count >= conversation_capacity) {
            conversation_capacity = conversation_capacity == 0 ? 16 : conversation_capacity * 2;
            ConversationMessages *new_convs = realloc(conversations, 
                conversation_capacity * sizeof(ConversationMessages));
            if (!new_convs) return false;
            conversations = new_convs;
        }
        conv = &conversations[conversation_count++];
        conv->conversation_id = strdup(conversation_id);
        conv->messages = NULL;
    }
    
    if (conv->messages) {
        for (size_t i = 0; i < conv->messages->count; i++) {
            free(conv->messages->messages[i].uuid);
            free(conv->messages->messages[i].content);
            free(conv->messages->messages[i].sender);
        }
        free(conv->messages->messages);
        free(conv->messages);
    }
    
    conv->messages = msgs;
    return true;
}

MessageArray *log_messages_get(const char *conversation_id) {
    ConversationMessages *conv = find_conversation(conversation_id);
    return conv ? conv->messages : NULL;
}

void log_messages_clear(const char *conversation_id) {
    ConversationMessages *conv = find_conversation(conversation_id);
    if (conv && conv->messages) {
        for (size_t i = 0; i < conv->messages->count; i++) {
            free(conv->messages->messages[i].uuid);
            free(conv->messages->messages[i].content);
            free(conv->messages->messages[i].sender);
        }
        free(conv->messages->messages);
        free(conv->messages);
        conv->messages = NULL;
    }
}
