// Usługa: pilnuje czasu, programów i stron. Działa jako SYSTEM, więc zwykłe konto dziecka jej nie zatrzyma.
#include <winsock2.h>
#include <windows.h>
#include <aclapi.h>
#include <bcrypt.h>
#include <lm.h>
#include <psapi.h>
#include <sddl.h>
#include <tlhelp32.h>
#include <userenv.h>
#include <wtsapi32.h>
#include <mutex>
#include <set>
#include "core.h"
#include "ipc.h"

namespace {
struct Child { Rules rules; State state; int over = 0; bool dirty = false; };
struct User { std::string sid; std::wstring name; bool admin = false; };

std::mutex lock;                       // chroni wszystko poniżej
std::map<std::string, Child> children;
std::string pinSalt, pinHash;
PinGuard guard;
DYNAMIC_TIME_ZONE_INFORMATION zone;
bool zoneKnown = false;
HANDLE stopEvent;
SERVICE_STATUS_HANDLE statusHandle;
std::map<DWORD, HANDLE> agents;        // okno dziecka w każdej sesji

std::wstring dataDir() {
    wchar_t b[MAX_PATH];
#ifdef TESTMODE
    GetTempPathW(MAX_PATH, b); return std::wstring(b) + L"paker-pc-test\\";
#else
    DWORD n = GetEnvironmentVariableW(L"ProgramData", b, MAX_PATH);
    return (n && n < MAX_PATH ? std::wstring(b) : L"C:\\ProgramData") + L"\\Paker Parental Control\\";
#endif
}

// folder dostępny tylko dla SYSTEM i administratorów
bool prepareDir() {
    std::wstring d = dataDir();
    PSECURITY_DESCRIPTOR sd = NULL;
    if (!ConvertStringSecurityDescriptorToSecurityDescriptorW(L"O:BAD:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)", SDDL_REVISION_1, &sd, NULL)) return false;
    SECURITY_ATTRIBUTES sa = {sizeof sa, sd, FALSE};
    bool ok = CreateDirectoryW(d.c_str(), &sa) != 0;
    if (!ok && GetLastError() == ERROR_ALREADY_EXISTS) {
        DWORD at = GetFileAttributesW(d.c_str());
        if (at != INVALID_FILE_ATTRIBUTES && (at & FILE_ATTRIBUTE_DIRECTORY) && !(at & FILE_ATTRIBUTE_REPARSE_POINT)) {
            // folder mógł założyć ktoś inny przed instalacją – przejmij go i przytnij prawa
            BOOL has, def; PACL acl; PSID owner;
            GetSecurityDescriptorDacl(sd, &has, &acl, &def); GetSecurityDescriptorOwner(sd, &owner, &def);
            SetNamedSecurityInfoW((LPWSTR)d.c_str(), SE_FILE_OBJECT, OWNER_SECURITY_INFORMATION, owner, NULL, NULL, NULL);
            ok = SetNamedSecurityInfoW((LPWSTR)d.c_str(), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, NULL, NULL, acl, NULL) == ERROR_SUCCESS;
        }
    }
    LocalFree(sd);
    return ok;
}
bool readFile(const std::wstring &name, std::string &out) {
    HANDLE f = CreateFileW((dataDir() + name).c_str(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    char b[8192]; DWORD n; out.clear();
    while (ReadFile(f, b, sizeof b, &n, NULL) && n && out.size() < 4000000) out.append(b, n);
    CloseHandle(f); return true;
}
bool writeFile(const std::wstring &name, const std::string &data) {
    std::wstring to = dataDir() + name, tmp = to + L".tmp";
    HANDLE f = CreateFileW(tmp.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return false;
    DWORD n; bool ok = WriteFile(f, data.data(), (DWORD)data.size(), &n, NULL) && n == data.size() && FlushFileBuffers(f);
    CloseHandle(f);
    return ok && MoveFileExW(tmp.c_str(), to.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}
void logLine(const std::string &s) {
    HANDLE f = CreateFileW((dataDir() + L"log.txt").c_str(), GENERIC_WRITE, FILE_SHARE_READ, NULL, OPEN_ALWAYS, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER size; GetFileSizeEx(f, &size);
    if (size.QuadPart > 200000) SetEndOfFile(f); else SetFilePointer(f, 0, NULL, FILE_END);
    SYSTEMTIME t; GetLocalTime(&t); char b[40]; snprintf(b, sizeof b, "%04d-%02d-%02d %02d:%02d:%02d ", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    std::string line = b + s + "\r\n"; DWORD n; WriteFile(f, line.data(), (DWORD)line.size(), &n, NULL); CloseHandle(f);
}

// ── PIN ──
std::string hex(const unsigned char *p, size_t n) { std::string s; char b[3]; while (n--) { snprintf(b, 3, "%02x", *p++); s += b; } return s; }
std::string pinDigest(const std::string &pin, const std::string &salt) {
    unsigned char out[32]; BCRYPT_ALG_HANDLE a;
    if (BCryptOpenAlgorithmProvider(&a, BCRYPT_SHA256_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG)) return "";
    bool ok = BCryptDeriveKeyPBKDF2(a, (PUCHAR)pin.data(), (ULONG)pin.size(), (PUCHAR)salt.data(), (ULONG)salt.size(), 200000, out, sizeof out, 0) == 0;
    BCryptCloseAlgorithmProvider(a, 0);
    return ok ? hex(out, sizeof out) : "";
}
int64_t uptime() { return (int64_t)(GetTickCount64() / 1000); }

// ── zegar: strefa zapamiętana przy ustawianiu, bo zwykłe konto może ją w Windows zmienić ──
Local now() {
    SYSTEMTIME u, l; GetSystemTime(&u); TIME_ZONE_INFORMATION z;
    if (!zoneKnown || !GetTimeZoneInformationForYear(u.wYear, &zone, &z) || !SystemTimeToTzSpecificLocalTime(&z, &u, &l)) GetLocalTime(&l);
    FILETIME f; SystemTimeToFileTime(&l, &f);
    int64_t t = ((int64_t)f.dwHighDateTime << 32 | f.dwLowDateTime) / 10000000 - 11644473600LL;
    return localFrom(t);
}
std::string zoneText() { return zoneKnown ? hex((unsigned char *)&zone, sizeof zone) : ""; }
void zoneRead(const std::string &s) {
    if (s.size() != sizeof zone * 2) return;
    auto *p = (unsigned char *)&zone;
    for (size_t i = 0; i < sizeof zone; i++) p[i] = (unsigned char)strtoul(s.substr(i * 2, 2).c_str(), NULL, 16);
    zoneKnown = true;
}
void zoneRemember() {
    zoneKnown = GetDynamicTimeZoneInformation(&zone) != TIME_ZONE_ID_INVALID;
}

// ── zapis ──
bool saveMain() { return writeFile(L"main.ini", "salt=" + pinSalt + "\npin=" + pinHash + "\nzone=" + zoneText() + "\n"); }
bool saveRules(const std::string &sid) { return writeFile(wide(sid) + L".rules", rulesText(children[sid].rules)); }
void saveStates(bool all) {
    for (auto &c : children) if (c.second.dirty || all) { writeFile(wide(c.first) + L".state", stateText(c.second.state)); c.second.dirty = false; }
}
void load() {
    std::string t;
    if (readFile(L"main.ini", t)) for (auto &l : split(t, '\n')) {
        size_t e = l.find('='); if (e == std::string::npos) continue;
        std::string k = l.substr(0, e), v = l.substr(e + 1);
        if (k == "salt") pinSalt = v; else if (k == "pin") pinHash = v; else if (k == "zone") zoneRead(v);
    }
    WIN32_FIND_DATAW d; HANDLE h = FindFirstFileW((dataDir() + L"S-1-*.rules").c_str(), &d);
    if (h == INVALID_HANDLE_VALUE) return;
    do {
        std::string sid = utf8(d.cFileName); sid.resize(sid.size() - 6);
        Child c;
        if (!readFile(d.cFileName, t) || !parseRules(t, c.rules)) { logLine("uszkodzone zasady: " + sid); continue; }
        if (readFile(wide(sid) + L".state", t)) parseState(t, c.state);
        children[sid] = c;
    } while (FindNextFileW(h, &d));
    FindClose(h);
}

// ── konta ──
std::string tokenSid(HANDLE t);
std::string sidText(PSID s) { LPWSTR w; if (!s || !ConvertSidToStringSidW(s, &w)) return ""; std::string r = utf8(w); LocalFree(w); return r; }
bool adminName(std::wstring &name) {
    BYTE sid[SECURITY_MAX_SID_SIZE]; DWORD n = sizeof sid;
    if (!CreateWellKnownSid(WinBuiltinAdministratorsSid, NULL, sid, &n)) return false;
    wchar_t a[256], d[256]; DWORD an = 256, dn = 256; SID_NAME_USE u;
    if (!LookupAccountSidW(NULL, sid, a, &an, d, &dn, &u)) return false;
    name = a; return true;
}
bool isAdmin(const std::wstring &user) {              // w razie wątpliwości „tak”: takiego konta nie pilnujemy
    std::wstring admins; if (!adminName(admins)) return true;
    LPBYTE b = NULL; DWORD n = 0, total = 0;
    if (NetUserGetLocalGroups(NULL, user.c_str(), 0, LG_INCLUDE_INDIRECT, &b, MAX_PREFERRED_LENGTH, &n, &total) != NERR_Success) return true;
    bool found = false; auto *g = (LOCALGROUP_USERS_INFO_0 *)b;
    for (DWORD i = 0; i < n; i++) if (!_wcsicmp(g[i].lgrui0_name, admins.c_str())) found = true;
    NetApiBufferFree(b); return found;
}
std::vector<User> users() {
    std::vector<User> v; LPBYTE b = NULL; DWORD n = 0, total = 0, resume = 0;
#ifdef TESTMODE
    HANDLE me; OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &me); wchar_t e[4];
    v.push_back({"S-1-5-32-544", L"Rodzic", true}); v.push_back({tokenSid(me), L"Zosia", GetEnvironmentVariableW(L"PAKER_TEST_ADMIN", e, 4) != 0}); CloseHandle(me); return v;
#endif
    NET_API_STATUS s = NetUserEnum(NULL, 0, FILTER_NORMAL_ACCOUNT, &b, MAX_PREFERRED_LENGTH, &n, &total, &resume);
    if (s != NERR_Success && s != ERROR_MORE_DATA) return v;
    auto *u = (USER_INFO_0 *)b;
    for (DWORD i = 0; i < n; i++) {
        LPBYTE x = NULL; BYTE sid[SECURITY_MAX_SID_SIZE]; DWORD sn = sizeof sid, dn = 256; wchar_t dom[256]; SID_NAME_USE use;
        if (NetUserGetInfo(NULL, u[i].usri0_name, 2, &x) != NERR_Success) continue;
        auto *info = (USER_INFO_2 *)x;
        bool off = info->usri2_flags & UF_ACCOUNTDISABLE;
        std::wstring full = info->usri2_full_name ? info->usri2_full_name : L"", name = u[i].usri0_name;
        NetApiBufferFree(x);
        wchar_t pc[64]; DWORD pn = 64; GetComputerNameW(pc, &pn);
        if (off || !LookupAccountNameW(NULL, (std::wstring(pc) + L"\\" + name).c_str(), sid, &sn, dom, &dn, &use)) continue;
        v.push_back({sidText(sid), full.empty() || full == name ? name : full + L" (" + name + L")", isAdmin(name)});
    }
    NetApiBufferFree(b); return v;
}

// ── sesje ──
// WTSINFOEXW (poziom 1) – brak go w nagłówkach mingw; dane za polem Level są wyrównane do 8 bajtów
struct SessionInfoEx { DWORD level, pad; ULONG id; int state; LONG flags; };   // flags: 0 = zablokowana, 1 = odblokowana
const WTS_INFO_CLASS SESSION_INFO_EX = (WTS_INFO_CLASS)25;
struct Session { DWORD id; std::string sid; };
std::string tokenSid(HANDLE t) {
    BYTE b[256]; DWORD n;
    return GetTokenInformation(t, TokenUser, b, sizeof b, &n) ? sidText(((TOKEN_USER *)b)->User.Sid) : "";
}
std::vector<Session> sessions() {                     // zalogowane, aktywne i odblokowane
    std::vector<Session> v;
#ifdef TESTMODE
    HANDLE t; DWORD id; ProcessIdToSessionId(GetCurrentProcessId(), &id);
    OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &t); v.push_back({id, tokenSid(t)}); CloseHandle(t); return v;
#endif
    PWTS_SESSION_INFOW s; DWORD n;
    if (!WTSEnumerateSessionsW(WTS_CURRENT_SERVER_HANDLE, 0, 1, &s, &n)) return v;
    for (DWORD i = 0; i < n; i++) {
        if (s[i].State != WTSActive) continue;
        LPWSTR b = NULL; DWORD len = 0; bool locked = false;
        if (WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, s[i].SessionId, SESSION_INFO_EX, &b, &len) && b) {
            auto *x = (SessionInfoEx *)b;
            if (len >= sizeof *x && x->level == 1) locked = x->flags == 0;
            WTSFreeMemory(b);
        }
        HANDLE t;
        if (!locked && WTSQueryUserToken(s[i].SessionId, &t)) { v.push_back({s[i].SessionId, tokenSid(t)}); CloseHandle(t); }
    }
    WTSFreeMemory(s); return v;
}
void startAgent(DWORD session) {
#ifndef TESTMODE
    auto i = agents.find(session);
    if (i != agents.end()) {
        if (WaitForSingleObject(i->second, 0) == WAIT_TIMEOUT) return;
        CloseHandle(i->second); agents.erase(i);
    }
    HANDLE t; if (!WTSQueryUserToken(session, &t)) return;
    LPVOID env = NULL; CreateEnvironmentBlock(&env, t, FALSE);
    STARTUPINFOW si = {}; si.cb = sizeof si; si.lpDesktop = (LPWSTR)L"winsta0\\default"; PROCESS_INFORMATION pi;
    std::wstring exe = selfPath(), cmd = L"\"" + exe + L"\" /agent";
    if (CreateProcessAsUserW(t, exe.c_str(), &cmd[0], NULL, NULL, FALSE, CREATE_UNICODE_ENVIRONMENT, env, NULL, &si, &pi)) { CloseHandle(pi.hThread); agents[session] = pi.hProcess; }
    if (env) DestroyEnvironmentBlock(env);
    CloseHandle(t);
#else
    (void)session;
#endif
}
void stopAgent(DWORD session) {
    auto i = agents.find(session); if (i == agents.end()) return;
    TerminateProcess(i->second, 0); CloseHandle(i->second); agents.erase(i);
}

// ── programy ──
std::string originalName(const std::wstring &path) {   // nazwa z metadanych pliku: zmiana nazwy .exe nie wystarczy, by obejść blokadę
    static std::map<std::wstring, std::string> cache;
    auto i = cache.find(path); if (i != cache.end()) return i->second;
    if (cache.size() > 2000) cache.clear();
    std::string r; DWORD z, n = GetFileVersionInfoSizeW(path.c_str(), &z);
    if (n && n < 1000000) {
        std::vector<BYTE> b(n); struct { WORD l, c; } *t; UINT len; wchar_t *v;
        if (GetFileVersionInfoW(path.c_str(), 0, n, b.data()) && VerQueryValueW(b.data(), L"\\VarFileInfo\\Translation", (void **)&t, &len) && len >= 4) {
            wchar_t q[80]; swprintf(q, 80, L"\\StringFileInfo\\%04x%04x\\OriginalFilename", t->l, t->c);
            if (VerQueryValueW(b.data(), q, (void **)&v, &len) && len) r = lower(utf8(v));
        }
    }
    return cache[path] = r;
}
std::wstring processPath(DWORD pid) {
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid); if (!h) return L"";
    wchar_t p[1024]; DWORD n = 1024; bool ok = QueryFullProcessImageNameW(h, 0, p, &n); CloseHandle(h);
    return ok ? std::wstring(p, n) : L"";
}
std::map<std::string, std::pair<std::string, int64_t>> closed;   // sid → ostatnio zamknięty program (dla okna dziecka)

void apps(const Session &s, Child &c, int secs) {
    if (c.rules.apps.empty() && !c.rules.ai) return;
    std::set<std::string> counted; HANDLE h = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (h == INVALID_HANDLE_VALUE) return;
    PROCESSENTRY32W e; e.dwSize = sizeof e;
    std::vector<std::pair<DWORD, const App *>> hits; std::vector<std::string> names;
    for (BOOL ok = Process32FirstW(h, &e); ok; ok = Process32NextW(h, &e)) {
        DWORD id; if (e.th32ProcessID < 8 || !ProcessIdToSessionId(e.th32ProcessID, &id) || id != s.id) continue;
        std::string exe = lower(utf8(e.szExeFile)), orig; std::wstring p = processPath(e.th32ProcessID);
        if (cleanExe(exe).empty()) continue;           // programów Windows nie ruszamy
        if (!p.empty()) orig = originalName(p);
        const App *a = appRule(c.rules, exe, orig); if (!a) continue;
        if (a->limit > 0 && a->limit < 1440 && counted.insert(a->exe).second) { c.state.running[a->exe] += secs; c.dirty = true; }
        if (!appBlocked(c.rules, c.state, exe, orig)) continue;
        HANDLE k = OpenProcess(PROCESS_TERMINATE, FALSE, e.th32ProcessID);
        if (k) { if (TerminateProcess(k, 1)) { closed[s.sid] = {exe, uptime()}; logLine("zamknięto " + exe); } CloseHandle(k); }
    }
    CloseHandle(h);
}

// ── strony: reguły DNS Windows (NRPT). Karty sieciowej nie zmieniamy. ──
const wchar_t *const NRPT = L"SYSTEM\\CurrentControlSet\\Services\\Dnscache\\Parameters\\DnsPolicyConfig\\";
const wchar_t *const RULE_LIST = L"{4a2f6c10-91d7-4b8e-a3c5-50414b455211}";   // zablokowane strony → 127.7.7.7
const wchar_t *const RULE_ALL = L"{4a2f6c10-91d7-4b8e-a3c5-50414b455212}";    // reszta → filtr dla dzieci
const wchar_t *const RULE_HOME = L"{4a2f6c10-91d7-4b8e-a3c5-50414b455213}";   // sieć domowa bez zmian
const wchar_t *const CHILD_DNS = L"86.54.11.12;86.54.11.212";                 // DNS4EU: ochrona + filtr dla dzieci

void nrpt(const wchar_t *id, const std::vector<std::wstring> &names, const std::wstring &servers) {
    std::wstring key = std::wstring(NRPT) + id; RegDeleteTreeW(HKEY_LOCAL_MACHINE, key.c_str()); RegDeleteKeyW(HKEY_LOCAL_MACHINE, key.c_str());
    if (names.empty()) return;
    HKEY k; if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, NULL, 0, KEY_WRITE, NULL, &k, NULL)) return;
    std::wstring m; for (auto &n : names) { m += n; m += L'\0'; } m += L'\0';
    DWORD version = 2, options = 8; const wchar_t *note = L"Paker Parental Control";
    RegSetValueExW(k, L"Name", 0, REG_MULTI_SZ, (BYTE *)m.data(), (DWORD)(m.size() * 2));
    RegSetValueExW(k, L"Version", 0, REG_DWORD, (BYTE *)&version, 4); RegSetValueExW(k, L"ConfigOptions", 0, REG_DWORD, (BYTE *)&options, 4);
    RegSetValueExW(k, L"GenericDNSServers", 0, REG_SZ, (BYTE *)servers.c_str(), (DWORD)(servers.size() + 1) * 2);
    RegSetValueExW(k, L"Comment", 0, REG_SZ, (BYTE *)note, (DWORD)(wcslen(note) + 1) * 2);
    RegCloseKey(k);
}
// Ochrona AI by Paker ma własną regułę „.” z filtrem oszustw. Gdy dziecko jest zalogowane, podmieniamy w niej tylko serwery
// na filtr dla dzieci (blokuje to samo i więcej), a potem przywracamy. Reguły ani nie tworzymy, ani nie usuwamy.
const wchar_t *const AI_RULE = L"{7d0c5f1e-3b52-4f0e-9c61-50414b455201}";
const wchar_t *const AI_DNS = L"86.54.11.1;86.54.11.201;9.9.9.9";            // jak w shared/site_guard.py
bool borrow(bool on) {                                // true = reguła Ochrony AI istnieje i jest w żądanym stanie
    std::wstring key = std::wstring(NRPT) + AI_RULE; wchar_t v[256] = L""; DWORD n = sizeof v;
    if (RegGetValueW(HKEY_LOCAL_MACHINE, key.c_str(), L"GenericDNSServers", RRF_RT_REG_SZ, NULL, v, &n)) return false;
    const wchar_t *from = on ? AI_DNS : CHILD_DNS, *to = on ? CHILD_DNS : AI_DNS;
    if (!wcscmp(v, to)) return true;
    return !wcscmp(v, from) && !RegSetKeyValueW(HKEY_LOCAL_MACHINE, key.c_str(), L"GenericDNSServers", REG_SZ, to, (DWORD)(wcslen(to) + 1) * 2);
}
bool foreignFilter() {                                // inny program (np. Ochrona AI by Paker albo VPN) kieruje już wszystkimi adresami
    HKEY k; std::wstring base(NRPT); base.pop_back(); bool found = false;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, base.c_str(), 0, KEY_READ, &k)) return false;
    wchar_t n[256]; DWORD len = 256;
    for (DWORD i = 0; !RegEnumKeyExW(k, i, n, &len, NULL, NULL, NULL, NULL); i++, len = 256) {
        if (!_wcsicmp(n, RULE_ALL) || !_wcsicmp(n, AI_RULE)) continue;
        wchar_t v[4096] = {}; DWORD s = sizeof v - 4;
        if (!RegGetValueW(k, n, L"Name", RRF_RT_REG_MULTI_SZ, NULL, v, &s)) for (wchar_t *p = v; *p; p += wcslen(p) + 1) if (!wcscmp(p, L".")) found = true;
    }
    RegCloseKey(k); return found;
}
// przeglądarki z własnym szyfrowanym DNS ominęłyby blokadę – wyłączamy go tylko tam, gdzie nikt nie ustawił własnej zasady
struct Policy { const wchar_t *key, *name; const wchar_t *text; };
const Policy POLICIES[] = {
    {L"SOFTWARE\\Policies\\Google\\Chrome", L"DnsOverHttpsMode", L"off"}, {L"SOFTWARE\\Policies\\Microsoft\\Edge", L"DnsOverHttpsMode", L"off"},
    {L"SOFTWARE\\Policies\\BraveSoftware\\Brave", L"DnsOverHttpsMode", L"off"}, {L"SOFTWARE\\Policies\\Mozilla\\Firefox\\DNSOverHTTPS", L"Enabled", NULL},
    {L"SOFTWARE\\Policies\\Mozilla\\Firefox\\DNSOverHTTPS", L"Locked", NULL}};
