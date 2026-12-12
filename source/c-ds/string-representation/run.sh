#!/bin/zsh
cd /tmp/cds3/04-01 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o strstore strstore.c && ./strstore\n'
clang -std=c99 -Wall -Wextra -o strstore strstore.c && ./strstore
