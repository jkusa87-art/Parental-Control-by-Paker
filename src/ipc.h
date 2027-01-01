#pragma once
// Rozmowa okien programu z usługą przez lokalny potok. Polecenie i dane: UTF-8, pola rozdzielone znakiem nowej linii.
#include <string>
#ifdef TESTMODE
#define PIPE_NAME L"\\\\.\\pipe\\PakerParentalTest"
#else
#define PIPE_NAME L"\\\\.\\pipe\\PakerParentalControl"
#endif
#define SERVICE_NAME L"PakerParentalControl"
#define VERSION L"0.1.3"
std::wstring wide(const std::string &s);
std::string utf8(const std::wstring &w);
bool ask(const std::string &request, std::string &answer);     // false = usługa nie odpowiada
int serviceMain();                                             // ParentalControl.exe /service
int installService();
int uninstallService();
int agentMain();                                               // okno dziecka: /agent
int panelMain(bool firstRun, const std::wstring &dir = L"", const std::wstring &code = L"", bool pinOnly = false);                                  // okno rodzica
std::wstring selfPath();
int language();                                               // 0 pl, 1 en, dalej kolejność z tools/lang.py; brak języka systemu = angielski
const char *langCode();
std::wstring setting(const wchar_t *name);                      // HKCU\Software\Paker\ParentalControl
void setSetting(const wchar_t *name, const std::wstring &v);
const wchar_t *tr(const wchar_t *pl, const wchar_t *en);
#define TR(pl, en) tr(L##pl, L##en)