void policies(bool on) {
    std::string mine; readFile(L"policies.ini", mine); std::string now;
    for (int i = 0; i < 5; i++) {
        const Policy &p = POLICIES[i]; bool ours = mine.find('0' + i) != std::string::npos;
        if (on) {
            if (ours) { now += '0' + i; continue; }
            if (RegGetValueW(HKEY_LOCAL_MACHINE, p.key, p.name, RRF_RT_ANY, NULL, NULL, NULL) == ERROR_SUCCESS) continue;
            HKEY k; if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, p.key, 0, NULL, 0, KEY_WRITE, NULL, &k, NULL)) continue;
            DWORD v = i == 4; LONG e = p.text ? RegSetValueExW(k, p.name, 0, REG_SZ, (BYTE *)p.text, (DWORD)(wcslen(p.text) + 1) * 2) : RegSetValueExW(k, p.name, 0, REG_DWORD, (BYTE *)&v, 4);
            RegCloseKey(k); if (!e) now += '0' + i;
        } else if (ours) RegDeleteKeyValueW(HKEY_LOCAL_MACHINE, p.key, p.name);
    }
    if (now != mine) writeFile(L"policies.ini", now);
}
void flushDns() {
    HMODULE m = LoadLibraryExW(L"dnsapi.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32); if (!m) return;
    auto f = (BOOL(WINAPI *)())(void *)GetProcAddress(m, "DnsFlushResolverCache"); if (f) f();
    FreeLibrary(m);
}
std::string sitesNow = "?"; bool sinkReady = false, filterBusy = false;
void sites(const std::vector<Session> &active) {       // zasady dziecka obowiązują tylko, gdy ono jest zalogowane
    std::set<std::string> list; bool adult = false, any = false;
    for (auto &s : active) {
        auto c = children.find(s.sid); if (c == children.end() || !c->second.rules.on) continue;
        list.insert(c->second.rules.sites.begin(), c->second.rules.sites.end());
        if (c->second.rules.ai) list.insert(aiSites().begin(), aiSites().end());
        adult = adult || c->second.rules.adult;
    }
    for (auto &c : children) any = any || (c.second.rules.on && (c.second.rules.adult || c.second.rules.ai || !c.second.rules.sites.empty()));
    static int turn = 0; static bool shared = false;
    if (adult && turn++ % 30 == 0) { filterBusy = foreignFilter(); shared = !filterBusy && borrow(true); }
    if (!adult) { filterBusy = shared = false; turn = 0; }
    std::string want = std::string(any ? "p" : "-") + (adult && !filterBusy ? shared ? "s" : "a" : "-"); for (auto &x : list) want += "," + x;
    if (want == sitesNow) return;
    sitesNow = want;
    std::vector<std::wstring> names; for (auto &x : list) { names.push_back(wide("." + x)); names.push_back(wide(x)); }
    bool all = adult && !filterBusy && !shared;
    if (!shared) borrow(false);
    nrpt(RULE_LIST, names, L"127.7.7.7");
    nrpt(RULE_HOME, all ? std::vector<std::wstring>{L".local", L".lan", L".home", L".home.arpa", L".internal", L".localdomain", L".intranet", L".fritz.box"} : std::vector<std::wstring>{}, L"");
    nrpt(RULE_ALL, all ? std::vector<std::wstring>{L"."} : std::vector<std::wstring>{}, CHILD_DNS);
    policies(any); flushDns();
}
DWORD WINAPI sink(void *) {                            // odpowiada „nie ma takiej strony” na pytania o zablokowane adresy
    WSADATA w; if (WSAStartup(0x202, &w)) return 0;
    while (WaitForSingleObject(stopEvent, 0) == WAIT_TIMEOUT) {
        SOCKET s = socket(AF_INET, SOCK_DGRAM, 0); sockaddr_in a = {}; a.sin_family = AF_INET; a.sin_addr.s_addr = inet_addr("127.7.7.7");
#ifdef TESTMODE
        a.sin_port = htons(5399);
#else
        a.sin_port = htons(53);
#endif
        DWORD wait = 500; setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, (char *)&wait, sizeof wait);
        if (bind(s, (sockaddr *)&a, sizeof a)) { closesocket(s); sinkReady = false; WaitForSingleObject(stopEvent, 5000); continue; }
        sinkReady = true;
        while (WaitForSingleObject(stopEvent, 0) == WAIT_TIMEOUT) {
            unsigned char b[512]; sockaddr_in from; int fl = sizeof from, n = recvfrom(s, (char *)b, sizeof b, 0, (sockaddr *)&from, &fl);
            if (n < 17 || (b[2] & 0x80)) continue;
            int p = 12; while (p < n && b[p] && b[p] < 64) p += b[p] + 1;    // koniec nazwy
            if (p + 5 > n || b[p]) continue;
            b[2] = 0x81 | (b[2] & 0x78); b[3] = 0x83; b[4] = 0; b[5] = 1; memset(b + 6, 0, 6);
            sendto(s, (char *)b, p + 5, 0, (sockaddr *)&from, fl);
        }
        closesocket(s);
    }
    WSACleanup(); return 0;
}

