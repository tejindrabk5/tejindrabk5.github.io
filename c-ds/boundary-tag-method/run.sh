#!/bin/zsh
cd /tmp/cds3/08-03 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o bd boundary.c && ./bd\n'
clang -std=c99 -Wall -Wextra -o bd boundary.c && ./bd
