#!/bin/sh
# Testy logiki, potem ParentalControl.exe (mingw-w64, bez zależności poza Windows). „./build.sh test” buduje też wersję do prób w Wine.
set -e
cd "$(dirname "$0")"; mkdir -p build stage
python3 tools/lang.py
g++ -std=c++17 -Wall -Wextra -o build/test src/core.cpp src/banners.cpp test/test.cpp && build/test
x86_64-w64-mingw32-windres -I res res/app.rc build/res.o
b() { x86_64-w64-mingw32-g++-posix -std=c++17 -Wall -Os -s -static -municode -mwindows -DUNICODE -D_WIN32_WINNT=0x0A00 -finput-charset=utf-8 $2 src/*.cpp build/res.o -o "$1" \
  -lcomctl32 -lcomdlg32 -lshell32 -lversion -ladvapi32 -lgdi32 -lole32 -lwtsapi32 -luserenv -lnetapi32 -lbcrypt -lws2_32 -luxtheme -ldwmapi; }
b stage/ParentalControl.exe
[ "$1" != test ] || b build/ParentalControl-test.exe -DTESTMODE
v=$(sed -n 's/^#define VERSION L"\(.*\)"/\1/p' src/ipc.h)
cp res/icon.ico installer/
(cd installer && makensis -V2 -DVERSION=$v -DSRCDIR=../stage parental.nsi)
mkdir -p dist; cp installer/ParentalControl-Windows.exe dist/; (cd dist && sha256sum ParentalControl-Windows.exe > SHA256SUMS.txt)
if [ "$1" = ci ]; then                                  # narzędzia do prób na Windowsie, nie trafiają do wydania
  mkdir -p tools-ci
  x86_64-w64-mingw32-g++ -std=c++17 -static -municode -D_WIN32_WINNT=0x0A00 -o tools-ci/client.exe test/client.cpp src/ipc.cpp
  x86_64-w64-mingw32-windres test/gra.rc build/gra.o
  x86_64-w64-mingw32-g++ -static -municode -mwindows -o tools-ci/gra.exe test/gra.cpp build/gra.o
fi