// ── pętla ──
void tick(int secs) {
    std::lock_guard<std::mutex> g(lock);
    Local t = now(); auto active = sessions();
    static std::map<std::string, std::pair<bool, int64_t>> adminCache; std::set<std::string> seen;
    for (auto &s : active) {
        auto i = children.find(s.sid);
        if (i == children.end() || !i->second.rules.on) { stopAgent(s.id); continue; }
        Child &c = i->second; newDay(c.state, t); startAgent(s.id);
        if (judge(c.rules, c.state, t).allowed) {
            c.over = 0;
            if (seen.insert(s.sid).second) { c.state.used += secs; c.state.history[c.state.day].used = c.state.used; c.dirty = true; }
        } else {
            c.over += secs;
            if (c.over >= 15) {                        // 15 sekund na przeczytanie komunikatu, potem ekran logowania; programy zostają otwarte
                c.over = 0; logLine("koniec czasu – ekran logowania");
#ifndef TESTMODE
                WTSDisconnectSession(WTS_CURRENT_SERVER_HANDLE, s.id, FALSE);
#endif
            }
        }
        apps(s, c, secs);
    }
    sites(active);
    static int save = 0; if ((save += secs) >= 20) { save = 0; saveStates(false); }
}
DWORD WINAPI loop(void *) {
    ULONGLONG last = GetTickCount64(); int64_t rest = 0;
    while (WaitForSingleObject(stopEvent, 2000) == WAIT_TIMEOUT) {
        ULONGLONG n = GetTickCount64(); int64_t ms = (int64_t)(n - last) + rest; last = n;
        if (ms > 10000) ms = 2000;                     // uśpienie komputera nie zużywa czasu
        rest = ms % 1000; tick((int)(ms / 1000));
    }
    std::lock_guard<std::mutex> g(lock); saveStates(true);
    return 0;
}

