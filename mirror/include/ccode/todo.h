#ifndef CCODE_TODO_H
#define CCODE_TODO_H

#ifdef __cplusplus
extern "C" {
#endif

int ccode_todo_init(void);
int ccode_todo_add(const char *content);
int ccode_todo_list(char *output, size_t output_size);
int ccode_todo_complete(int index);
int ccode_todo_clear(void);

#ifdef __cplusplus
}
#endif

#endif /* CCODE_TODO_H */