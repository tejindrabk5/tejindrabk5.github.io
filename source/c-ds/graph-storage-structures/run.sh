#!/bin/zsh
cd /tmp/cds3/07-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o graph_store graph_store.c && ./graph_store\n'
clang -std=c99 -Wall -Wextra -o graph_store graph_store.c && ./graph_store
