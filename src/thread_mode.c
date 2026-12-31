#define _POSIX_C_SOURCE 200809L
#include "analyzer.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *path;
    FileResult *result;
} ThreadTask;

static void *thread_worker(void *arg)
{
    ThreadTask *task = arg;
    analyze_file(task->path, task->result);
    return NULL;
}

int run_threads(char **paths, int count, FileResult *results)
{
    pthread_t threads[MAX_FILES];
    ThreadTask tasks[MAX_FILES];
    int started[MAX_FILES] = {0};
    int launch_failed = 0;
    /* All workers are launched before the main thread joins them. Each writes
     * only to its own result, so no shared counter or mutex is needed. */
    for (int i = 0; i < count; ++i) {
        tasks[i].path = paths[i];
        tasks[i].result = &results[i];
        int rc = pthread_create(&threads[i], NULL, thread_worker, &tasks[i]);
        if (rc != 0) {
            results[i].error_code = rc;
            launch_failed = 1;
            fprintf(stderr, "pthread_create(file %d): %s\n", i + 1, strerror(rc));
        } else started[i] = 1;
    }
    for (int i = 0; i < count; ++i) {
        if (!started[i]) continue;
        int rc = pthread_join(threads[i], NULL);
        /* An unjoined worker could still own a stack argument. Do not return
         * from this scope on this exceptional API failure. */
        if (rc != 0) {
            fprintf(stderr, "pthread_join: %s\n", strerror(rc));
            exit(2);
        }
    }
    return launch_failed;
}
