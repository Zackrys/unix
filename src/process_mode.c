#define _POSIX_C_SOURCE 200809L
#include "analyzer.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

static int write_all(int fd, const void *data, size_t length)
{
    const unsigned char *p = data;
    while (length > 0) {
        ssize_t n = write(fd, p, length);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        p += n;
        length -= (size_t)n;
    }
    return 0;
}

static int read_all(int fd, void *data, size_t length)
{
    unsigned char *p = data;
    while (length > 0) {
        ssize_t n = read(fd, p, length);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) return -1;
        p += n;
        length -= (size_t)n;
    }
    return 0;
}

int run_processes(char **paths, int count, FileResult *results)
{
    int channels[MAX_FILES][2];
    pid_t children[MAX_FILES];
    int failed = 0;
    /* Prepare one anonymous pipe for each child, before any fork. */
    for (int i = 0; i < count; ++i) {
        if (pipe(channels[i]) < 0) {
            perror("pipe");
            for (int j = 0; j < i; ++j) {
                (void)close(channels[j][0]);
                (void)close(channels[j][1]);
            }
            for (int j = 0; j < count; ++j) results[j].error_code = EIO;
            return 1;
        }
    }
    (void)fflush(NULL);
    /* Launch all children first; waiting inside this loop would serialize it. */
    for (int i = 0; i < count; ++i) {
        children[i] = fork();
        if (children[i] == 0) {
            FileResult local;
            for (int j = 0; j < count; ++j) {
                (void)close(channels[j][0]);
                if (j != i) (void)close(channels[j][1]);
            }
            analyze_file(paths[i], &local);
            int transfer_failed = write_all(channels[i][1], &local, sizeof(local));
            (void)close(channels[i][1]);
            _exit(transfer_failed == 0 ? 0 : 1);
        }
        if (children[i] < 0) {
            results[i].error_code = errno;
            failed = 1;
        }
    }
    for (int i = 0; i < count; ++i) (void)close(channels[i][1]);
    for (int i = 0; i < count; ++i) {
        if (children[i] > 0 && read_all(channels[i][0], &results[i], sizeof(results[i])) < 0) {
            results[i].error_code = EIO;
            failed = 1;
        }
        (void)close(channels[i][0]);
        if (children[i] <= 0) continue;
        int status = 0;
        pid_t got;
        do { got = waitpid(children[i], &status, 0); } while (got < 0 && errno == EINTR);
        if (got < 0 || !WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            results[i].error_code = EIO;
            failed = 1;
        }
    }
    return failed;
}
