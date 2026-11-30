@echo off
REM Execute em terminal MSYS2 UCRT64 que tenha gcc e SQLite instalados.
gcc -std=c11 -Wall -Wextra -O2 cicloraro.c -o cicloraro.exe -lsqlite3 -lws2_32
if errorlevel 1 (
  echo Falha ao compilar. Consulte README.md.
  exit /b 1
)
echo Compilacao concluida! Execute: cicloraro.exe local
