#!/bin/zsh
cd "$(dirname "$0")"
printf '%% clang -std=c99 -Wall -Wextra -o huffman huffman.c\n'
clang -std=c99 -Wall -Wextra -o huffman huffman.c
printf '%% ./huffman\n'
./huffman
