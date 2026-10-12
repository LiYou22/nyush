#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include "config.h"
#include "parser.h"

int print_prompt() {
  char cwd[PATH_MAX];
  
  if (getcwd(cwd, sizeof(cwd)) != NULL) {
    /* Retrieve the basename of current working directory. */
    
    // Find the last occurence of '/'
    char* base = strrchr(cwd, '/');

    // Handle the root directory vs. subdirectories
    if (base != NULL) {
      base = (base[1] != '\0' ? base+1 : base);
    } else {
      base = cwd;
    }

    // Print out the prompt
    printf("[nyush %s]$ ", base);
    fflush(stdout);
  } else {
    fprintf(stderr, "Error: getcwd() error!\n");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

void handle_cd(const struct args* args) {
  if (args->argc != 2) {
    fprintf(stderr, "Error: invalid command\n");
  } else if (chdir(args->argv[1]) == -1) {
    fprintf(stderr, "Error: invalid directory!\n");
  }
}

void handle_in_redir(const char* infile) {
  int infd = open(infile, O_RDONLY);
  if (infd == -1) {
    fprintf(stderr, "Error: invalid file\n");
    exit(EXIT_FAILURE);
  }

  dup2(infd, STDIN_FILENO);
  close(infd);
}

void handle_out_redir(const char* outfile, const bool is_append) {
  int outfd;
  if (is_append) outfd = open(outfile, O_CREAT | O_WRONLY | O_APPEND, 0644);
  else outfd = open(outfile, O_CREAT | O_WRONLY | O_TRUNC, 0644);

  if (outfd == -1) {
    fprintf(stderr, "Error: cannot open file\n");
    exit(EXIT_FAILURE);
  }

  dup2(outfd, STDOUT_FILENO);
  close(outfd);
}

int main() {
  char *line = NULL;
  size_t size = 0;

  while (1) {
    /* Print prompts. */
    if (print_prompt() != EXIT_SUCCESS) return EXIT_FAILURE;

    /* Read user inputs. */
    ssize_t nread = getline(&line, &size, stdin);
    if (nread == -1) break;
    
    // Parse the user commands
    struct args* args = parse(line);
    if (args == NULL) {
      fprintf(stderr, "Error: invalid command\n");
      continue;
    }

    if (args->argc == 0) {
      free_args(args);
      continue;
    }

    /* Check if it's a built-in command. */
    char* cmd = args->argv[0];
    if (strcmp(cmd, "cd") == 0) {
      handle_cd(args);
    } else if (strcmp(cmd, "exit") == 0) {
      if (args->argc != 1) {
        fprintf(stderr, "Error: invalid command\n");
        free_args(args);
        continue;
      } else {
        free_args(args);
        break;
      }
    } else {
      /* Create a child to execute user program. */
      pid_t pid = fork();
      if (pid < 0) {
        fprintf(stderr, "Error: fork() failed!\n");
      } else if (pid == 0) {
        if (args->infile) handle_in_redir(args->infile);
        if (args->outfile) handle_out_redir(args->outfile, args->is_append);

        // Child -> execute the new process
        execvp(args->argv[0], args->argv);
      
        // Only executes when child execv fails
        fprintf(stderr, "Error: execv() failed\n");
        exit(EXIT_FAILURE);
      } else {
        int status;
        if (waitpid(pid, &status, 0) == -1) {
          fprintf(stderr, "Error: waitpid failed!\n");
          exit(EXIT_FAILURE);  
        }
      }
    }

    free_args(args);
  }

  free(line);
  return EXIT_SUCCESS;
}
