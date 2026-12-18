#!/bin/zsh
cd /tmp/cds3/08-05 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o gc gc.c && ./gc\n'
clang -std=c99 -Wall -Wextra -o gc gc.c && ./gc
