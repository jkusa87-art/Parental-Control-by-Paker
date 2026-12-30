// client.exe POLECENIE [pole…] – rozmowa z usługą w próbach; „\n” w argumencie = nowa linia
#include <windows.h>
#include <cstdio>
#include "../src/ipc.h"
int wmain(int n, wchar_t **a) {
    std::string q; for (int i = 1; i < n; i++) { std::string s = utf8(a[i]); size_t p; while ((p = s.find("\\n")) != std::string::npos) s.replace(p, 2, "\n"); q += (i > 1 ? "\n" : "") + s; }
    std::string r; bool ok = ask(q, r); printf("%s\n", ok ? r.c_str() : "BRAK USLUGI"); return !ok;
}
