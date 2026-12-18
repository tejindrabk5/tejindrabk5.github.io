#!/bin/zsh
cd /tmp/cds3/07-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o aoe aov_aoe.c && ./aoe\n'
clang -std=c99 -Wall -Wextra -o aoe aov_aoe.c && ./aoe
