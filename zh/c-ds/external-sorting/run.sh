#!/bin/zsh
cd /tmp/cds3/11-02 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o extmerge extmerge.c && ./extmerge\n'
clang -std=c99 -Wall -Wextra -o extmerge extmerge.c && ./extmerge
