#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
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
    perror("getcwd() error!");
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}

void handle_cd(const struct args* args) {
  if (args->argc != 2) {
    perror("Error: invalid command");
  } else if (chdir(args->argv[1]) == -1) {
    perror("chdir() failed!");
  }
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
      perror("parse() failed!");
    }

    /* Check if it's a built-in command. */
    char* cmd = args->argv[0];
    if (strcmp(cmd, "cd") == 0) {
      handle_cd(args);
    } else if (strcmp(cmd, "exit") == 0) {
      break; 
    } else {
      /* Create a child to execute user program. */
      pid_t pid = fork();
      if (pid < 0) {
        perror("fork() failed!");
      } else if (pid == 0) {
        // Child -> execute the new process
        execvp(args->argv[0], args->argv);
      
        // Only executes when child execv fails
        perror("execv() failed");
        exit(EXIT_FAILURE);
      } else {
        int status;
        if (waitpid(pid, &status, 0) == -1) {
          perror("waitpid failed!");
          exit(EXIT_FAILURE);  
        }
      }
    }

    free_args(args);
  }

  free(line);
  return EXIT_SUCCESS;
}
