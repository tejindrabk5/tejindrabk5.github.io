#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o queue queue.c\n'
clang -std=c99 -Wall -Wextra -o queue queue.c
printf '%% ./queue\n'
./queue
