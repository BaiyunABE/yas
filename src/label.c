/*
 * label.c
*/
#include "label.h"
#include "util.h"
#include <string.h>

typedef struct __label_t {
	char* name;
	unsigned long long value;
	struct __label_t* next;
} label_t;

#define HASH_TABLE_SIZE_INIT 8
#define HASH_FUNC_BASE_INIT 127 // prime is good

static label_t** heads;
static int n = 0;
static int size = HASH_TABLE_SIZE_INIT;
static int mask = HASH_TABLE_SIZE_INIT - 1;

void create_labels() {
  heads = Malloc(size * sizeof(label_t*));
  for (int i = 0; i < size; i++) {
    heads[i] = NULL;
  }
}

static int hash(char* name) {
  int b = 1;
  int res = 0;
  for (int i = 0; name[i]; i++) {
    res += b * name[i];
    b = (b * HASH_FUNC_BASE_INIT) & mask; // % size
  }
  return res & mask; // % size
}

int insert_label(char* name, unsigned long long value) {
  if (n == size) {
    mask ^= size; // mask += size
    size <<= 1; // size *= 2
    label_t** new_heads = Malloc(size * sizeof(label_t*));
    for (int i = 0; i < n; i++) {
      for (label_t* cur = heads[i]; cur; cur = cur->next) {
        int idx = hash(cur->name);
        cur->next = new_heads[idx];
        new_heads[idx] = cur;
      }
    }
    Free(heads);
    heads = new_heads;
  }

  int idx = hash(name);
  label_t* head = heads[idx];

  for (label_t* cur = head; cur != NULL; cur = cur->next) {
    if (strcmp(name, cur->name) == 0) {
      return -1;
    }
  }
	
	label_t* cur = Malloc(sizeof(label_t));
	cur->name = strdup(name);
	cur->value = value;
	cur->next = head;
	heads[idx] = cur;
  n++;
  return 0;
}

unsigned long long get_addr(char* name) {
	for (label_t* cur = heads[hash(name)]; cur; cur = cur->next) {
		if (strcmp(name, cur->name) == 0) {
			return cur->value; 
		}
	}
  return (unsigned long long)-1;
}
