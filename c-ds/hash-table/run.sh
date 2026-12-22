#!/bin/zsh
cd /tmp/cds3/09-03 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o hash hash.c && ./hash\n'
clang -std=c99 -Wall -Wextra -o hash hash.c && ./hash
