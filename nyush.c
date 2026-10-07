#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

#define PATH_MAX 256

int init_shell() {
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
    return 1;
  }

  return 0;
}

int main() {
  return init_shell();
}
