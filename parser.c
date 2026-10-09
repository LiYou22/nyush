#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "parser.h"

struct args* parse(const char* line) {
  if (line == NULL) return NULL;

  /* Intialize an empty args struct. */
  struct args* args = (struct args*) malloc(sizeof(struct args));
  if (args == NULL) {
    perror("malloc() failed!");
    exit(EXIT_FAILURE);
  }

  args->argc = 0;
  size_t capacity = DEF_ARGV_LEN;
  args->argv = (char**) malloc(capacity * sizeof(char*));
  if (args->argv == NULL) {
    free(args);
    perror("malloc() failed!");
    exit(EXIT_FAILURE);
  }

  /* Iterate over the line to construct the args. */
  size_t start = 0;
  size_t end = 0;
  size_t line_len = strlen(line);
  for (size_t i = 0; i <= line_len; i++) {
    char c = line[i]; 

    // Construct a new arg whenever encountering space, '\n', or reaching the end of the line
    if (c == ' ' || c == '\n' || c == '\0') {
      // To avoid empty args
      if (end == start) {
        start = i + 1;
        end = start;
        continue;
      }

      // In case no enough space in argc, realloc!
      if (args->argc + 1 >= capacity) {
        capacity *= 2;
        char** new_argv = realloc(args->argv, capacity * sizeof(char*));
        if (new_argv == NULL) {
          perror("realloc failed!");
          exit(EXIT_FAILURE);
        }
        args->argv = new_argv;
      }
        
      // Allocate space on heap for new arg and copy over the string
      size_t len = end - start;
      char* arg = (char*) malloc((len+1) * sizeof(char));
      memcpy(arg, line + start, len);
      arg[len] = '\0';

      // Update
      args->argv[args->argc] = arg;
      ++args->argc;
      start = i + 1;
      end = start;
    } else {
      ++end;
    }
  }
  
  /* Ends the argv with NULL terminator. */
  args->argv[args->argc] = NULL;

  return args;
}

void free_args(struct args* args) {
  /* Free each arg. */
  for (size_t i = 0; i < args->argc; i++) {
    free(args->argv[i]);
  }

  /* Free argv. */
  free(args->argv);

  /* Free the args struct */
  free(args);
}
