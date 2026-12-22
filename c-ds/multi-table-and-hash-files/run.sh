#!/bin/zsh
cd /tmp/cds3/12-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o mh multi_hash.c && ./mh\n'
clang -std=c99 -Wall -Wextra -o mh multi_hash.c && ./mh
