#!/bin/zsh
cd /tmp/cds3/06-08 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o catalan catalan.c && ./catalan\n'
clang -std=c99 -Wall -Wextra -o catalan catalan.c && ./catalan
