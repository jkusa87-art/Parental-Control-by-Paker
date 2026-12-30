#!/bin/sh
# Testy logiki, potem ParentalControl.exe (mingw-w64, bez zależności poza Windows). „./build.sh test” buduje też wersję do prób w Wine.
set -e
cd "$(dirname "$0")"; mkdir -p build stage
g++ -std=c++17 -Wall -Wextra -o build/test src/core.cpp src/banners.cpp test/test.cpp && build/test
x86_64-w64-mingw32-windres -I res res/app.rc build/res.o
b() { x86_64-w64-mingw32-g++ -std=c++17 -Wall -Os -s -static -municode -mwindows -DUNICODE -D_WIN32_WINNT=0x0A00 -finput-charset=utf-8 $2 src/*.cpp build/res.o -o "$1" \
  -lcomctl32 -lcomdlg32 -lshell32 -lversion -ladvapi32 -lgdi32 -lole32 -lwtsapi32 -luserenv -lnetapi32 -lbcrypt -lws2_32; }
b stage/ParentalControl.exe
[ "$1" != test ] || b build/ParentalControl-test.exe -DTESTMODE
v=$(sed -n 's/^#define VERSION L"\(.*\)"/\1/p' src/ipc.h)
cp res/icon.ico installer/
(cd installer && makensis -V2 -DVERSION=$v -DSRCDIR=../stage parental.nsi)
