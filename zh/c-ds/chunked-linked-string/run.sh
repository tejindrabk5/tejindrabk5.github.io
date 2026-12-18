#!/bin/zsh
cd /tmp/cds3/04-04 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o chunk chunk.c && ./chunk\n'
clang -std=c99 -Wall -Wextra -o chunk chunk.c && ./chunk
