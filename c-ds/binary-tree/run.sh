#!/bin/zsh
cd /tmp/cds3/06-02 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o bitree bitree.c && ./bitree\n'
clang -std=c99 -Wall -Wextra -o bitree bitree.c && ./bitree
