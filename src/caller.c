/*
 * caller.c
*/

#include "caller.h"
#include "util.h"
#include <string.h>

static caller_t* head = NULL;

void add_caller(unsigned long long addr, char* label) {
  caller_t* new = Malloc(sizeof(caller_t));
  new->addr = addr;
  new->label = strdup(label);
  new->next = head;
  head = new;
}

void for_each_caller(void (*visit)(caller_t*)) {
  for (caller_t* cur = head; cur; cur = cur->next) {
    visit(cur);
  }
}
