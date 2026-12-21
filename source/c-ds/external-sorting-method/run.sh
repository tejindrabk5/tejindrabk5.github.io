#!/bin/zsh
cd /tmp/cds3/11-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -O2 -o tm timing.c && ./tm\n'
clang -std=c99 -Wall -Wextra -O2 -o tm timing.c && ./tm
