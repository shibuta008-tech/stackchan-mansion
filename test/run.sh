#!/bin/sh
# PC 上でゲームを通しで検証する。 M5GFX の場所を M5GFX_DIR で指定、SDL2 が必要。
#   M5GFX_DIR=~/Documents/Arduino/libraries/M5GFX test/run.sh [画面を保存するフォルダ]
set -e
cd "$(dirname "$0")/.."
: "${M5GFX_DIR:?M5GFX のフォルダを M5GFX_DIR に指定してください}"
OUT=${BUILD_DIR:-.build-test}
mkdir -p "$OUT"
FLAGS="-std=gnu++17 -O1 -w -I$M5GFX_DIR/src $(sdl2-config --cflags)"
if [ ! -f "$OUT/m5gfx.a" ]; then
    find "$M5GFX_DIR/src" \( -name '*.cpp' -o -name '*.c' \) | while read -r f; do
        o="$OUT/$(echo "${f#"$M5GFX_DIR"/}" | tr '/' '_').o"
        case "$f" in *.c) cc -O1 -w -I"$M5GFX_DIR/src" -c "$f" -o "$o" ;; *) c++ $FLAGS -c "$f" -o "$o" ;; esac
    done
    ar rcs "$OUT/m5gfx.a" "$OUT"/src_*.o
fi
c++ $FLAGS -Wall test/test_game.cpp test/hal_sim.cpp src/game.cpp "$OUT/m5gfx.a" $(sdl2-config --libs) -o "$OUT/test_game"
c++ -std=c++17 -O2 -Wall test/test_star.cpp -o "$OUT/test_star"
"$OUT/test_star" test/strokes.txt
c++ -std=c++17 -O2 -Wall test/test_color.cpp -o "$OUT/test_color"
"$OUT/test_color" test/colors.txt
# 日本語、英語、簡体字、繁体字、韓国語で、同じテストを通す
[ -n "$1" ] && mkdir -p "$1" "$1/en" "$1/zh" "$1/tw" "$1/ko"
"$OUT/test_game" "$1" || NG=1
"$OUT/test_game" "${1:+$1/en}" en || NG=1
"$OUT/test_game" "${1:+$1/zh}" zh || NG=1
"$OUT/test_game" "${1:+$1/tw}" tw || NG=1
"$OUT/test_game" "${1:+$1/ko}" ko || NG=1
[ -z "$NG" ]
