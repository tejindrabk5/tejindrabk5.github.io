#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o bitree bitree.c\n'
clang -std=c99 -Wall -Wextra -o bitree bitree.c
printf '%% ./bitree\n'
./bitree
