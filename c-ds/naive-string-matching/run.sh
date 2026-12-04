#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o bf bf.c\n'
clang -std=c99 -Wall -Wextra -o bf bf.c
printf '%% ./bf\n'
./bf
