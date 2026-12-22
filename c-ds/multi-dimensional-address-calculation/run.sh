#!/bin/zsh
cd /tmp/cds3/05-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o addr addr.c && ./addr\n'
clang -std=c99 -Wall -Wextra -o addr addr.c && ./addr
