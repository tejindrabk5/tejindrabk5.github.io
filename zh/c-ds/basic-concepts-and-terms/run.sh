#!/bin/zsh
cd /tmp/cds3/01-02 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o locate locate.c\n'
clang -std=c99 -Wall -Wextra -o locate locate.c
printf '%% ./locate\n'
./locate
