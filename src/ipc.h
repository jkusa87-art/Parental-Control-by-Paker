#pragma once
// Rozmowa okien programu z usługą przez lokalny potok. Polecenie i dane: UTF-8, pola rozdzielone znakiem nowej linii.
#include <string>
#ifdef TESTMODE
#define PIPE_NAME L"\\\\.\\pipe\\PakerParentalTest"
#else
#define PIPE_NAME L"\\\\.\\pipe\\PakerParentalControl"
#endif
#define SERVICE_NAME L"PakerParentalControl"
#define VERSION L"0.1.0"
std::wstring wide(const std::string &s);
std::string utf8(const std::wstring &w);
bool ask(const std::string &request, std::string &answer);     // false = usługa nie odpowiada
int serviceMain();                                             // ParentalControl.exe /service
int installService();
int uninstallService();
int agentMain();                                               // okno dziecka: /agent
int panelMain(bool firstRun);                                  // okno rodzica
std::wstring selfPath();
bool polish();
#define TR(pl, en) (polish() ? L##pl : L##en)
