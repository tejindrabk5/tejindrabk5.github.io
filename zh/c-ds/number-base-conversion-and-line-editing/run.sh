#!/bin/zsh
cd /tmp/cds3/03-06 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o ce conv_edit.c && ./ce\n'
clang -std=c99 -Wall -Wextra -o ce conv_edit.c && ./ce
