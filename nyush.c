#include "config.h"
#include "job.h"
#include "parser.h"
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* Prompting */
int print_prompt() {
  char cwd[PATH_MAX];

  if (getcwd(cwd, sizeof(cwd)) != NULL) {
    /* Retrieve the basename of current working directory. */

    // Find the last occurence of '/'
    char *base = strrchr(cwd, '/');

    // Handle the root directory vs. subdirectories
    if (base != NULL) {
      base = (base[1] != '\0' ? base + 1 : base);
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

/* Built-in Commands */
bool is_builtin(const char *cmd) {
  return strcmp(cmd, "cd") == 0 || strcmp(cmd, "exit") == 0 ||
         strcmp(cmd, "jobs") == 0 || strcmp(cmd, "fg") == 0;
}

void handle_cd(const struct args *args) {
  if (args->argc != 2) {
    fprintf(stderr, "Error: invalid command\n");
  } else if (chdir(args->argv[1]) == -1) {
    fprintf(stderr, "Error: invalid directory\n");
  }
}

bool handle_exit(size_t argc) {
  if (argc != 1) {
    fprintf(stderr, "Error: invalid command\n");
    return false;
  }

  if (has_jobs()) {
    fprintf(stderr, "Error: there are suspended jobs\n");
    return false;
  }

  return true;
}

void handle_jobs(size_t argc) {
  if (argc != 1) {
    fprintf(stderr, "Error: invalid command\n");
    return;
  }

  print_jobs();
}

void wait_fg(pid_t pid, const char *name) {
  int status;
  if (waitpid(pid, &status, WUNTRACED) == -1) {
    fprintf(stderr, "Error: waitpid failed!\n");
    exit(EXIT_FAILURE);
  }

  if (WIFSTOPPED(status))
    add_job(pid, name);
}

void handle_fg(const struct args *args) {
  if (args->argc != 2) {
    fprintf(stderr, "Error: invalid command\n");
    return;
  }

  // Convert argv[1] to index
  char *endptr;
  errno = 0;
  size_t idx = (size_t)strtoul(args->argv[1], &endptr, 10);
  if (errno == ERANGE || endptr == args->argv[1] || *endptr != '\0') {
    fprintf(stderr, "Error: invalid job\n");
    return;
  }

  struct job *job = delete_job(idx);
  if (job == NULL) {
    fprintf(stderr, "Error: invalid job\n");
    return;
  }

  // Resume job
  kill(job->pid, SIGCONT);
  wait_fg(job->pid, job->name);
  free_job(job);
}

bool handle_builtin(const struct args *args) {
  char *cmd = args->argv[0];
  if (strcmp(cmd, "cd") == 0) {
    handle_cd(args);
  } else if (strcmp(cmd, "exit") == 0) {
    return handle_exit(args->argc);
  } else if (strcmp(cmd, "jobs") == 0) {
    handle_jobs(args->argc);
  } else if (strcmp(cmd, "fg") == 0) {
    handle_fg(args);
  }

  return false;
}

/* I/O Redirection. */
void handle_in_redir(const char *infile) {
  int infd = open(infile, O_RDONLY);
  if (infd == -1) {
    fprintf(stderr, "Error: invalid file\n");
    exit(EXIT_FAILURE);
  }

  dup2(infd, STDIN_FILENO);
  close(infd);
}

void handle_out_redir(const char *outfile, const bool is_append) {
  int outfd;
  if (is_append)
    outfd = open(outfile, O_CREAT | O_WRONLY | O_APPEND, 0644);
  else
    outfd = open(outfile, O_CREAT | O_WRONLY | O_TRUNC, 0644);

  if (outfd == -1) {
    fprintf(stderr, "Error: cannot open file\n");
    exit(EXIT_FAILURE);
  }

  dup2(outfd, STDOUT_FILENO);
  close(outfd);
}

bool locate_program(const char *cmd, char *buf, size_t size) {
  size_t cmd_len = strlen(cmd);
  char *backslash = strchr(cmd, '/');
  if (backslash != NULL) {
    // Absolute path & relative path
    if (cmd_len + 1 >= size) {
      return false;
    }
    memcpy(buf, cmd, cmd_len + 1);
    buf[strlen(cmd)] = '\0';
  } else {
    // Only base name -> search under /user/bin/
    char *prefix = "/usr/bin/";
    size_t prefix_len = strlen(prefix);
    if (prefix_len + cmd_len + 1 >= size) {
      return false;
    }
    memcpy(buf, prefix, prefix_len);
    memcpy(buf + prefix_len, cmd, cmd_len + 1);
    buf[prefix_len + cmd_len] = '\0';
  }

  return true;
}

void exec_command(const struct args *args) {
  // Before executing the program, convert the signals back
  signal(SIGINT, SIG_DFL);
  signal(SIGQUIT, SIG_DFL);
  signal(SIGTSTP, SIG_DFL);

  if (args->infile)
    handle_in_redir(args->infile);
  if (args->outfile)
    handle_out_redir(args->outfile, args->is_append);

  // Child -> execute the new process
  char path[PATH_MAX];
  bool find_program = locate_program(args->argv[0], path, sizeof(path));
  if (!find_program) {
    fprintf(stderr, "Error: invalid program\n");
  }
  execv(path, args->argv);

  // Only executes when child execv fails
  fprintf(stderr, "Error: invalid program\n");
  exit(EXIT_FAILURE);
}

void handle_pipe(const struct args *args) {
  size_t n_prog = 0;
  const struct args *ptr = args;
  while (ptr != NULL) {
    if (is_builtin(ptr->argv[0])) {
      fprintf(stderr, "Error: invalid command\n");
      return;
    }

    ++n_prog;
    ptr = ptr->next;
  }

  int pipefds[n_prog - 1][2];
  for (size_t i = 0; i < n_prog - 1; ++i) {
    if (pipe(pipefds[i]) == -1) {
      fprintf(stderr, "Error: pipe failed\n");
      return;
    }
  }

  pid_t childs[n_prog];
  const struct args *cur = args;
  for (size_t i = 0; i < n_prog; ++i) {
    pid_t pid = fork();
    if (pid == 0) {
      // For child, do the following

      // 1. Connects pipes
      if (i == 0) {
        dup2(pipefds[i][1], STDOUT_FILENO);
      } else if (i == n_prog - 1) {
        dup2(pipefds[i - 1][0], STDIN_FILENO);
      } else {
        dup2(pipefds[i][1], STDOUT_FILENO);
        dup2(pipefds[i - 1][0], STDIN_FILENO);
      }

      // 2. Close old file descriptors
      for (size_t j = 0; j < n_prog - 1; ++j) {
        close(pipefds[j][0]);
        close(pipefds[j][1]);
      }

      // 3. Execute the command -> never returns
      exec_command(cur);
    } else {
      // Parent -> record child pid
      childs[i] = pid;
    }
    // Update the command currently handled
    cur = cur->next;
  }

  // Parent also has to close file descriptors
  for (size_t i = 0; i < n_prog - 1; ++i) {
    close(pipefds[i][0]);
    close(pipefds[i][1]);
  }

  // Parent wait for its childrens
  for (size_t i = 0; i < n_prog; ++i) {
    int status;
    if (waitpid(childs[i], &status, 0) == -1) {
      fprintf(stderr, "Error: waitpid failed!\n");
      exit(EXIT_FAILURE);
    }
  }
}

/* Spawn a child process to run a new program. */

void spawn_child(const struct args *args, char *line) {
  /* Create a child to execute user program. */
  pid_t pid = fork();
  if (pid < 0) {
    fprintf(stderr, "Error: fork() failed!\n");
  } else if (pid == 0) {
    exec_command(args);
  } else {
    char *newline = strchr(line, '\n');
    if (newline) {
      *newline = '\0';
    }
    wait_fg(pid, line);
  }
}

int main() {
  char *line = NULL;
  size_t size = 0;

  // Shell process should ignore SIGINT, SIGQUIT, and SIGTSTP
  if (signal(SIGINT, SIG_IGN) == SIG_ERR ||
      signal(SIGQUIT, SIG_IGN) == SIG_ERR ||
      signal(SIGTSTP, SIG_IGN) == SIG_ERR) {
    fprintf(stderr, "Error: signal syscall failed\n");
  }

  while (1) {
    /* Print prompts. */
    if (print_prompt() != EXIT_SUCCESS)
      return EXIT_FAILURE;

    /* Read user inputs. */
    ssize_t nread = getline(&line, &size, stdin);
    if (nread == -1)
      break;

    // Parse the user commands
    struct args *args = parse(line);
    if (args == NULL) {
      fprintf(stderr, "Error: invalid command\n");
      continue;
    }

    if (args->argc == 0) {
      free_args(args);
      continue;
    }

    /* Check if it's a built-in command. */
    bool is_exit = false;
    if (args->next != NULL) {
      handle_pipe(args);
    } else if (is_builtin(args->argv[0])) {
      is_exit = handle_builtin(args);
    } else {
      /* Create a child to execute user program. */
      spawn_child(args, line);
    }

    free_args(args);
    if (is_exit)
      break;
  }

  free(line);
  return EXIT_SUCCESS;
}
