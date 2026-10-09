#pragma once

#include <stddef.h>

struct args {
  size_t argc;
  char** argv;
};

struct args* parse(const char* line);
void free_args(struct args* args);

