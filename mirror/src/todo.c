#include "ccode/todo.h"
#include "ccode/utils/stddefs.h"

#define TODO_FILE ".todo.json"

static int file_exists(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file) {
        fclose(file);
        return 1;
    }
    return 0;
}

static char* read_file(const char *filename) {
    FILE *file = fopen(filename, "r");
    if (!file) return NULL;
    
    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    fseek(file, 0, SEEK_SET);
    
    char *buffer = malloc(length + 1);
    if (!buffer) {
        fclose(file);
        return NULL;
    }
    
    size_t read = fread(buffer, 1, length, file);
    buffer[read] = '\0';
    fclose(file);
    return buffer;
}

static int write_file(const char *filename, const char *content) {
    FILE *file = fopen(filename, "w");
    if (!file) return -1;
    
    fwrite(content, 1, strlen(content), file);
    fclose(file);
    return 0;
}

static void init_todo_file() {
    if (!file_exists(TODO_FILE)) {
        write_file(TODO_FILE, "{\"todos\":[]}");
    }
}

static void append_json_array(char *buffer, size_t size, const char *element) {
    size_t len = strlen(buffer);
    if (len >= 2 && buffer[len-2] == '[' && buffer[len-1] == ']') {
        buffer[len-2] = '\0';
        snprintf(buffer, size, "%s,%s]", buffer, element);
    } else if (len >= 2 && buffer[len-2] == '{' && buffer[len-1] == '}') {
        buffer[len-1] = '\0';
        snprintf(buffer, size, "%s,%s}", buffer, element);
    } else {
        snprintf(buffer, size, "%s,%s", buffer, element);
    }
}

int ccode_todo_init(void) {
    init_todo_file();
    return 0;
}

int ccode_todo_add(const char *content) {
    if (!content) return -1;
    
    char *json_str = read_file(TODO_FILE);
    if (!json_str) return -1;
    
    // Simple implementation - just append to a text file for now
    FILE *file = fopen(TODO_FILE, "a");
    if (!file) {
        free(json_str);
        return -1;
    }
    
    fprintf(file, "- [ ] %s\n", content);
    fclose(file);
    free(json_str);
    return 0;
}

int ccode_todo_list(char *output, size_t output_size) {
    if (!output) return -1;
    
    FILE *file = fopen(TODO_FILE, "r");
    if (!file) {
        snprintf(output, output_size, "No tasks found");
        return 0;
    }
    
    size_t bytes_read = fread(output, 1, output_size - 1, file);
    output[bytes_read] = '\0';
    fclose(file);
    
    if (bytes_read == 0) {
        snprintf(output, output_size, "No tasks found");
    }
    
    return 0;
}

int ccode_todo_complete(int index) {
    // Simple implementation - just mark as done in text file
    char *content = read_file(TODO_FILE);
    if (!content) return -1;
    
    // For now, just append completion notice
    FILE *file = fopen(TODO_FILE, "a");
    if (!file) {
        free(content);
        return -1;
    }
    
    fprintf(file, "[Completed task %d]\n", index);
    fclose(file);
    free(content);
    return 0;
}

int ccode_todo_clear(void) {
    return write_file(TODO_FILE, "");
}