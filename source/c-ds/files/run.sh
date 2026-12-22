#!/bin/zsh
cd /tmp/cds3/12-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o files files.c && ./files\n'
clang -std=c99 -Wall -Wextra -o files files.c && ./files
