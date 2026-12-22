#!/bin/zsh
cd /tmp/cds3/06-07 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o queens queens.c && ./queens\n'
clang -std=c99 -Wall -Wextra -o queens queens.c && ./queens
