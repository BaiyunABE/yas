#ifndef CALLER_H
#define CALLER_H

typedef struct __caller_t {
  unsigned long long addr;
  char* label;
  struct __caller_t* next;
} caller_t;

void add_caller(unsigned long long addr, char* label);

void for_each_caller(void (*visit)(caller_t*));

#endif /* CALLER_H */
