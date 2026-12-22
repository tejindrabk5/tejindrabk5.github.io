#!/bin/zsh
cd /tmp/cds3/02-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o dlist dlist.c && ./dlist\n'
clang -std=c99 -Wall -Wextra -o dlist dlist.c && ./dlist