// ── polecenia ──
struct Caller { std::string sid; bool admin = false; DWORD session = 0; };
Caller caller(HANDLE pipe) {
    Caller c; ULONG pid = 0;
    if (GetNamedPipeClientProcessId(pipe, &pid)) ProcessIdToSessionId(pid, &c.session);
    if (!ImpersonateNamedPipeClient(pipe)) return c;
    HANDLE t = NULL; bool ok = OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &t); RevertToSelf();
    if (!ok) return c;
    c.sid = tokenSid(t);
    BYTE sid[SECURITY_MAX_SID_SIZE]; DWORD n = sizeof sid; BOOL in = FALSE;
    if (CreateWellKnownSid(WinBuiltinAdministratorsSid, NULL, sid, &n) && CheckTokenMembership(t, sid, &in)) c.admin = in;
    CloseHandle(t); return c;
}
std::string verdictText(const Child &c, const Local &t) {
    Verdict v = judge(c.rules, c.state, t); const Day &d = c.rules.days[t.weekday];
    return std::to_string(c.rules.on) + "\n" + std::to_string(v.allowed) + "\n" + std::to_string(v.left) + "\n" + std::to_string(v.why) + "\n" +
           std::to_string(c.state.used) + "\n" + std::to_string(d.limit) + "\n" + std::to_string(d.from) + "\n" + std::to_string(d.to) + "\n" + std::to_string(c.state.locked);
}
std::string handle(const std::string &q, const Caller &who) {
    size_t nl = q.find('\n'); std::string cmd = q.substr(0, nl), rest = nl == std::string::npos ? "" : q.substr(nl + 1);
    if (cmd == "HELLO") { std::lock_guard<std::mutex> g(lock); return std::string("OK\n") + (pinHash.empty() ? "0" : "1") + "\n" + (who.admin ? "1" : "0") + "\n" + utf8(VERSION); }
    if (cmd == "STATUS") {                             // dziecko widzi tylko własny czas
        std::lock_guard<std::mutex> g(lock); auto i = children.find(who.sid); if (i == children.end()) return "OK\n0";
        auto x = closed.find(who.sid); bool fresh = x != closed.end() && uptime() - x->second.second < 6;
        return "OK\n" + verdictText(i->second, now()) + "\n" + (fresh ? x->second.first : "");
    }
    if (cmd == "FG") {                                 // program na wierzchu – do raportu
        int64_t pid; DWORD id; if (!number(rest, pid) || !ProcessIdToSessionId((DWORD)pid, &id) || id != who.session) return "ERR";
        std::wstring p = processPath((DWORD)pid); size_t c = p.find_last_of(L'\\'); if (c == std::wstring::npos) return "ERR";
        std::lock_guard<std::mutex> g(lock); auto i = children.find(who.sid);
        if (i == children.end() || !i->second.rules.on) return "ERR";
        static std::map<std::string, int64_t> last; int64_t t = uptime(), gap = t - last[who.sid]; last[who.sid] = t;
        auto &h = i->second.state.history[i->second.state.day].apps; std::string e = lower(utf8(p.substr(c + 1)));
        if (gap > 0 && gap <= 10 && (h.count(e) || h.size() < 200)) { h[e] += (int)gap; i->second.dirty = true; }
        return "OK";
    }
    // dalej tylko z PIN-em
    nl = rest.find('\n'); std::string pin = rest.substr(0, nl); rest = nl == std::string::npos ? "" : rest.substr(nl + 1);
    static std::mutex pinLock; std::lock_guard<std::mutex> one(pinLock);
    auto valid = [](const std::string &p) { return p.size() >= 4 && p.size() <= 64; };
    if (cmd == "SETPIN" && who.admin) {                // administrator może ustawić PIN od nowa – i tak mógłby odinstalować program
        if (!valid(rest)) return "ERR\nshort";
        unsigned char b[16]; if (BCryptGenRandom(NULL, b, 16, BCRYPT_USE_SYSTEM_PREFERRED_RNG)) return "ERR";
        std::string s = hex(b, 16), h = pinDigest(rest, s); if (h.empty()) return "ERR";
        std::lock_guard<std::mutex> g(lock); pinSalt = s; pinHash = h; guard.ok(); zoneRemember(); return saveMain() ? "OK" : "ERR";
    }
    { std::lock_guard<std::mutex> g(lock); if (pinHash.empty()) return "ERR\nnopin"; if (int w = guard.wait(uptime())) return "ERR\nwait\n" + std::to_string(w); }
    std::string got = pinDigest(pin, pinSalt); unsigned diff = got.size() != pinHash.size();
    for (size_t i = 0; i < got.size() && i < pinHash.size(); i++) diff |= (unsigned char)(got[i] ^ pinHash[i]);
    if (diff) { std::lock_guard<std::mutex> g(lock); guard.fail(uptime()); logLine("zły PIN"); return "ERR\npin"; }
    { std::lock_guard<std::mutex> g(lock); guard.ok(); }
    if (cmd == "AUTH") return "OK";
    if (cmd == "SETPIN") {
        if (!valid(rest)) return "ERR\nshort";
        std::string h = pinDigest(rest, pinSalt); if (h.empty()) return "ERR";
        std::lock_guard<std::mutex> g(lock); pinHash = h; return saveMain() ? "OK" : "ERR";
    }
    std::vector<User> all = users(); std::string r = "OK";
    if (cmd == "LIST") {
        std::lock_guard<std::mutex> g(lock);
        for (auto &u : all) { auto i = children.find(u.sid); r += "\n" + u.sid + "\t" + utf8(u.name) + "\t" + (u.admin ? "1" : "0") + "\t" + (i != children.end() && i->second.rules.on ? "1" : "0"); }
        return r;
    }
    nl = rest.find('\n'); std::string sid = rest.substr(0, nl); rest = nl == std::string::npos ? "" : rest.substr(nl + 1);
    const User *u = nullptr; for (auto &x : all) if (x.sid == sid) u = &x;
    if (!u) return "ERR\nuser";
    std::lock_guard<std::mutex> g(lock); auto i = children.find(sid); Local t = now();
    if (cmd == "GET") return "OK\n" + rulesText(i == children.end() ? Rules() : i->second.rules);
    if (cmd == "SET") {
        Rules n; if (!parseRules(rest, n)) return "ERR\ndata";
        if (n.on && u->admin) return "ERR\nadmin";
        Child &c = children[sid]; Rules old = c.rules; c.rules = n; newDay(c.state, t);
        if (!saveRules(sid)) { c.rules = old; return "ERR\nsave"; }
        zoneRemember(); saveMain(); saveStates(true); return "OK";
    }
    if (cmd == "INFO") { if (i == children.end()) return "OK\n0"; newDay(i->second.state, t); return "OK\n" + verdictText(i->second, t) + "\n" + (filterBusy ? "1" : "0"); }
    if (cmd == "REPORT") {
        if (i != children.end()) for (auto &h : i->second.state.history) {
            r += "\nday\t" + h.first + "\t" + std::to_string(h.second.used);
            for (auto &a : h.second.apps) r += "\napp\t" + a.first + "\t" + std::to_string(a.second);
        }
        return r;
    }
    if (i == children.end()) return "ERR\nuser";
    if (cmd == "ADD") { int64_t m; if (!number(rest, m) || m < -600 || m > 600) return "ERR"; newDay(i->second.state, t); addMinutes(i->second.rules, i->second.state, t, (int)m); saveStates(true); return "OK"; }
    if (cmd == "LOCK") { i->second.state.locked = rest == "1"; saveStates(true); return "OK"; }
    return "ERR";
}

