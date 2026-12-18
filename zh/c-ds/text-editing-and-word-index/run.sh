#!/bin/zsh
cd /tmp/cds3/04-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o wi wordidx.c && ./wi\n'
clang -std=c99 -Wall -Wextra -o wi wordidx.c && ./wi
