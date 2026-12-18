#!/bin/zsh
cd /tmp/cds3/06-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o uf unionfind.c && ./uf\n'
clang -std=c99 -Wall -Wextra -o uf unionfind.c && ./uf
