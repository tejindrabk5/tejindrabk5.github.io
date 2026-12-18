#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o sparse sparse.c\n'
clang -std=c99 -Wall -Wextra -o sparse sparse.c
printf '%% ./sparse\n'
./sparse
