#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -g -fsanitize=address -o uaf uaf.c\n'
clang -g -fsanitize=address -o uaf uaf.c
printf '%% ./uaf\n'
./uaf 2>&1 | head -17
