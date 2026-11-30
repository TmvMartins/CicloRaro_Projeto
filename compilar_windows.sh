#!/usr/bin/env bash
# Execute dentro do terminal MSYS2 UCRT64, no Windows 11.
set -euo pipefail
cd "$(dirname "$0")"
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 cicloraro.c -o cicloraro.exe -lsqlite3 -lws2_32
echo "Compilado. Execute: ./cicloraro.exe local"