// ── potok ──
bool waitIo(HANDLE p, OVERLAPPED &o, BOOL now, DWORD ms, DWORD &n) {
    if (!now && GetLastError() == ERROR_IO_PENDING) {
        HANDLE h[2] = {o.hEvent, stopEvent};
        if (WaitForMultipleObjects(2, h, FALSE, ms) != WAIT_OBJECT_0) { CancelIo(p); GetOverlappedResult(p, &o, &n, TRUE); return false; }
    } else if (!now && GetLastError() != ERROR_PIPE_CONNECTED && GetLastError() != ERROR_MORE_DATA) return false;
    if (!now && GetLastError() == ERROR_PIPE_CONNECTED) return true;
    return GetOverlappedResult(p, &o, &n, FALSE) || GetLastError() == ERROR_MORE_DATA;
}
DWORD WINAPI pipeThread(void *first) {
    // zwykły użytkownik: odczyt i zapis, bez prawa tworzenia własnego końca potoku (0x4) i zmiany uprawnień
    PSECURITY_DESCRIPTOR sd; ConvertStringSecurityDescriptorToSecurityDescriptorW(L"D:P(A;;FA;;;SY)(A;;FA;;;BA)(A;;0x12018b;;;IU)", SDDL_REVISION_1, &sd, NULL);
    SECURITY_ATTRIBUTES sa = {sizeof sa, sd, FALSE};
    HANDLE p = CreateNamedPipeW(PIPE_NAME, PIPE_ACCESS_DUPLEX | FILE_FLAG_OVERLAPPED | (first ? FILE_FLAG_FIRST_PIPE_INSTANCE : 0),
                                PIPE_TYPE_MESSAGE | PIPE_READMODE_MESSAGE | PIPE_WAIT | PIPE_REJECT_REMOTE_CLIENTS, 4, 65536, 65536, 0, &sa);
    LocalFree(sd);
    if (p == INVALID_HANDLE_VALUE) { logLine("potok: błąd " + std::to_string(GetLastError())); return 1; }
    HANDLE ev = CreateEventW(NULL, TRUE, FALSE, NULL);
    while (WaitForSingleObject(stopEvent, 0) == WAIT_TIMEOUT) {
        OVERLAPPED o = {}; o.hEvent = ev; DWORD n = 0; ResetEvent(ev);
        if (waitIo(p, o, ConnectNamedPipe(p, &o), INFINITE, n)) {
            std::string q; char b[8192]; bool ok = false;
            while (q.size() < 200000) {
                OVERLAPPED r = {}; r.hEvent = ev; ResetEvent(ev); n = 0;
                BOOL done = ReadFile(p, b, sizeof b, NULL, &r); bool got = waitIo(p, r, done, 3000, n); bool more = got && r.Internal == 0x80000005; // STATUS_BUFFER_OVERFLOW
                if (!got) break;
                q.append(b, n); if (!more) { ok = true; break; }
            }
            if (ok) {
                std::string a = handle(q, caller(p)); OVERLAPPED w = {}; w.hEvent = ev; ResetEvent(ev);
                waitIo(p, w, WriteFile(p, a.data(), (DWORD)a.size(), NULL, &w), 3000, n);
                OVERLAPPED r = {}; r.hEvent = ev; ResetEvent(ev); waitIo(p, r, ReadFile(p, b, 1, NULL, &r), 1000, n);  // klient odebrał i się rozłączył
            }
        }
        DisconnectNamedPipe(p);
    }
    CloseHandle(ev); CloseHandle(p); return 0;
}

