#!/bin/zsh
cd /tmp/cds3/03-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o maze_expr maze_expr.c && ./maze_expr\n'
clang -std=c99 -Wall -Wextra -o maze_expr maze_expr.c && ./maze_expr
