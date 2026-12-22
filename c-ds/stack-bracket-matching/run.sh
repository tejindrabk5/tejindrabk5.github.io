#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o bracket bracket.c\n'
clang -std=c99 -Wall -Wextra -o bracket bracket.c
printf '%% ./bracket\n'
./bracket
