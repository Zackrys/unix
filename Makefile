CC = cc
CPPFLAGS = -Iinclude -D_POSIX_C_SOURCE=200809L
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror -pthread
LDFLAGS = -pthread
SOURCES = src/main.c src/analyze.c src/thread_mode.c src/process_mode.c
TARGET = build/unix-analyzer

.PHONY: all clean test demo
all: $(TARGET)
$(TARGET): $(SOURCES) include/analyzer.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $@ $(LDFLAGS)
test: $(TARGET)
	python3 tests/test_analyzer.py
demo: $(TARGET)
	sh scripts/demo.sh
clean:
	rm -rf build
