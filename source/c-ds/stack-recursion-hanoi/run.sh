#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -O2 -o hanoi hanoi.c\n'
clang -std=c99 -Wall -Wextra -O2 -o hanoi hanoi.c
printf '%% ./hanoi\n'
./hanoi