int work() {
    if (!prepareDir()) return 1;
    load(); logLine("start " + utf8(VERSION));
    std::vector<HANDLE> t = {CreateThread(NULL, 0, pipeThread, (void *)1, 0, NULL)}; Sleep(200);
    for (int i = 0; i < 3; i++) t.push_back(CreateThread(NULL, 0, pipeThread, NULL, 0, NULL));
    t.push_back(CreateThread(NULL, 0, loop, NULL, 0, NULL)); t.push_back(CreateThread(NULL, 0, sink, NULL, 0, NULL));
    WaitForMultipleObjects((DWORD)t.size(), t.data(), TRUE, INFINITE);
    for (auto &a : agents) TerminateProcess(a.second, 0);
    return 0;
}
void report(DWORD state, DWORD wait = 0) {
    SERVICE_STATUS s = {SERVICE_WIN32_OWN_PROCESS, state, state == SERVICE_RUNNING ? (DWORD)(SERVICE_ACCEPT_STOP | SERVICE_ACCEPT_SHUTDOWN) : 0, 0, 0, 0, wait};
    SetServiceStatus(statusHandle, &s);
}
DWORD WINAPI control(DWORD c, DWORD, void *, void *) {
    if (c == SERVICE_CONTROL_STOP || c == SERVICE_CONTROL_SHUTDOWN) { report(SERVICE_STOP_PENDING, 8000); SetEvent(stopEvent); return NO_ERROR; }
    return c == SERVICE_CONTROL_INTERROGATE ? NO_ERROR : ERROR_CALL_NOT_IMPLEMENTED;
}
void WINAPI entry(DWORD, LPWSTR *) {
    statusHandle = RegisterServiceCtrlHandlerExW(SERVICE_NAME, control, NULL);
    report(SERVICE_RUNNING); int e = work();
    SERVICE_STATUS s = {SERVICE_WIN32_OWN_PROCESS, SERVICE_STOPPED, 0, (DWORD)(e ? ERROR_SERVICE_SPECIFIC_ERROR : 0), (DWORD)e, 0, 0}; SetServiceStatus(statusHandle, &s);
}
bool stopService(SC_HANDLE s) {
    SERVICE_STATUS st; ControlService(s, SERVICE_CONTROL_STOP, &st);
    for (int i = 0; i < 60; i++) { if (!QueryServiceStatus(s, &st) || st.dwCurrentState == SERVICE_STOPPED) return true; Sleep(250); }
    return false;
}
}

