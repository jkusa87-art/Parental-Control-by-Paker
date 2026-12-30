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
static const struct { const wchar_t *en, *t[12]; } TEXTS[] = {
#include "lang.inc"
};
static const wchar_t *const KEY = L"Software\\Paker\\ParentalControl";
std::wstring setting(const wchar_t *name) {
    wchar_t v[32] = L""; DWORD n = sizeof v; return RegGetValueW(HKEY_CURRENT_USER, KEY, name, RRF_RT_REG_SZ, NULL, v, &n) ? L"" : v;
}
void setSetting(const wchar_t *name, const std::wstring &v) { RegSetKeyValueW(HKEY_CURRENT_USER, KEY, name, REG_SZ, v.c_str(), (DWORD)(v.size() + 1) * 2); }
int language() {
    static const int l = [] {
        static const wchar_t CODES[] = L"plendefresitptnlcsskukrutrzh";
        static const WORD IDS[] = {LANG_POLISH, LANG_ENGLISH, LANG_GERMAN, LANG_FRENCH, LANG_SPANISH, LANG_ITALIAN, LANG_PORTUGUESE, LANG_DUTCH, LANG_CZECH, LANG_SLOVAK, LANG_UKRAINIAN, LANG_RUSSIAN, LANG_TURKISH, LANG_CHINESE};
        wchar_t v[8] = L""; bool set = GetEnvironmentVariableW(L"PAKER_LANG", v, 8) == 2;
        if (std::wstring w = setting(L"Lang"); !set && w.size() == 2) { v[0] = w[0]; v[1] = w[1]; set = true; }
        for (int i = 0; i < 14; i++) if (set ? v[0] == CODES[i * 2] && v[1] == CODES[i * 2 + 1] : PRIMARYLANGID(GetUserDefaultUILanguage()) == IDS[i]) return i;
        return 1;
    }();
    return l;
}
const char *langCode() { static const char *C[] = {"pl", "en", "de", "fr", "es", "it", "pt", "nl", "cs", "sk", "uk", "ru", "tr", "zh"}; return C[language()]; }
const wchar_t *tr(const wchar_t *pl, const wchar_t *en) {
    int l = language(); if (l < 2) return l ? en : pl;
    for (auto &x : TEXTS) if (!wcscmp(x.en, en)) return x.t[l - 2];
    return en;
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
    ULONG session = 1;
    if (!GetNamedPipeServerSessionId(p, &session) || session != 0) { CloseHandle(p); return false; }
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
