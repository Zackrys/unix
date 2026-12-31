#ifndef ANALYZER_H
#define ANALYZER_H
#include <stdint.h>
#include <sys/types.h>
#define MAX_FILES 32
/* Only plain data crosses the pipe. Each thread owns one result slot. */
typedef struct {
    uint64_t lines;
    uint64_t words;
    uint64_t bytes;
    pid_t pid;
    int error_code;
} FileResult;
void analyze_file(const char *path, FileResult *out);
int run_serial(char **paths, int count, FileResult *results);
int run_threads(char **paths, int count, FileResult *results);
int run_processes(char **paths, int count, FileResult *results);
#endif
