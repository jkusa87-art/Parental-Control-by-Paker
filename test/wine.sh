#!/bin/bash
# Próba usługi w Wine: polecenia, PIN, liczenie, zamykanie programów, reguły stron.
cd "$(dirname "$0")/.."; export WINEDEBUG=-all
pkill -f ParentalControl-test; pkill gra.exe; sleep 1; rm -rf "$(find $WINEPREFIX -type d -name paker-pc-test | head -1)"
(cd build; wine ParentalControl-test.exe /service >/tmp/s.log 2>&1 &) ; sleep 5
c() { echo "> $*"; timeout 20 wine build/client.exe "$@" 2>/dev/null | tr -d '\r'; }
c HELLO; c LIST x; c SETPIN "" 12; c SETPIN "" 1234; c LIST 9999; c LIST 1234
SID=$(timeout 20 wine build/client.exe LIST 1234 2>/dev/null | tr -d '\r' | grep Zosia | cut -f1)
c STATUS
D=;for i in 0 1 2 3 4 5 6; do D="$D\\nday$i=0,1440,60"; done
(cd build; wine gra.exe >/dev/null 2>&1 & wine notepad >/dev/null 2>&1 &); sleep 3
c SET 1234 $SID "on=1$D\\nadult=1\\nai=1\\napp=0,gra.exe\\napp=30,notepad.exe\\nsite=https://www.TikTok.com/x"; c GET 1234 $SID
sleep 6; c STATUS; echo "gra: $(pgrep -c gra.exe) notatnik: $(pgrep -c notepad)"
c ADD 1234 $SID 30; c INFO 1234 $SID; c LOCK 1234 $SID 1; c STATUS; c LOCK 1234 $SID 0; c SET 1234 S-1-5-32-544 on=1
wine reg query 'HKLM\SYSTEM\CurrentControlSet\Services\Dnscache\Parameters\DnsPolicyConfig' /s | tr -d '\r'; wine reg query 'HKLM\SOFTWARE\Policies' /s | tr -d '\r'
python3 - <<'P'
import socket
q=b'\x12\x34\x01\x00\x00\x01\x00\x00\x00\x00\x00\x01\x06tiktok\x03com\x00\x00\x01\x00\x01'+b'\0\0)\x10\0\0\0\0\0\0\0'
s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.settimeout(2);a=('127.7.7.7',5399);s.sendto(q,a);print('DNS',s.recv(512).hex())
for bad in (b'x',b'\0'*17,b'\x12\x34\x01\0\0\1\0\0\0\0\0\0'+b'\x3f'*30): s.sendto(bad,a)
s.sendto(q,a);print('DNS po śmieciach',len(s.recv(512)))
P
for i in 1 2 3 4 5; do c LIST zly$i; done; c LIST 1234
sleep 20; find $WINEPREFIX -path '*paker-pc-test*' -type f -exec sh -c 'echo "== ${1##*/}"; cat "$1"' _ {} \;
pkill gra.exe; wineserver -k 2>/dev/null
