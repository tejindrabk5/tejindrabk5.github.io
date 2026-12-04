#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o graph graph.c\n'
clang -std=c99 -Wall -Wextra -o graph graph.c
printf '%% ./graph\n'
./graph
