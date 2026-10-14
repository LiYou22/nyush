#pragma once

#include <stddef.h>
#include <stdbool.h>

struct args {
  size_t argc;
  char** argv;
  char* infile;
  char* outfile;
  bool is_append;
  struct args* next;
};

struct args* parse(const char* line);
void free_args(struct args* args);