int serviceMain() {
    stopEvent = CreateEventW(NULL, TRUE, FALSE, NULL);
#ifdef TESTMODE
    return work();
#else
    SERVICE_TABLE_ENTRYW t[] = {{(LPWSTR)SERVICE_NAME, entry}, {NULL, NULL}};
    return StartServiceCtrlDispatcherW(t) ? 0 : (int)GetLastError();
#endif
}

int installService() {
    SC_HANDLE m = OpenSCManagerW(NULL, NULL, SC_MANAGER_CREATE_SERVICE | SC_MANAGER_CONNECT); if (!m) return 1;
    std::wstring cmd = L"\"" + selfPath() + L"\" /service";
    SC_HANDLE s = OpenServiceW(m, SERVICE_NAME, SERVICE_ALL_ACCESS);
    if (s) { stopService(s); ChangeServiceConfigW(s, SERVICE_NO_CHANGE, SERVICE_AUTO_START, SERVICE_NO_CHANGE, cmd.c_str(), NULL, NULL, NULL, NULL, NULL, NULL); }
    else s = CreateServiceW(m, SERVICE_NAME, L"Paker Parental Control", SERVICE_ALL_ACCESS, SERVICE_WIN32_OWN_PROCESS, SERVICE_AUTO_START, SERVICE_ERROR_NORMAL, cmd.c_str(), NULL, NULL, NULL, NULL, NULL);
    if (!s) { CloseServiceHandle(m); return 2; }
    SERVICE_DESCRIPTIONW d = {(LPWSTR)TR("Pilnuje czasu, programów i stron ustawionych przez rodzica.", "Enforces the time, app and website rules set by the parent.")};
    ChangeServiceConfig2W(s, SERVICE_CONFIG_DESCRIPTION, &d);
    SC_ACTION again[3] = {{SC_ACTION_RESTART, 1000}, {SC_ACTION_RESTART, 5000}, {SC_ACTION_RESTART, 30000}};
    SERVICE_FAILURE_ACTIONSW f = {}; f.dwResetPeriod = 86400; f.cActions = 3; f.lpsaActions = again;
    ChangeServiceConfig2W(s, SERVICE_CONFIG_FAILURE_ACTIONS, &f);
    bool ok = StartServiceW(s, 0, NULL) || GetLastError() == ERROR_SERVICE_ALREADY_RUNNING;
    CloseServiceHandle(s); CloseServiceHandle(m); return ok ? 0 : 3;
}
int uninstallService() {                               // cofa wszystko, co program zmienił w Windows
    SC_HANDLE m = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT), s = m ? OpenServiceW(m, SERVICE_NAME, SERVICE_ALL_ACCESS) : NULL;
    if (s) { stopService(s); DeleteService(s); CloseServiceHandle(s); }
    if (m) CloseServiceHandle(m);
    for (auto r : {RULE_LIST, RULE_ALL, RULE_HOME}) nrpt(r, {}, L"");
    borrow(false); policies(false); flushDns();
    return 0;
}
