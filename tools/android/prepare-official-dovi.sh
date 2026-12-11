#!/usr/bin/env bash
# Obtain exactly the bridge and static archives from the physically accepted
# NuvioTV control. Check Git blob IDs for each file, including cached inputs.
set -euo pipefail
root="${1:?destination required}"
rev=8450cbef86c882748dfa052fffb9227aa02a0800
base="https://raw.githubusercontent.com/nerdfxzxl/NuvioTV/$rev"
fetch() {
  local expected="$1" path="$2" target="$root/$2"
  mkdir -p "$(dirname "$target")"
  if [[ -f "$target" && "$(git hash-object "$target")" == "$expected" ]]; then return; fi
  if [[ "${NUVIO_ANDROID_OFFLINE:-0}" == 1 ]]; then
    echo "Missing verified official DV input in offline mode: $path" >&2; exit 1
  fi
  local temp
  temp="$(mktemp "$target.XXXXXX")"
  if ! curl --fail --location --retry 3 --silent --show-error "$base/$path" -o "$temp" ||
     [[ "$(git hash-object "$temp")" != "$expected" ]]; then
    rm -f "$temp"
    echo "Official Dolby Vision input verification failed: $path" >&2; exit 1
  fi
  mv "$temp" "$target"
}
fetch a6c501ea2034ed6e3a7c2b64b29803a018c03cf6 app/src/main/cpp/dovi_bridge.cpp
fetch fe0ef1393637a68716a5ea8f4df50ecb8497598d DV7/libdovi/android-arm64/include/libdovi/rpu_parser.h
fetch e5f592abd3c9ceba4303bf94e97ff97e54bbc3c8 DV7/libdovi/android-arm64/lib/libdovi.a
fetch fe0ef1393637a68716a5ea8f4df50ecb8497598d DV7/libdovi/android-armeabi-v7a/include/libdovi/rpu_parser.h
fetch 868a1cb89318eea5ad6636ae8656bfc52ce6bb7c DV7/libdovi/android-armeabi-v7a/lib/libdovi.a
fetch e72bfddabc15be5718a7cc061ac10e47741d8219 LICENSE
echo "Verified original NuvioTV Dolby Vision inputs at $rev"
