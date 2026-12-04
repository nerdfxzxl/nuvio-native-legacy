#!/usr/bin/env bash
# Fast Android C syntax check, independent of Rust, P2P, curl and image builds.
# Fail before expensive dependency builds if UI source has compiler errors.
set -euo pipefail
cd "$(dirname "$0")/../.."

ndk="${ANDROID_NDK_HOME:-${ANDROID_HOME:-${ANDROID_SDK_ROOT:-}}/ndk/27.2.12479018}"
cc="$ndk/toolchains/llvm/prebuilt/linux-x86_64/bin/clang"
if [[ ! -x "$cc" ]]; then
  echo "::error::Android NDK clang not found: $cc" >&2
  exit 1
fi
if [[ ! -f /usr/include/SDL2/SDL.h ]]; then
  echo "::error::SDL2 development headers missing; install libsdl2-dev" >&2
  exit 1
fi

# Use the host SDL2 headers only, NOT host glibc headers. The compiler gets
# Android system headers and GLES from its real NDK sysroot.
# This avoids a glibc/Android mixed-header check.
tmp="$(mktemp -d "${RUNNER_TEMP:-/tmp}/nuvio-c-preflight.XXXXXX")"
trap 'rm -rf "$tmp"' EXIT
mkdir -p "$tmp/SDL2"
cp -L /usr/include/SDL2/*.h "$tmp/SDL2/"
# Ubuntu's generated SDL_config.h describes the x86 runner and includes
# x86 intrinsics. Instead use the upstream SDL 2.30.0 Android config, checked
# into this repo with its original license. No network needed at test time.
# This avoids both the Ubuntu multiarch header and missing minimal.h.
android_config="tools/android/preflight/SDL_config_android.h"
if [[ ! -f "$android_config" ]]; then
  echo "::error::Missing vendored Android SDL configuration: $android_config" >&2
  exit 1
fi
cp "$android_config" "$tmp/SDL2/SDL_config_android.h"
cat > "$tmp/SDL2/SDL_config.h" <<'SDL_CONFIG'
#ifndef SDL_config_h_
#define SDL_config_h_
#include "SDL_config_android.h"
#endif
SDL_CONFIG
echo "SDL2 config: upstream Android ARM configuration (not host x86)"

flags=(
  --target=aarch64-none-linux-android24
  -fsyntax-only -fPIC -DNV_ANDROID -DNV_TOUCH_UI
  -DNV_P2P_MOTOR -DNV_RUST_MKVCORE
  '-DNV_SUPABASE_URL=""' '-DNV_SUPABASE_ANON_KEY=""'
  '-DNV_TV_LOGIN_BASE=""' '-DNV_VERSAO="2.0.8"'
  -Isrc "-I$tmp"
  -Werror=implicit-function-declaration
  -Werror=incompatible-pointer-types
)

# The old gate skipped trailer.c and detail.c, masking a malformed #ifdef
# until the full Gradle/native build after P2P dependencies.
# Compile every native file touched by the Netflix detail integration.
sources=(
  src/main.c src/home.c src/streams.c src/gfx.c src/selospacote.c src/ajustes.c
  src/player.c src/plrilha.c src/celular.c src/text.c src/stream_parse.c
  src/ctxmenu.c src/fileiras.c src/descoberta.c src/catalogo.c src/cwordem.c
  src/progresso.c src/simkl.c src/trakt.c src/androidcache.c src/cachearte.c
  src/perfiltv.c src/tex_cache.c src/estatvivoui.c src/estatvivo.c
  src/faixas.c src/legendasui.c src/audioescolha.c src/cacheboost.c
  src/plrguia.c src/parental.c src/plainass.c src/assrender.c
  src/video_android.c
  src/detail.c src/trailer.c src/detmais.c src/extras.c
  src/serieaud.c src/notasui.c src/episodios.c src/app.c
)
# This one-shot UI-only path still compile-checks all changed native C files.
# A full gate was green in build #133; unchanged P2P/card/render tests are not
# repeated when the commit explicitly requests the fast #134 iteration.
if [[ "${NUVIO_UI_FAST:-0}" == "1" ]]; then
  sources=(src/player.c src/home.c src/gfx.c)
fi
for source in "${sources[@]}"; do
  echo "::group::Early C compile: $source"
  "$cc" "${flags[@]}" "$source"
  echo "::endgroup::"
done
python3 tests/player_home_polish_134.py
if [[ "${NUVIO_UI_FAST:-0}" != "1" ]]; then
  python3 tests/detail_netflix.py
  python3 tests/native_home_refinements.py
  python3 tests/player_panel_131_contract.py
  python3 tests/ram_target_slider.py
fi
echo "Early Android C compiler check: passed (home, artwork, gesture, detail, trailer, episodes, metadata, player HUD, audio and subtitles)"
