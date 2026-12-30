#include <windows.h>
#include "ipc.h"

std::wstring wide(const std::string &s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), NULL, 0);
    std::wstring w(n, 0); if (n) MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n); return w;
}
std::string utf8(const std::wstring &w) {
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), NULL, 0, NULL, NULL);
    std::string s(n, 0); if (n) WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &s[0], n, NULL, NULL); return s;
}
std::wstring selfPath() { wchar_t p[1024]; DWORD n = GetModuleFileNameW(NULL, p, 1024); return std::wstring(p, n); }
bool polish() {
    static const bool pl = [] {
        wchar_t v[8]; if (GetEnvironmentVariableW(L"PAKER_LANG", v, 8)) return v[0] == L'p';
        return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_POLISH;
    }();
    return pl;
}

bool ask(const std::string &request, std::string &answer) {
    // dokładnie te prawa, które usługa daje użytkownikom (bez tworzenia kolejnych końców potoku)
    const DWORD access = FILE_GENERIC_READ | FILE_WRITE_DATA | FILE_WRITE_ATTRIBUTES;
    HANDLE p = INVALID_HANDLE_VALUE;
    for (int i = 0; i < 4; i++) {
        p = CreateFileW(PIPE_NAME, access, 0, NULL, OPEN_EXISTING, 0, NULL);
        if (p != INVALID_HANDLE_VALUE || GetLastError() != ERROR_PIPE_BUSY) break;
        WaitNamedPipeW(PIPE_NAME, 1000);
    }
    if (p == INVALID_HANDLE_VALUE) return false;
#ifndef TESTMODE
    // po drugiej stronie musi być usługa (sesja 0), a nie program dziecka udający ją, żeby poznać PIN
    ULONG pid = 0; DWORD session = 1;
    if (!GetNamedPipeServerProcessId(p, &pid) || !ProcessIdToSessionId(pid, &session) || session != 0) { CloseHandle(p); return false; }
#endif
    DWORD mode = PIPE_READMODE_MESSAGE, n = 0;
    SetNamedPipeHandleState(p, &mode, NULL, NULL);
    bool ok = WriteFile(p, request.data(), (DWORD)request.size(), &n, NULL) && n == request.size();
    answer.clear();
    while (ok) {
        char b[8192]; BOOL r = ReadFile(p, b, sizeof b, &n, NULL);
        if (!r && GetLastError() != ERROR_MORE_DATA) { ok = false; break; }
        answer.append(b, n);
        if (r) break;
    }
    CloseHandle(p);
    return ok;
}
