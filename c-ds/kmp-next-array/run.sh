#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o kmp kmp.c\n'
clang -std=c99 -Wall -Wextra -o kmp kmp.c
printf '%% ./kmp\n'
./kmp
