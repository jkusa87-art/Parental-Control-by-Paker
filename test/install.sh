#!/bin/bash
# Próba instalatora w Wine: instalacja, aktualizacja, odinstalowanie bez śladów.
cd "$(dirname "$0")/.."; export WINEDEBUG=-all; C=$WINEPREFIX/drive_c; A="$C/Program Files/Parental Control by Paker"; D="$C/ProgramData/Paker Parental Control"
(sleep 1; exec wine build/gra.exe) >/dev/null 2>&1 &   # trzyma Wine przy życiu między krokami
st() { wine sc query PakerParentalControl 2>/dev/null | tr -d '\r' | grep -E "STATE|FAILED|error"; }
for i in 1 2; do timeout 100 wine installer/ParentalControl-Windows.exe /S; echo "instalacja $i: $?"; sleep 4; st; done
ls "$A" "$D"; cat "$D/log.txt"
(cd "$C"; timeout 60 wine "$A/Odinstaluj.exe" /S); sleep 10; echo "po usunięciu:"; st; ls -d "$A" "$D"
wine reg query 'HKLM\SYSTEM\CurrentControlSet\Services\Dnscache\Parameters\DnsPolicyConfig' /s; wine reg query 'HKLM\SOFTWARE\Policies' /s; wine reg query 'HKLM\Software\Microsoft\Windows\CurrentVersion\Uninstall\PakerParentalControlApp'
wineserver -k
