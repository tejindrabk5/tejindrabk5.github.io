#!/bin/zsh
cd /tmp/cds3/08-02 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o buddy buddy.c && ./buddy\n'
clang -std=c99 -Wall -Wextra -o buddy buddy.c && ./buddy
