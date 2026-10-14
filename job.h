#pragma once

#include <sys/types.h>
#include <stdbool.h>

struct job {
    pid_t pid;
    size_t idx;
    char* name;
    struct job* prev;
    struct job* next;
};


struct jobs {
    struct job* head;
    struct job* tail;
    size_t count;
};

void add_job(pid_t pid, const char* name);
struct job* delete_job(size_t idx);
void print_jobs();
bool has_jobs();
void free_job(struct job* job);

