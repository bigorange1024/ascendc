#!/usr/bin/env bash
# Rebuild draft PDF/PNG from Graphviz sources. Final art may replace these files.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")" && pwd)"
FONT="${GRAPHVIZ_FONT:-WenQuanYi Micro Hei}"
mkdir -p "$ROOT"
for dot in "$ROOT"/src/*.dot; do
  base="$(basename "$dot" .dot)"
  # inject fontname if not already set on graph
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
