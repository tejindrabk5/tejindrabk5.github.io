#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o polyn polyn.c\n'
clang -std=c99 -Wall -Wextra -o polyn polyn.c
printf '%% ./polyn\n'
./polyn
