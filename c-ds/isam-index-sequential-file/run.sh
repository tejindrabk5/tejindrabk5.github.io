#!/bin/zsh
cd /tmp/cds3/12-03 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o isam isam.c && ./isam\n'
clang -std=c99 -Wall -Wextra -o isam isam.c && ./isam
