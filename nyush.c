#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define EXIT_SUCCESS 0
#define EXIT_FAILURE 1
#define PATH_MAX 256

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

int main() {
  char *line = NULL;
  size_t size = 0;

  while (1) {
  
    if (print_prompt() != EXIT_SUCCESS) return EXIT_FAILURE;


    ssize_t nread = getline(&line, &size, stdin);
    
    if (nread == -1) break;
  }

  free(line);
  return EXIT_SUCCESS;
}
