#include <windows.h>
#include <shellapi.h>
#include "ipc.h"

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) {
    int n = 0; LPWSTR *a = CommandLineToArgvW(GetCommandLineW(), &n);
    std::wstring m = n > 1 ? a[1] : L"";
    if (m == L"/service") return serviceMain();
    if (m == L"/agent") return agentMain();
    if (m == L"/install") return installService();
    if (m == L"/uninstall") return uninstallService();
    return panelMain(m == L"/setup");
}
