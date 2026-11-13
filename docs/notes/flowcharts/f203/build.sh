#!/usr/bin/env bash
# Optional: rebuild placeholder PDF/PNG from draft-src/*.dot (not required for final art).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
FONT="${GRAPHVIZ_FONT:-WenQuanYi Micro Hei}"
for dot in "$ROOT"/draft-src/*.dot; do
  [ -f "$dot" ] || continue
  base="$(basename "$dot" .dot)"
  tmp="$(mktemp)"
  if ! grep -q 'fontname=' "$dot"; then
    sed "1a\\
  graph [fontname=\"$FONT\"]; node [fontname=\"$FONT\"]; edge [fontname=\"$FONT\"];
" "$dot" > "$tmp"
  else
    cp "$dot" "$tmp"
  fi
  dot -Tpdf -o "$ROOT/${base}.pdf" "$tmp"
  dot -Tpng -Gdpi=160 -o "$ROOT/${base}.png" "$tmp"
  rm -f "$tmp"
  echo "OK $base"
done
