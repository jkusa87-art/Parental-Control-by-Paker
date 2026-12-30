# Kontrola rodzicielska by Paker 0.1.1 (wersja testowa)

Darmowe limity czasu, blokada gier i stron na komputerze dziecka. Windows 10 i 11 (64-bit), bez konta i bez serwera: wszystko zostaje na komputerze.

- **Czas:** osobne godziny i limit na każdy dzień. Ostrzeżenia 15, 5 i 1 minutę przed końcem, potem ekran logowania. Otwarte programy nie są zamykane.
- **Dziś:** dodanie lub odjęcie minut, blokada od ręki.
- **Gry i programy:** blokada albo dzienny limit. Zmiana nazwy pliku zwykle nie pomaga jej obejść.
- **Strony:** własna lista, czaty AI, filtr dla dzieci DNS4EU. Tylko gdy dziecko jest zalogowane.
- **Raport:** czas programów z ostatnich 30 dni.
- **14 języków**, jasny i ciemny motyw.
- **PIN rodzica:** zapisany jako skrót PBKDF2, z blokadą po 5 złych próbach.

## Wymagania
Dziecko ma własne **zwykłe** konto Windows (nie administratora), a konto rodzica ma hasło.

## Czego nie robi
Nie działa w trybie awaryjnym Windows ani po uruchomieniu innego systemu z pendrive'a. VPN lub przeglądarka z własnym szyfrowanym DNS może ominąć blokadę stron. Filtr dla dzieci nie włączy się razem z blokadą stron w Ochronie AI by Paker.

## Budowanie
`./build.sh` (g++, mingw-w64, NSIS). Próby w Wine: `./build.sh test`, `test/wine.sh`, `test/install.sh`, `test/shots.sh`.

Licencja GPL-3.0-only.
