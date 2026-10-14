#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "parser.h"

enum NextTokenType {
  ARG,
  INFILE,
  OUTFILE
};

static bool is_operator(const char* token) {
  return strcmp(token, "<") == 0 || strcmp(token, ">") == 0 || strcmp(token, ">>") == 0;
}

struct args* parse(const char* line) {
  if (line == NULL) return NULL;

  /* Intialize an empty args struct. */
  struct args* args = (struct args*) malloc(sizeof(struct args));
  if (args == NULL) {
    fprintf(stderr, "Error: malloc() failed!\n");
    exit(EXIT_FAILURE);
  }

  args->argc = 0;
  size_t capacity = DEF_ARGV_LEN;
  args->argv = (char**) malloc(capacity * sizeof(char*));
  if (args->argv == NULL) {
    free(args);
    fprintf(stderr, "Error: malloc() failed!\n");
    exit(EXIT_FAILURE);
  }
  args->infile = NULL;
  args->outfile = NULL;
  args->is_append = false;
  args->next = NULL;

  /* Iterate over the line to construct the args. */
  size_t start = 0;
  size_t end = 0;
  size_t line_len = strlen(line);
  enum NextTokenType state = ARG;
  for (size_t i = 0; i <= line_len; i++) {
    char c = line[i]; 

    // Handling pipes
    if (c == '|') {
      if (args->argc == 0 || args->outfile != NULL) {
        free_args(args);
        return NULL;
      }

      args->next = parse(line + i + 1);
      if (args->next == NULL || args->next->argc == 0 || args->next->infile != NULL) {
        free_args(args);
        return NULL;
      }
      break;
    }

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
          fprintf(stderr, "Error: realloc failed!\n");
          exit(EXIT_FAILURE);
        }
        args->argv = new_argv;
      }
        
      // Allocate space on heap for new arg and copy over the string
      size_t len = end - start;
      char* arg = (char*) malloc((len+1) * sizeof(char));
      if (arg == NULL) {
        fprintf(stderr, "Error: malloc failed!\n");
        exit(EXIT_FAILURE);
      }
      memcpy(arg, line + start, len);
      arg[len] = '\0';

      // Update
      switch (state) {
        case ARG:
          if (strcmp(arg, "<") == 0) {
            if (args->infile) {
              free(arg);
              free_args(args);
              return NULL;
            }
            state = INFILE;
            free(arg);
            break;
          } else if (strcmp(arg, ">") == 0 || strcmp(arg, ">>") == 0) {
            if (args->outfile) {
              free(arg);
              free_args(args);
              return NULL;
            }
            state = OUTFILE;
            if (strcmp(arg, ">>") == 0) args->is_append = true;
            free(arg);
            break;
          }
          args->argv[args->argc] = arg;
          ++args->argc;
          break;
        case INFILE:
          if (is_operator(arg)) {
            free(arg);
            free_args(args);
            return NULL;
          }
          args->infile = arg;
          state = ARG;
          break;
        case OUTFILE:
          if (is_operator(arg)) {
            free(arg);
            free_args(args);
            return NULL;
          }
          args->outfile = arg;
          state = ARG;
          break;
      }
      start = i + 1;
      end = start;
    } else {
      ++end;
    }
  }

  // Error handling
  if (state != ARG || (args->argc == 0 && (args->infile != NULL || args->outfile != NULL))) {
    free_args(args);
    return NULL;
  }
  
  /* Ends the argv with NULL terminator. */
  args->argv[args->argc] = NULL;

  return args;
}

void free_args(struct args* args) {
  /* Free next args. */
  if (args->next != NULL) {
    free_args(args->next);
  }

  /* Free each arg. */
  for (size_t i = 0; i < args->argc; i++) {
    free(args->argv[i]);
  }

  /* Free argv. */
  free(args->argv);

  /* Free infile. */
  free(args->infile);

  /* Free outfile. */
  free(args->outfile);

  /* Free the args struct */
  free(args);
}
