#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o dijkstra dijkstra.c\n'
clang -std=c99 -Wall -Wextra -o dijkstra dijkstra.c
printf '%% ./dijkstra\n'
./dijkstra
