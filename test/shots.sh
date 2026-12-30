#!/bin/bash
# Zrzuty okien w Wine. $1 = folder
cd "$(dirname "$0")/../build"; export WINEDEBUG=-all; O=$1; mkdir -p $O
rm -rf "$(find $WINEPREFIX -type d -name paker-pc-test | head -1)"
(wine ParentalControl-test.exe /service >/dev/null 2>&1 &); sleep 5
(wine ParentalControl-test.exe >/dev/null 2>&1 &); sleep 5
W=$(xdotool search --name "Kontrola rodz|Parental Control" | tail -1); xdotool windowactivate $W; sleep 1
s() { sleep 0.7; import -window $W $O/$1.png; }
k() { xdotool mousemove --window $W $1 $2 click 1; sleep 0.8; }
s 0-pin; k 400 216; xdotool type 1234; k 400 286; xdotool type 1234; s 0-pin2; k 430 337; s 1-czas
k 230 76; k 774 539; s 1-czas2; k 90 99; s 2-dzis; k 404 345; s 2-dzis2
k 90 187; k 350 103; xdotool type gra.exe; k 789 102; s 3-gry; k 774 539
k 90 231; k 246 94; k 246 140; k 500 330; xdotool type tiktok.com; k 774 539; s 4-strony
k 90 275; s 5-raport; k 90 319; s 6-ustawienia
(wine ParentalControl-test.exe /agent >/dev/null 2>&1 &); sleep 4; import -window root $O/7-dziecko.png
k 90 99; k 340 433; sleep 4; s 8-zablokowane; import -window root $O/9-koniec.png
wineserver -k
