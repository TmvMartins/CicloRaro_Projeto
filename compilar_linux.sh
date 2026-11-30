#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 cicloraro.c -o cicloraro -lsqlite3 -lm
printf 'Compilacao concluida. Execute: ./cicloraro local\n'
