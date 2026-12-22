#!/bin/zsh
cd /tmp/cds3/11-03 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o rs replace_select.c && ./rs\n'
clang -std=c99 -Wall -Wextra -o rs replace_select.c && ./rs
