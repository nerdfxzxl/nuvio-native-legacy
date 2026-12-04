#!/usr/bin/env bash
# Exact local artifacts used by NuvioMedia/NuvioTV dev. Retain embedded notices.
set -euo pipefail
out=${1:?output directory required}
pin=9ba270d600e35585226d672770c7d03aba4baeee
manifest=$(dirname "$0")/player2-engine.sha256
mkdir -p "$out"
tmp=$(mktemp -d "$out/.stage.XXXXXXXX")
trap 'rm -rf "$tmp"' EXIT
while read -r digest name; do
  if [[ -f "$out/$name" ]] && echo "$digest  $out/$name" | sha256sum --check --status; then continue; fi
  curl --fail --silent --show-error --location --retry 3 "https://raw.githubusercontent.com/NuvioMedia/NuvioTV/$pin/app/libs/$name" -o "$tmp/$name"
  echo "$digest  $tmp/$name" | sha256sum --check --status
  mv "$tmp/$name" "$out/$name"
done < "$manifest"
