#!/bin/zsh
cd /tmp/cds3/01-04 || exit 1
clear
printf '%% clang -std=c99 -O0 -Wall -Wextra -o maxsub maxsub.c\n'
clang -std=c99 -O0 -Wall -Wextra -o maxsub maxsub.c
printf '%% ./maxsub\n'
./maxsub
