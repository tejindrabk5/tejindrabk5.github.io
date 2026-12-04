#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o bst bst.c\n'
clang -std=c99 -Wall -Wextra -o bst bst.c
printf '%% ./bst\n'
./bst
