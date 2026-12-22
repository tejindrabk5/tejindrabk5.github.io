#!/bin/zsh
cd /tmp/cds3/10-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o st stable.c && ./st\n'
clang -std=c99 -Wall -Wextra -o st stable.c && ./st
