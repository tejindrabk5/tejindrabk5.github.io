#!/bin/zsh
cd /tmp/cds3/05-04 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o glist glist.c && ./glist\n'
clang -std=c99 -Wall -Wextra -o glist glist.c && ./glist
