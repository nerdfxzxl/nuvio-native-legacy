#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# ISSUE #42: "Settings are not getting saved (in player caption settings
# mainly)". Roda o mesmo binario em DOIS PROCESSOS — "mata o processo e
# reabre" so prova alguma coisa quando os `static` de player.c voltam ao
# valor de fabrica entre uma chamada e outra, o que um so processo no mesmo
# `main` nao demonstra.
set -eu
cd "$(dirname "$0")/.."

DADOS="$(mktemp -d)"
ARTE="$(mktemp -d)"
BIN="$(mktemp "${TMPDIR:-/tmp}/nuvio-player-prefs-tests.XXXXXX")"
trap 'rm -rf "$DADOS" "$ARTE"; rm -f "$BIN"' EXIT

sources=()
for source in src/*.c src/dts/*.c; do
  if [ "$source" != src/main.c ]; then sources+=("$source"); fi
done
if [ "$(uname -s)" = Darwin ]; then
  cc "${sources[@]}" tests/player_prefs.c -Isrc -o "$BIN" \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  cc "${sources[@]}" tests/player_prefs.c -Isrc -o "$BIN" \
    -O1 -g $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf) -lz -lGL -lm \
    -Wno-deprecated-declarations -Wno-macro-redefined
fi

export NUVIO_DADOS="$DADOS"
export NUVIO_ARTE_TESTE="$ARTE"
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-dummy}"
"$BIN" escrever
"$BIN" ler
"$BIN" migrar
"$BIN" migrado
"$BIN" migrar-contorno
"$BIN" preservar-contorno
"$BIN" preservar-contorno-sem-marcador
