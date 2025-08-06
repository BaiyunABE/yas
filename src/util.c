#include "util.h"
#include <stdio.h>
#include <stdlib.h>

static void unix_error(const char* msg) {
  perror(msg);
  exit(EXIT_FAILURE);
}

static void app_error(const char* msg) {
  fprintf(stderr, "Error: %s\n", msg);
  exit(EXIT_FAILURE);
}

void* Malloc(size_t size) {
  void* rp = malloc(size);
  if (rp == NULL) {
    unix_error("Malloc failed");
  }
  return rp;
}

void Free(void* ptr) {
  free(ptr);
}

void Abort(const char* msg) {
  app_error(msg);
}

void Exit() {
  exit(EXIT_FAILURE);
}

unsigned long long Strtoull(const char* str, int base) {
  return strtoull(str, NULL, base);
}

long long Atoll(const char* str) {
  return atoll(str);
}
