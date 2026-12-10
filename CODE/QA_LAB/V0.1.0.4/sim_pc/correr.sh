#!/bin/sh
# Compila el firmware real contra los mocks y corre las pruebas.
# Uso: ./correr.sh        (resumen)
#      ./correr.sh -v     (muestra tambien la salida serie del firmware)
set -e
cd "$(dirname "$0")"
OUT="${TMPDIR:-/tmp}/qa_bot_sim"
g++ -std=gnu++17 -O1 -g -Wall -Wextra -Wformat=2 -Wno-unused-parameter \
    -fsanitize=address,undefined -fno-sanitize-recover=undefined \
    -I mocks test_qa_bot.cpp -o "$OUT"
"$OUT" "$@"
