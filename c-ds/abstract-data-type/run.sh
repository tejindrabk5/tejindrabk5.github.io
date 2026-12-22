#!/bin/zsh
cd /tmp/cds3/01-03 || exit 1
clear
printf '%% clang -std=c99 -Wall -Wextra -o adt adt.c && ./adt\n'
clang -std=c99 -Wall -Wextra -o adt adt.c && ./adt
printf '\n%% clang -std=c99 -Wall -Wextra -DSCALED -o adt_scaled adt.c && ./adt_scaled\n'
clang -std=c99 -Wall -Wextra -DSCALED -o adt_scaled adt.c && ./adt_scaled
