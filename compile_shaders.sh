#!/usr/bin/env bash
set -e
cd "$(dirname "$0")/shaders"

if command -v glslc >/dev/null; then
  compile() { glslc "$1" -o "$2"; }
elif command -v glslangValidator >/dev/null; then
  compile() { glslangValidator -V "$1" -o "$2"; }
else
  echo "need glslc or glslangValidator (Arch: sudo pacman -S shaderc)" >&2
  exit 1
fi

for f in *.vert *.frag; do
  [ -e "$f" ] || continue
  name="${f%.*}"
  case "$f" in
    *.vert) out="${name}_v.spv" ;;
    *.frag) out="${name}_f.spv" ;;
  esac
  echo "$f -> $out"
  compile "$f" "$out"
done
