#!/bin/zsh
cd /tmp/cds3/03-07 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o bank bank.c && ./bank\n'
clang -std=c99 -Wall -Wextra -o bank bank.c && ./bank
