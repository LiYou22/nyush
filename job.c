#include "job.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static struct jobs jobs;

void add_job(pid_t pid, const char *name) {
  struct job *job = (struct job *)malloc(sizeof(struct job));
  if (job == NULL) {
    fprintf(stderr, "Error: malloc() failed!\n");
    exit(EXIT_FAILURE);
  }
  job->pid = pid;
  job->name = strdup(name);
  if (job->name == NULL) {
    fprintf(stderr, "Error: strdup() failed!\n");
    exit(EXIT_FAILURE);
  }
  job->prev = NULL;
  job->next = NULL;
  if (jobs.count == 0) {
    jobs.head = job;
    jobs.tail = job;
  } else {
    job->prev = jobs.tail;
    jobs.tail->next = job;
    jobs.tail = job;
  }

  ++jobs.count;
  job->idx = jobs.count;
}

struct job *delete_job(size_t idx) {
  if (idx == 0 || idx > jobs.count)
    return NULL;

  // Iterate through the linked-list to find the job
  struct job *ptr = jobs.head;
  size_t cnt = 1;
  while (cnt != idx) {
    ptr = ptr->next;
    ++cnt;
  }

  // Delete the job
  // If it is the head, ...
  if (ptr->prev == NULL) {
    jobs.head = ptr->next;
  } else {
    ptr->prev->next = ptr->next;
  }

  // If it is the tail, ...
  if (ptr->next == NULL) {
    jobs.tail = ptr->prev;
  } else {
    ptr->next->prev = ptr->prev;
  }
  --jobs.count;

  // Update the indices of the rest jobs
  struct job *ptr2 = ptr->next;
  while (ptr2 != NULL) {
    --ptr2->idx;
    ptr2 = ptr2->next;
  }

  ptr->prev = NULL;
  ptr->next = NULL;
  return ptr;
}

void print_jobs() {
  struct job *ptr = jobs.head;
  while (ptr != NULL) {
    printf("[%zu] %s\n", ptr->idx, ptr->name);
    ptr = ptr->next;
  }
}

bool has_jobs() { return jobs.count != 0; }

void free_job(struct job *job) {
  free(job->name);
  free(job);
}