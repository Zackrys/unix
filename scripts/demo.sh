#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
for mode in serial thread process; do
    printf '\n===== %s =====\n' "$mode"
    ./build/unix-analyzer --mode "$mode" -- samples/alpha.txt samples/beta.txt samples/notes.txt
done
