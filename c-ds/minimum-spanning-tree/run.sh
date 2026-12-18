#!/bin/zsh
cd /tmp/cds3/07-04 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o mst mst.c && ./mst\n'
clang -std=c99 -Wall -Wextra -o mst mst.c && ./mst
