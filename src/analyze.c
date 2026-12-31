#define _POSIX_C_SOURCE 200809L
#include "analyzer.h"
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static int is_separator(unsigned char c)
{
    return c == ' ' || c == '\t' || c == '\n' ||
           c == '\r' || c == '\v' || c == '\f';
}

/* A line means an LF byte, matching wc -l. Words are ASCII-whitespace tokens.
 * UTF-8 is counted in bytes, not Unicode characters or Chinese lexical words. */
void analyze_file(const char *path, FileResult *out)
{
    unsigned char buffer[8192];
    int fd;
    int in_word = 0;
    struct stat info;
    memset(out, 0, sizeof(*out));
    out->pid = getpid();
    fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) { out->error_code = errno; return; }
    if (fstat(fd, &info) < 0) {
        out->error_code = errno;
        (void)close(fd);
        return;
    }
    /* Refuse directories, devices and FIFOs so a demo cannot hang on a pipe. */
    if (!S_ISREG(info.st_mode)) {
        out->error_code = EINVAL;
        (void)close(fd);
        return;
    }
    for (;;) {
        ssize_t n = read(fd, buffer, sizeof(buffer));
        if (n == 0) break;
        if (n < 0) {
            if (errno == EINTR) continue;
            out->error_code = errno;
            break;
        }
        out->bytes += (uint64_t)n;
        for (ssize_t i = 0; i < n; ++i) {
            unsigned char c = buffer[i];
            if (c == '\n') ++out->lines;
            if (is_separator(c)) in_word = 0;
            else if (!in_word) { ++out->words; in_word = 1; }
        }
    }
    if (close(fd) < 0 && out->error_code == 0) out->error_code = errno;
}
