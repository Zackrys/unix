#define _POSIX_C_SOURCE 200809L
#include "analyzer.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int run_serial(char **paths, int count, FileResult *results)
{
    for (int i = 0; i < count; ++i) analyze_file(paths[i], &results[i]);
    return 0;
}

static void usage(const char *program)
{
    printf("Usage: %s [--mode serial|thread|process] [--json] -- FILE...\n", program);
    printf("Up to %d regular files. Default mode: serial.\n", MAX_FILES);
    puts("lines: LF bytes; words: ASCII-whitespace tokens; bytes: raw bytes.");
}

static void json_string(const char *s)
{
    putchar('"');
    for (const unsigned char *p = (const unsigned char *)s; *p; ++p) {
        if (*p == '"' || *p == '\\') { putchar('\\'); putchar(*p); }
        else if (*p < 32) printf("\\u%04x", (unsigned int)*p);
        else putchar(*p);
    }
    putchar('"');
}

int main(int argc, char **argv)
{
    const char *mode = "serial";
    int json = 0;
    int i = 1;
    while (i < argc) {
        if (strcmp(argv[i], "--") == 0) { ++i; break; }
        if (strcmp(argv[i], "--help") == 0) { usage(argv[0]); return 0; }
        if (strcmp(argv[i], "--json") == 0) { json = 1; ++i; continue; }
        if (strcmp(argv[i], "--mode") == 0 && i + 1 < argc) { mode = argv[i + 1]; i += 2; continue; }
        if (argv[i][0] == '-') { fprintf(stderr, "Unknown or incomplete option: %s\n", argv[i]); return 2; }
        break;
    }
    if (strcmp(mode, "serial") && strcmp(mode, "thread") && strcmp(mode, "process")) {
        fputs("Invalid mode. Choose serial, thread or process.\n", stderr);
        return 2;
    }
    int count = argc - i;
    if (count < 1 || count > MAX_FILES) { usage(argv[0]); return 2; }
    char **paths = &argv[i];
    FileResult results[MAX_FILES] = {{0}};
    int failed;
    if (!strcmp(mode, "thread")) failed = run_threads(paths, count, results);
    else if (!strcmp(mode, "process")) failed = run_processes(paths, count, results);
    else failed = run_serial(paths, count, results);
    uint64_t lines = 0, words = 0, bytes = 0;
    int successful = 0;
    for (int j = 0; j < count; ++j) {
        if (results[j].error_code) failed = 1;
        else {
            lines += results[j].lines; words += results[j].words; bytes += results[j].bytes;
            ++successful;
        }
    }
    if (json) {
        printf("{\"mode\":\"%s\",\"parent_pid\":%ld,\"files\":[", mode, (long)getpid());
        for (int j = 0; j < count; ++j) {
            if (j) putchar(',');
            fputs("{\"path\":", stdout); json_string(paths[j]);
            printf(",\"worker\":%d,\"pid\":%ld,\"ok\":%s,\"lines\":%" PRIu64
                   ",\"words\":%" PRIu64 ",\"bytes\":%" PRIu64 ",\"error\":",
                   j + 1, (long)results[j].pid, results[j].error_code ? "false" : "true",
                   results[j].lines, results[j].words, results[j].bytes);
            json_string(results[j].error_code ? strerror(results[j].error_code) : "");
            putchar('}');
        }
        printf("],\"total\":{\"successful_files\":%d,\"lines\":%" PRIu64
               ",\"words\":%" PRIu64 ",\"bytes\":%" PRIu64 "}}\n", successful, lines, words, bytes);
    } else {
        printf("MODE=%s  PARENT_PID=%ld\n", mode, (long)getpid());
        printf("%-7s %-10s %8s %8s %10s  %s\n", "WORKER", "PID", "LINES", "WORDS", "BYTES", "FILE / ERROR");
        for (int j = 0; j < count; ++j) {
            FileResult *r = &results[j];
            if (r->error_code) printf("%-7d %-10ld %8s %8s %10s  %s : %s\n", j + 1, (long)r->pid, "ERR", "ERR", "ERR", paths[j], strerror(r->error_code));
            else printf("%-7d %-10ld %8" PRIu64 " %8" PRIu64 " %10" PRIu64 "  %s\n", j + 1, (long)r->pid, r->lines, r->words, r->bytes, paths[j]);
        }
        printf("TOTAL successful=%d/%d lines=%" PRIu64 " words=%" PRIu64 " bytes=%" PRIu64 "\n", successful, count, lines, words, bytes);
    }
    return failed ? 1 : 0;
}
