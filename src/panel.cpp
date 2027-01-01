// Panel rodzica: czyste Win32, jedna kolumna z zakładkami po lewej.
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <dwmapi.h>
#include <uxtheme.h>
#include <algorithm>
#include "ad.h"
#include "core.h"
#include "ipc.h"
#include "paker-wersja.h"

namespace {
enum { P_TODAY, P_TIME, P_APPS, P_SITES, P_REPORT, P_SETTINGS, P_LOGIN, P_COUNT };
enum { B_NAV = 100, C_USER = 120, B_SAVE, B_AD, B_ADD15, B_ADD30, B_ADD60, B_SUB15, B_LOCK, K_ON, B_COPY, C_DAY = 140, C_APP = 170, C_APPLIM, B_APPADD, B_APPDEL,
       B_BROWSE, L_APPS, K_ADULT, K_AI, E_SITES, C_DATE, L_REPORT, E_OLD, E_NEW, E_NEW2, B_PIN, B_FEEDBACK, B_SITE, E_LOGIN, E_LOGIN2, B_LOGIN, B_ACCOUNT, C_THEME, C_LANG, M_AD = WM_APP + 1 };
const COLORREF ORANGE = RGB(249, 115, 22), NAVY = RGB(20, 27, 42);
COLORREF BG, INK, DIM, RED, GREEN, CARD, LINE, TRACK, FIELD; bool dark = false;

HINSTANCE inst; HWND wnd, combo; HFONT font, bold, head, huge; HBRUSH bg, white, field; int dpi = 96, page = P_LOGIN;
std::vector<HWND> pages[P_COUNT]; std::string pin; bool pinOnly = false, firstPin = false, dirty = false, filling = false, offline = false;
struct Account { std::string sid; std::wstring name; bool admin, on; };
std::vector<Account> accounts; int sel = -1; Rules rules; std::vector<std::string> info; std::map<std::string, Report> history; std::wstring message; bool messageBad = false;
HWND appList, appCombo, appLimit, siteEdit, dateCombo, reportList, days[7][3];
int S(int v) { return MulDiv(v, dpi, 96); }

const wchar_t *const CODES[] = {L"pl", L"en", L"de", L"fr", L"es", L"it", L"pt", L"nl", L"cs", L"sk", L"uk", L"ru", L"tr", L"zh"};
struct Game { const wchar_t *name, *exe; };
const Game GAMES[] = {{L"Fortnite", L"FortniteClient-Win64-Shipping.exe"}, {L"Roblox", L"RobloxPlayerBeta.exe"}, {L"Minecraft", L"Minecraft.Windows.exe"}, {L"Minecraft (Java)", L"javaw.exe"},
    {L"Counter-Strike 2", L"cs2.exe"}, {L"League of Legends", L"League of Legends.exe"}, {L"Valorant", L"VALORANT-Win64-Shipping.exe"}, {L"GTA V", L"GTA5.exe"},
    {L"Steam", L"steam.exe"}, {L"Epic Games", L"EpicGamesLauncher.exe"}, {L"Discord", L"Discord.exe"}, {L"TikTok", L"TikTok.exe"}};

// motyw: „Jak w systemie”, jasny albo ciemny
void pickTheme() {
    std::wstring t = setting(L"Theme"); DWORD light = 1, n = 4;
    RegGetValueW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize", L"AppsUseLightTheme", RRF_RT_REG_DWORD, NULL, &light, &n);
    dark = t == L"dark" || (t != L"light" && !light);
    BG = dark ? RGB(11, 16, 27) : RGB(246, 247, 250); CARD = dark ? RGB(20, 27, 42) : RGB(255, 255, 255); FIELD = dark ? RGB(31, 40, 58) : RGB(255, 255, 255); LINE = dark ? RGB(38, 49, 71) : RGB(225, 230, 238); TRACK = dark ? RGB(38, 49, 71) : RGB(225, 230, 238);
    INK = dark ? RGB(243, 246, 251) : RGB(16, 24, 40); DIM = dark ? RGB(179, 191, 211) : RGB(75, 88, 112); RED = dark ? RGB(255, 120, 120) : RGB(190, 45, 45); GREEN = dark ? RGB(96, 208, 140) : RGB(22, 130, 70);
    for (HBRUSH *b : {&bg, &white, &field}) if (*b) DeleteObject(*b);
    bg = CreateSolidBrush(BG); white = CreateSolidBrush(CARD); field = CreateSolidBrush(FIELD);
}
LRESULT CALLBACK listProc(HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {   // nagłówek listy w ciemnym motywie: jasny napis
    if (m == WM_NOTIFY && dark && ((NMHDR *)l)->code == NM_CUSTOMDRAW) {
        auto *c = (NMCUSTOMDRAW *)l; if (c->dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
        if (c->dwDrawStage == CDDS_ITEMPREPAINT) { SetTextColor(c->hdc, INK); return CDRF_DODEFAULT; }
    }
    return DefSubclassProc(h, m, w, l);
}
void dress(HWND c) {
    wchar_t k[32]; GetClassNameW(c, k, 32); LONG st = GetWindowLongW(c, GWL_STYLE); bool btn = !lstrcmpiW(k, L"BUTTON"); int type = st & BS_TYPEMASK;
    if (btn && type == BS_OWNERDRAW) return;
    if (btn && type == BS_AUTOCHECKBOX) { SetWindowTheme(c, dark ? L"" : NULL, dark ? L"" : NULL); return; }   // bez motywu Windows napis przyjmuje nasz kolor
    SetWindowTheme(c, dark ? (!lstrcmpiW(k, L"COMBOBOX") || (!lstrcmpiW(k, L"EDIT") && !(st & ES_MULTILINE)) ? L"DarkMode_CFD" : L"DarkMode_Explorer") : !lstrcmpiW(k, WC_LISTVIEWW) ? L"Explorer" : NULL, NULL);
    if (!lstrcmpiW(k, WC_LISTVIEWW)) {
        ListView_SetBkColor(c, FIELD); ListView_SetTextBkColor(c, FIELD); ListView_SetTextColor(c, INK);
        if (HWND h = ListView_GetHeader(c)) SetWindowTheme(h, dark ? L"DarkMode_ItemsView" : NULL, NULL);
    }
}
void titleBar() { BOOL d = dark; DwmSetWindowAttribute(wnd, 20, &d, sizeof d); }
void applyTheme() {
    pickTheme(); titleBar();
    for (HWND c = GetWindow(wnd, GW_CHILD); c; c = GetWindow(c, GW_HWNDNEXT)) dress(c);
    RedrawWindow(wnd, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

HWND add(int p, const wchar_t *cls, const std::wstring &text, DWORD style, int x, int y, int w, int h, int id, DWORD ex = 0) {
    HWND c = CreateWindowExW(ex, cls, text.c_str(), WS_CHILD | style, S(x), S(y), S(w), S(h), wnd, (HMENU)(INT_PTR)id, inst, NULL);
    SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE); dress(c); if (p >= 0) pages[p].push_back(c); else ShowWindow(c, SW_SHOW); return c;
}
HWND item(int id) { return GetDlgItem(wnd, id); }
std::wstring textOf(HWND h) { int n = GetWindowTextLengthW(h); std::wstring s(n + 1, 0); GetWindowTextW(h, &s[0], n + 1); s.resize(n); return s; }
std::wstring span(int s) { int m = s / 60; wchar_t b[64]; if (m >= 60) swprintf(b, 64, L"%d h %02d min", m / 60, m % 60); else swprintf(b, 64, L"%d min", m); return b; }
std::wstring clock(int m) { wchar_t b[16]; swprintf(b, 16, L"%d:%02d", m / 60, m % 60); return b; }
int box(const std::wstring &t, UINT f) { return MessageBoxW(wnd, t.c_str(), TR("Kontrola rodzicielska by Paker", "Parental Control by Paker"), f); }
void say(const std::wstring &t, bool bad = false) { message = t; messageBad = bad; InvalidateRect(wnd, NULL, TRUE); SetTimer(wnd, 2, 5000, NULL); }

const wchar_t *dayName(int i) {
    static const wchar_t *P[] = {L"Poniedziałek", L"Wtorek", L"Środa", L"Czwartek", L"Piątek", L"Sobota", L"Niedziela"}, *E[] = {L"Monday", L"Tuesday", L"Wednesday", L"Thursday", L"Friday", L"Saturday", L"Sunday"};
    return tr(P[i], E[i]);
}
std::wstring problem(const std::string &a) {
    auto p = split(a, '\n'); std::string c = p.size() > 1 ? p[1] : "";
    if (c == "pin") return TR("Zły PIN.", "Wrong PIN.");
    if (c == "wait") return TR("Za dużo prób. Spróbuj ponownie za ", "Too many attempts. Try again in ") + (p.size() > 2 ? wide(p[2]) : L"60") + L" s.";
    if (c == "short") return TR("PIN musi mieć co najmniej 4 znaki.", "The PIN must have at least 4 characters.");
    if (c == "admin") return TR("To konto administratora. Dziecko mogłoby wyłączyć program, dlatego pilnujemy tylko zwykłych kont.", "This is an administrator account. The child could turn the program off, so only standard accounts can be managed.");
    return TR("Nie udało się wykonać polecenia.", "The command failed.");
}
bool call(const std::string &cmd, const std::string &data, std::string &body, bool quiet = false) {
    std::string a; bool ok = ask(cmd + "\n" + pin + "\n" + data, a);
    if (ok != !offline) { offline = !ok; InvalidateRect(wnd, NULL, TRUE); }
    if (ok && a.compare(0, 2, "OK") == 0) { body = a.size() > 3 ? a.substr(3) : ""; return true; }
    if (!quiet) say(ok ? problem(a) : TR("Usługa programu nie odpowiada. Uruchom ponownie komputer.", "The program's service is not responding. Restart the computer."), true);
    return false;
}
std::string sid() { return sel >= 0 && sel < (int)accounts.size() ? accounts[sel].sid : ""; }

void showPage(int p) {
    for (int i = 0; i < P_COUNT; i++) for (HWND h : pages[i]) ShowWindow(h, i == p ? SW_SHOW : SW_HIDE);
    if (p != page) message.clear();
    page = p; bool in = p != P_LOGIN;
    for (int i = 0; i < 6; i++) { ShowWindow(item(B_NAV + i), in ? SW_SHOW : SW_HIDE); InvalidateRect(item(B_NAV + i), NULL, TRUE); }
    ShowWindow(combo, in ? SW_SHOW : SW_HIDE); ShowWindow(item(B_SAVE), p == P_TIME || p == P_APPS || p == P_SITES ? SW_SHOW : SW_HIDE);
    InvalidateRect(wnd, NULL, TRUE);
}

int num(size_t i) { int64_t v; return i < info.size() && number(info[i], v) ? (int)v : 0; }
void refresh() {
    std::string b; if (sid().empty() || pin.empty()) return;
    std::vector<std::string> old = info; if (call("INFO", sid(), b, true)) info = split(b, '\n');
    bool on = num(0) == 1; for (int id : {B_ADD15, B_ADD30, B_ADD60, B_SUB15, B_LOCK}) EnableWindow(item(id), on);
    std::wstring t = num(8) ? TR("Odblokuj", "Unlock") : TR("Zablokuj teraz", "Lock now"); if (textOf(item(B_LOCK)) != t) SetWindowTextW(item(B_LOCK), t.c_str());
    if (old != info && page == P_TODAY) InvalidateRect(wnd, NULL, TRUE);
}
std::wstring limitName(int l) { return l == 0 ? TR("Zablokowany", "Blocked") : span(l * 60) + TR(" dziennie", " a day"); }
void fillApps() {
    ListView_DeleteAllItems(appList);
    for (size_t i = 0; i < rules.apps.size(); i++) {
        std::wstring n = wide(rules.apps[i].exe), l = limitName(rules.apps[i].limit);
        for (auto &g : GAMES) if (!_wcsicmp(g.exe, n.c_str())) n = std::wstring(g.name) + L"  (" + g.exe + L")";
        LVITEMW it = {}; it.mask = LVIF_TEXT; it.iItem = (int)i; it.pszText = &n[0]; ListView_InsertItem(appList, &it); ListView_SetItemText(appList, (int)i, 1, &l[0]);
    }
}
const int LIMITS[] = {0, 30, 60, 90, 120, 150, 180, 240, 300, 360, 480, 600, 1440};
int nearest(int l) { int b = 0; for (int i = 0; i < 13; i++) if (abs(LIMITS[i] - l) < abs(LIMITS[b] - l)) b = i; return b; }
void enableDays() { bool on = SendMessageW(item(K_ON), BM_GETCHECK, 0, 0) == BST_CHECKED; for (auto &d : days) for (HWND h : d) EnableWindow(h, on); EnableWindow(item(B_COPY), on); }
void fillReport() {
    ListView_DeleteAllItems(reportList); int i = (int)SendMessageW(dateCombo, CB_GETCURSEL, 0, 0); if (i < 0 || i >= (int)history.size()) return;
    auto h = history.rbegin(); std::advance(h, i);
    std::vector<std::pair<int, std::string>> v; for (auto &a : h->second.apps) if (a.second >= 60) v.push_back({-a.second, a.first});
    std::sort(v.begin(), v.end());
    for (size_t k = 0; k < v.size(); k++) {
        std::wstring n = wide(v[k].second), t = span(-v[k].first);
        for (auto &g : GAMES) if (!_wcsicmp(g.exe, n.c_str())) n = std::wstring(g.name) + L"  (" + g.exe + L")";
        LVITEMW it = {}; it.mask = LVIF_TEXT; it.iItem = (int)k; it.pszText = &n[0]; ListView_InsertItem(reportList, &it); ListView_SetItemText(reportList, (int)k, 1, &t[0]);
    }
    InvalidateRect(wnd, NULL, TRUE);
}
void loadReport() {
    std::string b; history.clear(); if (!call("REPORT", sid(), b)) return;
    std::string day; for (auto &l : split(b, '\n')) {
        auto p = split(l, '\t'); int64_t n; if (p.size() != 3 || !number(p[2], n)) continue;
        if (p[0] == "day") history[day = p[1]].used = (int)n; else if (!day.empty()) history[day].apps[p[1]] = (int)n;
    }
    SendMessageW(dateCombo, CB_RESETCONTENT, 0, 0);
    for (auto h = history.rbegin(); h != history.rend(); ++h) SendMessageW(dateCombo, CB_ADDSTRING, 0, (LPARAM)(wide(h->first) + L"   –   " + span(h->second.used)).c_str());
    SendMessageW(dateCombo, CB_SETCURSEL, 0, 0); fillReport();
}
void loadUser() {
    std::string b; rules = Rules(); if (sid().empty()) return;
    if (call("GET", sid(), b)) parseRules(b, rules);
    if (!rules.on && rulesText(rules) == rulesText(Rules()))              // rozsądny punkt wyjścia dla nowego konta
        for (int i = 0; i < 7; i++) rules.days[i] = i < 5 ? Day{8 * 60, 20 * 60, 120} : Day{8 * 60, 21 * 60, 180};
    filling = true;
    SendMessageW(item(K_ON), BM_SETCHECK, rules.on ? BST_CHECKED : BST_UNCHECKED, 0); SendMessageW(item(K_ADULT), BM_SETCHECK, rules.adult, 0); SendMessageW(item(K_AI), BM_SETCHECK, rules.ai, 0);
    for (int i = 0; i < 7; i++) { SendMessageW(days[i][0], CB_SETCURSEL, rules.days[i].from / 30, 0); SendMessageW(days[i][1], CB_SETCURSEL, rules.days[i].to / 30, 0); SendMessageW(days[i][2], CB_SETCURSEL, nearest(rules.days[i].limit), 0); }
    std::wstring t; for (auto &s : rules.sites) t += wide(s) + L"\r\n"; SetWindowTextW(siteEdit, t.c_str());
    fillApps(); enableDays(); filling = false; dirty = false; info.clear(); refresh(); if (page == P_REPORT) loadReport(); InvalidateRect(wnd, NULL, TRUE);
}
bool collect(Rules &r) {
    r = rules; r.on = SendMessageW(item(K_ON), BM_GETCHECK, 0, 0) == BST_CHECKED; r.adult = SendMessageW(item(K_ADULT), BM_GETCHECK, 0, 0) == BST_CHECKED; r.ai = SendMessageW(item(K_AI), BM_GETCHECK, 0, 0) == BST_CHECKED;
    for (int i = 0; i < 7; i++) {
        r.days[i] = {(int)SendMessageW(days[i][0], CB_GETCURSEL, 0, 0) * 30, (int)SendMessageW(days[i][1], CB_GETCURSEL, 0, 0) * 30, LIMITS[SendMessageW(days[i][2], CB_GETCURSEL, 0, 0)]};
        if (r.days[i].to <= r.days[i].from) { box(std::wstring(TR("Godzina „do” musi być późniejsza niż „od”: ", "The end time must be later than the start: ")) + (dayName(i)) + L".", MB_ICONINFORMATION); return false; }
    }
    r.sites.clear(); std::wstring bad;
    std::string t = utf8(textOf(siteEdit)); for (char &c : t) if (c == ',' || c == ';' || c == ' ' || c == '\r') c = '\n';
    for (auto &l : split(t, '\n')) { if (l.empty()) continue; std::string s = cleanSite(l); if (s.empty()) bad += L"\n" + wide(l); else r.sites.push_back(s); }
    if (!bad.empty()) { box(std::wstring(TR("Popraw adresy stron:", "Please correct these addresses:")) + bad, MB_ICONINFORMATION); return false; }
    normalize(r); return true;
}
bool save() {
    Rules r; std::string b; if (sid().empty() || !collect(r)) return false;
    if (r.on && accounts[sel].admin) { box(problem("ERR\nadmin") + L"\n\n" + TR("Utwórz dziecku osobne zwykłe konto w Windows.", "Create a separate standard Windows account for the child."), MB_ICONINFORMATION); return false; }
    if (!r.on && (r.adult || r.ai || !r.sites.empty() || !r.apps.empty()) && !rules.on &&
        box(TR("Pilnowanie tego konta jest wyłączone, więc blokady nie zadziałają.\n\nWłączyć je teraz?", "This account is not managed, so the blocks will not work.\n\nTurn it on now?"), MB_YESNO | MB_ICONQUESTION) == IDYES) {
        if (accounts[sel].admin) { box(problem("ERR\nadmin"), MB_ICONINFORMATION); return false; }
        r.on = true;
    }
    if (!call("SET", sid() + "\n" + rulesText(r), b)) return false;
    accounts[sel].on = r.on; loadUser(); say(TR("Zapisano. Działa od razu.", "Saved. In effect now.")); return true;
}
void leave() { if (dirty && box(TR("Zapisać zmiany?", "Save changes?"), MB_YESNO | MB_ICONQUESTION) == IDYES) save(); if (dirty) loadUser(); }

void login() {
    std::wstring a = textOf(item(E_LOGIN)); std::string b;
    if (firstPin) {
        if (a.size() < 4) { say(problem("ERR\nshort"), true); return; }
        if (a != textOf(item(E_LOGIN2))) { say(TR("PIN-y się różnią.", "The PINs do not match."), true); return; }
        pin.clear(); if (!call("SETPIN", utf8(a), b)) return;
        if (pinOnly) { DestroyWindow(wnd); return; }
    }
    pin = utf8(a); if (pin.empty()) return;
    if (!call("LIST", "", b)) { pin.clear(); SetWindowTextW(item(E_LOGIN), L""); SetFocus(item(E_LOGIN)); return; }
    SetWindowTextW(item(E_LOGIN), L""); SetWindowTextW(item(E_LOGIN2), L""); accounts.clear(); SendMessageW(combo, CB_RESETCONTENT, 0, 0); int first = -1, usual = -1;
    for (auto &l : split(b, '\n')) {
        auto p = split(l, '\t'); if (p.size() != 4) continue;
        accounts.push_back({p[0], wide(p[1]), p[2] == "1", p[3] == "1"}); int i = (int)accounts.size() - 1;
        SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)(accounts[i].name + (accounts[i].admin ? TR("  – administrator", "  – administrator") : L"")).c_str());
        if (accounts[i].on && first < 0) first = i;
        if (!accounts[i].admin && usual < 0) usual = i;
    }
    sel = first >= 0 ? first : usual >= 0 ? usual : accounts.empty() ? -1 : 0; SendMessageW(combo, CB_SETCURSEL, sel, 0);
    message.clear(); loadUser(); showPage(first >= 0 ? P_TODAY : P_TIME); SetTimer(wnd, 1, 3000, NULL);
}
void addApp(std::wstring name) {
    for (auto &g : GAMES) if (name == g.name) name = g.exe;
    std::string e = cleanExe(utf8(name)); static const int L[] = {0, 15, 30, 60, 90, 120, 180};
    if (e.empty()) { say(TR("Tego programu nie można zablokować.", "This program cannot be blocked."), true); return; }
    int l = L[SendMessageW(appLimit, CB_GETCURSEL, 0, 0)]; bool found = false;
    for (auto &a : rules.apps) if (a.exe == e) { a.limit = l; found = true; }
    if (!found) rules.apps.push_back({e, l});
    dirty = true; fillApps(); SetWindowTextW(appCombo, L"");
}
void browse() {
    wchar_t f[1024] = L""; OPENFILENAMEW o = {}; o.lStructSize = sizeof o; o.hwndOwner = wnd; o.lpstrFile = f; o.nMaxFile = 1024; o.lpstrFilter = L"*.exe\0*.exe\0"; o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR;
    if (GetOpenFileNameW(&o)) { std::wstring s = f; SetWindowTextW(appCombo, s.substr(s.find_last_of(L'\\') + 1).c_str()); }
}

void text(HDC dc, HFONT f, COLORREF c, const std::wstring &t, int x, int y, int w, int h, UINT flags = DT_WORDBREAK) {
    RECT r = {S(x), S(y), S(x + w), S(y + h)}; SelectObject(dc, f); SetTextColor(dc, c); DrawTextW(dc, t.c_str(), -1, &r, flags | DT_NOPREFIX);
}
void card(HDC dc, int x, int y, int w, int h) {
    HPEN p = CreatePen(PS_SOLID, 1, LINE); HGDIOBJ a = SelectObject(dc, p), b = SelectObject(dc, white);
    RoundRect(dc, S(x), S(y), S(x + w), S(y + h), S(14), S(14)); SelectObject(dc, a); SelectObject(dc, b); DeleteObject(p);
}
void paint(HDC dc) {
    RECT r; GetClientRect(wnd, &r); FillRect(dc, &r, bg); SetBkMode(dc, TRANSPARENT);
    if (page == P_LOGIN) {
        card(dc, 230, 90, 400, firstPin ? 330 : 260);
        text(dc, head, INK, firstPin ? TR("Ustaw PIN rodzica", "Set the parent PIN") : TR("Podaj PIN rodzica", "Enter the parent PIN"), 260, 112, 340, 36, DT_SINGLELINE);
        text(dc, font, DIM, firstPin ? TR("Co najmniej 4 znaki. Dziecko nie powinno go znać.", "At least 4 characters. Keep it from the child.") : TR("Panel jest tylko dla rodzica.", "This panel is for the parent only."), 260, 150, 340, 40);
        if (firstPin) text(dc, font, DIM, TR("Powtórz PIN", "Repeat the PIN"), 260, 244, 340, 22, DT_SINGLELINE);
        if (!message.empty()) text(dc, font, messageBad ? RED : GREEN, message, 260, firstPin ? 368 : 300, 340, 44);
        return;
    }
    RECT nav = {0, 0, S(190), r.bottom}; HBRUSH n = CreateSolidBrush(NAVY); FillRect(dc, &nav, n); DeleteObject(n);
    std::wstring brand = TR("Kontrola rodzicielska", "Parental Control"); SIZE z; SelectObject(dc, bold); GetTextExtentPoint32W(dc, brand.c_str(), (int)brand.size(), &z);
    HFONT slim = z.cx > S(164) ? CreateFontW(-S(12), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI") : NULL;
    text(dc, slim ? slim : bold, RGB(255, 255, 255), brand, 18, 18, 168, 24, DT_SINGLELINE); SelectObject(dc, font); if (slim) DeleteObject(slim); text(dc, font, RGB(179, 191, 211), L"by Paker", 18, 40, 166, 22, DT_SINGLELINE);
    text(dc, font, DIM, TR("Konto dziecka:", "Child's account:"), 214, 22, 110, 22, DT_SINGLELINE);
    if (!message.empty()) text(dc, font, messageBad ? RED : GREEN, message, 214, 524, page == P_TODAY || page >= P_REPORT ? 630 : 470, 40);
    if (page == P_TODAY) {
        card(dc, 214, 64, 630, 210); bool on = num(0) == 1, ok = num(1) == 1; int left = num(2), why = num(3);
        std::wstring t = offline ? TR("Brak połączenia z usługą", "Service unavailable") : !on ? TR("Bez kontroli", "Not managed") : !ok ? TR("Koniec czasu", "Time is up") : left < 0 ? TR("Bez limitu", "No limit") : span(left + 59);
        text(dc, font, DIM, on && ok && left >= 0 ? TR("Zostało dzisiaj", "Left today") : TR("Dzisiaj", "Today"), 240, 86, 400, 22, DT_SINGLELINE);
        text(dc, huge, !on ? DIM : ok ? INK : RED, t, 238, 106, 590, 64, DT_SINGLELINE);
        std::wstring d;
        if (!on) d = TR("To konto działa bez ograniczeń. Włącz pilnowanie w zakładce „Czas”.", "This account has no restrictions. Turn management on in the Time tab.");
        else {
            d = std::wstring(TR("Wykorzystano: ", "Used: ")) + span(num(4)) + L"     " + TR("Limit: ", "Limit: ") + (num(5) >= 1440 ? TR("brak", "none") : span(num(5) * 60)) + L"     " + TR("Godziny: ", "Hours: ") + clock(num(6)) + L"–" + clock(num(7));
            if (!ok) d += std::wstring(L"\n") + (why == R_LOCKED ? TR("Zablokowane przez Ciebie.", "Locked by you.") : why == R_HOURS ? TR("Poza dozwolonymi godzinami.", "Outside allowed hours.") : TR("Dzienny limit wykorzystany.", "Daily limit used up."));
        }
        text(dc, font, DIM, d, 240, 182, 590, 60);
        if (on && num(5) < 1440 && num(5) > 0) {
            RECT b = {S(240), S(244), S(818), S(252)}; HBRUSH g = CreateSolidBrush(TRACK), o = CreateSolidBrush(ok ? ORANGE : RED); FillRect(dc, &b, g);
            int total = num(4) + (left > 0 ? left : 0); b.right = b.left + (total ? MulDiv(b.right - b.left, num(4), total) : 0); FillRect(dc, &b, o); DeleteObject(g); DeleteObject(o);
        }
        text(dc, bold, INK, TR("Zmień czas na dziś", "Change today's time"), 214, 296, 400, 24, DT_SINGLELINE);
        text(dc, font, DIM, TR("Po dodaniu czasu dziecko może grać także po godzinach, dokładnie tyle, ile dodasz.", "Added time also works after hours, for exactly as long as you add."), 214, 376, 630, 40);
        text(dc, font, DIM, TR("„Zablokuj teraz” wraca do ekranu logowania. Otwarte programy nie są zamykane.", "Lock now returns to the sign-in screen. Open programs are kept."), 214, 460, 630, 40);
    } else if (page == P_TIME) {
        card(dc, 214, 100, 630, 368);
        const wchar_t *h[] = {TR("Od", "From"), TR("Do", "To"), TR("Limit dziennie", "Daily limit")}; int x[] = {380, 500, 640};
        for (int i = 0; i < 3; i++) text(dc, bold, DIM, h[i], x[i], 112, 160, 22, DT_SINGLELINE);
        for (int i = 0; i < 7; i++) text(dc, font, INK, dayName(i), 236, 144 + i * 44, 130, 24, DT_SINGLELINE);
        if (sel >= 0 && accounts[sel].admin) text(dc, font, RED, TR("To konto administratora – nie da się go pilnować.", "Administrator accounts cannot be managed."), 214, 478, 400, 40);
    } else if (page == P_APPS) {
        text(dc, bold, INK, TR("Gra lub program", "Game or program"), 214, 64, 300, 22, DT_SINGLELINE); text(dc, bold, INK, TR("Zasada", "Rule"), 554, 64, 200, 22, DT_SINGLELINE);
        text(dc, font, DIM, TR("Wybierz z listy, wpisz nazwę pliku .exe albo wskaż go przyciskiem.", "Pick from the list, type the .exe file name, or browse for it."), 214, 122, 630, 22, DT_SINGLELINE);
    } else if (page == P_SITES) {
        card(dc, 214, 64, 630, 120);
        text(dc, bold, INK, TR("Blokowane strony", "Blocked websites"), 214, 204, 300, 22, DT_SINGLELINE); text(dc, font, DIM, TR("Jedna w wierszu, np. tiktok.com. Obejmuje też podstrony i adresy typu m.tiktok.com.", "One per line, e.g. tiktok.com. Subpages and addresses like m.tiktok.com are included."), 214, 226, 630, 22, DT_SINGLELINE);
        if (num(9)) text(dc, font, RED, TR("Filtr 18+ nie działa: adresami stron zarządza już inny program (np. blokada stron w Ochronie AI albo VPN). Wyłącz go tam.", "The 18+ filter is off: another program (e.g. AI Security site blocking or a VPN) already controls DNS. Turn it off there."), 214, 466, 630, 44);
        else text(dc, font, DIM, TR("Działa tylko, gdy dziecko jest zalogowane. Otwartą przeglądarkę trzeba raz zamknąć i uruchomić.", "Active only while the child is signed in. An open browser must be restarted once."), 214, 466, 630, 44);
    } else if (page == P_REPORT) {
        text(dc, font, DIM, TR("Czas programów na pierwszym planie. Raport zostaje na tym komputerze, dziecko wie, że go widzisz.", "Time in the foreground. The report stays on this computer and the child knows you can see it."), 214, 478, 630, 40);
        if (history.empty()) text(dc, font, DIM, TR("Jeszcze nic nie zapisano.", "Nothing recorded yet."), 214, 70, 400, 24, DT_SINGLELINE);
    } else if (page == P_SETTINGS) {
        card(dc, 214, 64, 630, 214); text(dc, bold, INK, TR("Zmień PIN", "Change PIN"), 238, 80, 300, 24, DT_SINGLELINE);
        const wchar_t *h[] = {TR("Obecny PIN", "Current PIN"), TR("Nowy PIN", "New PIN"), TR("Powtórz nowy PIN", "Repeat new PIN")}; for (int i = 0; i < 3; i++) text(dc, font, INK, h[i], 238, 116 + i * 38, 160, 24, DT_SINGLELINE);
        text(dc, font, DIM, TR("Nie pamiętasz PIN-u? Uruchom panel jako administrator, a ustawisz nowy.", "Forgot the PIN? Run the panel as administrator to set a new one."), 238, 236, 590, 24, DT_SINGLELINE);
        text(dc, bold, INK, TR("Zanim zaczniesz", "Before you start"), 214, 300, 300, 24, DT_SINGLELINE);
        text(dc, font, DIM, TR("Dziecko powinno mieć własne, zwykłe konto w Windows, a konto rodzica – hasło. Inaczej ominie limity.", "The child needs their own standard Windows account, and the parent account needs a password. Otherwise limits can be bypassed."), 214, 324, 630, 44);
        text(dc, font, INK, TR("Motyw", "Theme"), 214, 433, 110, 24, DT_SINGLELINE); text(dc, font, INK, TR("Język", "Language"), 506, 433, 104, 24, DT_SINGLELINE);
        text(dc, font, DIM, L"Parental Control by Paker " VERSION L"  ·  PakerSoft  ·  GPL v3", 214, 484, 630, 24, DT_SINGLELINE);
    }
}
void drawNav(const DRAWITEMSTRUCT *d) {
    bool on = (int)d->CtlID - B_NAV == page; HBRUSH b = CreateSolidBrush(on ? RGB(38, 49, 71) : NAVY); FillRect(d->hDC, &d->rcItem, b); DeleteObject(b);
    if (on) { RECT m = {0, 0, S(4), d->rcItem.bottom}; HBRUSH o = CreateSolidBrush(ORANGE); FillRect(d->hDC, &m, o); DeleteObject(o); }
    SetBkMode(d->hDC, TRANSPARENT); SetTextColor(d->hDC, on ? RGB(255, 255, 255) : RGB(179, 191, 211)); SelectObject(d->hDC, on ? bold : font);
    RECT r = d->rcItem; r.left += S(20); DrawTextW(d->hDC, textOf(d->hwndItem).c_str(), -1, &r, DT_SINGLELINE | DT_VCENTER);
    if (d->itemState & ODS_FOCUS) { RECT f = d->rcItem; InflateRect(&f, -3, -3); DrawFocusRect(d->hDC, &f); }
}
void minutes(int m) { std::string b; if (call("ADD", sid() + "\n" + std::to_string(m), b)) say(std::wstring(m > 0 ? TR("Dodano ", "Added ") : TR("Odjęto ", "Removed ")) + std::to_wstring(abs(m)) + L" min."); refresh(); }

LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    switch (m) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: {
        PAINTSTRUCT p; HDC dc = BeginPaint(h, &p); RECT r; GetClientRect(h, &r); HDC mem = CreateCompatibleDC(dc); HBITMAP bm = CreateCompatibleBitmap(dc, r.right, r.bottom); HGDIOBJ o = SelectObject(mem, bm);
        paint(mem); BitBlt(dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY); SelectObject(mem, o); DeleteObject(bm); DeleteDC(mem); EndPaint(h, &p); return 0;
    }
    case WM_DRAWITEM: if (w == B_AD) adDraw((DRAWITEMSTRUCT *)l, font, dpi, dark); else drawNav((DRAWITEMSTRUCT *)l); return TRUE;
    case M_AD: ShowWindow(item(B_AD), adReload() ? SW_SHOW : SW_HIDE); InvalidateRect(item(B_AD), NULL, TRUE); return 0;
    case WM_CTLCOLORSTATIC: { int id = GetDlgCtrlID((HWND)l); SetBkMode((HDC)w, TRANSPARENT); SetTextColor((HDC)w, INK); return (LRESULT)(id == K_ADULT || id == K_AI ? white : bg); }
    case WM_CTLCOLORBTN: return (LRESULT)bg;
    case WM_CTLCOLOREDIT: case WM_CTLCOLORLISTBOX: SetTextColor((HDC)w, INK); SetBkColor((HDC)w, FIELD); return (LRESULT)field;
    case WM_SETTINGCHANGE: applyTheme(); return 0;
    case WM_TIMER: if (w == 1) refresh(); else { KillTimer(h, 2); message.clear(); InvalidateRect(h, NULL, TRUE); } return 0;
    case WM_COMMAND: {
        int id = LOWORD(w), code = HIWORD(w); if (filling) return 0;
        if (id == IDOK) { if (page == P_LOGIN) login(); return 0; }
        if (id >= B_NAV && id < B_NAV + 6) { if (id - B_NAV == P_REPORT) loadReport(); showPage(id - B_NAV); return 0; }
        if (id >= C_DAY && id < C_DAY + 21 && code == CBN_SELCHANGE) { dirty = true; return 0; }
        switch (id) {
        case B_LOGIN: login(); break;
        case C_USER: if (code == CBN_SELCHANGE) { int n = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0); leave(); sel = n; loadUser(); } break;
        case B_SAVE: save(); break;
        case B_ADD15: minutes(15); break; case B_ADD30: minutes(30); break; case B_ADD60: minutes(60); break; case B_SUB15: minutes(-15); break;
        case B_LOCK: { std::string b; call("LOCK", sid() + (num(8) ? "\n0" : "\n1"), b); refresh(); break; }
        case K_ON: dirty = true; if (SendMessageW(item(K_ON), BM_GETCHECK, 0, 0) == BST_CHECKED && sel >= 0 && accounts[sel].admin) { SendMessageW(item(K_ON), BM_SETCHECK, BST_UNCHECKED, 0); box(problem("ERR\nadmin"), MB_ICONINFORMATION); } enableDays(); break;
        case K_ADULT: case K_AI: dirty = true; break;
        case E_SITES: if (code == EN_CHANGE) dirty = true; break;
        case B_COPY: for (int i = 1; i < 7; i++) for (int k = 0; k < 3; k++) SendMessageW(days[i][k], CB_SETCURSEL, SendMessageW(days[0][k], CB_GETCURSEL, 0, 0), 0); dirty = true; break;
        case B_ACCOUNT: ShellExecuteW(h, L"open", L"ms-settings:otherusers", NULL, NULL, SW_SHOWNORMAL); break;
        case B_APPADD: addApp(textOf(appCombo)); break; case B_BROWSE: browse(); break;
        case B_APPDEL: { int i = ListView_GetNextItem(appList, -1, LVNI_SELECTED); if (i >= 0 && i < (int)rules.apps.size()) { rules.apps.erase(rules.apps.begin() + i); dirty = true; fillApps(); } break; }
        case C_DATE: if (code == CBN_SELCHANGE) fillReport(); break;
        case B_PIN: {
            std::wstring a = textOf(item(E_NEW)); std::string old = pin, b;
            if (a.size() < 4) { say(problem("ERR\nshort"), true); break; } if (a != textOf(item(E_NEW2))) { say(TR("PIN-y się różnią.", "The PINs do not match."), true); break; }
            pin = utf8(textOf(item(E_OLD))); bool ok = call("AUTH", "", b) && call("SETPIN", utf8(a), b); pin = ok ? utf8(a) : old;
            if (ok) { say(TR("PIN zmieniony.", "PIN changed.")); for (int x : {E_OLD, E_NEW, E_NEW2}) SetWindowTextW(item(x), L""); } break;
        }
        case C_THEME: if (code == CBN_SELCHANGE) { static const wchar_t *T[] = {L"", L"light", L"dark"}; setSetting(L"Theme", T[SendMessageW((HWND)l, CB_GETCURSEL, 0, 0)]); applyTheme(); } break;
        case C_LANG: if (code == CBN_SELCHANGE) {         // nowy język: okno otwiera się od nowa
            int i = (int)SendMessageW((HWND)l, CB_GETCURSEL, 0, 0); setSetting(L"Lang", i ? std::wstring(CODES[i - 1]) : L"");
            ShellExecuteW(NULL, L"open", selfPath().c_str(), NULL, NULL, SW_SHOWNORMAL); DestroyWindow(h);
        } break;
        case B_FEEDBACK: ShellExecuteW(h, L"open", (L"https://pakersoft.com/feedback/index.html#app=parental-control&version=" VERSION L"&platform=Windows&lang=" + std::wstring(language() ? L"en" : L"pl")).c_str(), NULL, NULL, SW_SHOWNORMAL); break;
        case B_SITE: ShellExecuteW(h, L"open", L"https://pakersoft.com/?app=parental-control", NULL, NULL, SW_SHOWNORMAL); break;
        case B_AD: adOpen(h); break;
        }
        return 0;
    }
    case WM_CLOSE: if (page != P_LOGIN) leave(); DestroyWindow(h); return 0;
    case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
HWND list(int p, int id, int y, int hgt, const wchar_t *a, const wchar_t *b) {
    HWND v = add(p, WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_TABSTOP | WS_BORDER, 214, y, 630, hgt, id); ListView_SetExtendedListViewStyle(v, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER); SetWindowSubclass(v, listProc, 1, 0);
    LVCOLUMNW c = {}; c.mask = LVCF_TEXT | LVCF_WIDTH; c.cx = S(430); c.pszText = (LPWSTR)a; ListView_InsertColumn(v, 0, &c); c.cx = S(175); c.pszText = (LPWSTR)b; ListView_InsertColumn(v, 1, &c); return v;
}
void build() {
    const DWORD BT = WS_TABSTOP, CB = CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, ED = WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL;
    const wchar_t *n[] = {TR("Dziś", "Today"), TR("Czas", "Time"), TR("Gry i programy", "Games and apps"), TR("Strony", "Websites"), TR("Raport", "Report"), TR("Ustawienia", "Settings")};
    for (int i = 0; i < 6; i++) add(-1, L"BUTTON", n[i], BS_OWNERDRAW | WS_TABSTOP, 0, 78 + i * 44, 190, 42, B_NAV + i);
    combo = add(-1, L"COMBOBOX", L"", CB, 326, 18, 518, 300, C_USER); add(-1, L"BUTTON", TR("Zapisz", "Save"), BT | BS_DEFPUSHBUTTON, 704, 522, 140, 34, B_SAVE);
    add(-1, L"BUTTON", L"", BS_OWNERDRAW, 0, 576, 868, 44, B_AD);
    add(P_TODAY, L"BUTTON", L"+15 min", BT, 214, 326, 120, 38, B_ADD15); add(P_TODAY, L"BUTTON", L"+30 min", BT, 344, 326, 120, 38, B_ADD30); add(P_TODAY, L"BUTTON", L"+60 min", BT, 474, 326, 120, 38, B_ADD60); add(P_TODAY, L"BUTTON", L"−15 min", BT, 604, 326, 120, 38, B_SUB15);
    add(P_TODAY, L"BUTTON", TR("Zablokuj teraz", "Lock now"), BT, 214, 414, 250, 38, B_LOCK);
    add(P_TIME, L"BUTTON", TR("Pilnuj czasu i blokad na tym koncie", "Manage time and blocks on this account"), BS_AUTOCHECKBOX | BT, 214, 62, 400, 28, K_ON); add(P_TIME, L"BUTTON", TR("Dodaj konto dziecka…", "Add a child account…"), BT, 644, 60, 200, 32, B_ACCOUNT);
    for (int i = 0; i < 7; i++) {
        int x[] = {380, 500, 640}, wd[] = {100, 100, 180};
        for (int k = 0; k < 3; k++) {
            HWND c = days[i][k] = add(P_TIME, L"COMBOBOX", L"", CB, x[k], 140 + i * 44, wd[k], 320, C_DAY + i * 3 + k);
            if (k < 2) for (int t = 0; t <= 1440; t += 30) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)clock(t).c_str());
            else for (int v : LIMITS) SendMessageW(c, CB_ADDSTRING, 0, (LPARAM)(v == 0 ? std::wstring(TR("Wcale", "None at all")) : v == 1440 ? std::wstring(TR("Bez limitu", "No limit")) : span(v * 60)).c_str());
        }
    }
    add(P_TIME, L"BUTTON", TR("Poniedziałek na wszystkie dni", "Use Monday for all days"), BT, 614, 478, 230, 32, B_COPY);
    appCombo = add(P_APPS, L"COMBOBOX", L"", CBS_DROPDOWN | CBS_AUTOHSCROLL | WS_VSCROLL | WS_TABSTOP, 214, 88, 290, 320, C_APP); for (auto &g : GAMES) SendMessageW(appCombo, CB_ADDSTRING, 0, (LPARAM)g.name);
    add(P_APPS, L"BUTTON", L"…", BT, 508, 87, 36, 30, B_BROWSE); appLimit = add(P_APPS, L"COMBOBOX", L"", CB, 554, 88, 170, 300, C_APPLIM);
    for (int v : {0, 15, 30, 60, 90, 120, 180}) SendMessageW(appLimit, CB_ADDSTRING, 0, (LPARAM)limitName(v).c_str());
    SendMessageW(appLimit, CB_SETCURSEL, 0, 0);
    add(P_APPS, L"BUTTON", TR("Dodaj", "Add"), BT, 734, 87, 110, 30, B_APPADD); appList = list(P_APPS, L_APPS, 152, 316, TR("Gra lub program", "Game or program"), TR("Zasada", "Rule")); add(P_APPS, L"BUTTON", TR("Usuń zaznaczony", "Remove selected"), BT, 214, 478, 180, 32, B_APPDEL);
    add(P_SITES, L"BUTTON", TR("Strony dla dorosłych, przemoc i narkotyki (filtr DNS4EU dla dzieci)", "Adult content, violence and drugs (DNS4EU child filter)"), BS_AUTOCHECKBOX | BT, 236, 80, 590, 28, K_ADULT);
    add(P_SITES, L"BUTTON", TR("Czaty AI: ChatGPT, Claude, Gemini, Copilot, Character.AI i podobne", "AI chats: ChatGPT, Claude, Gemini, Copilot, Character.AI and similar"), BS_AUTOCHECKBOX | BT, 236, 126, 590, 28, K_AI);
    siteEdit = add(P_SITES, L"EDIT", L"", ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL | WS_VSCROLL | WS_BORDER | WS_TABSTOP, 214, 254, 630, 204, E_SITES);
    dateCombo = add(P_REPORT, L"COMBOBOX", L"", CB, 214, 66, 300, 300, C_DATE); reportList = list(P_REPORT, L_REPORT, 106, 362, TR("Program", "Program"), TR("Czas", "Time"));
    for (int i = 0; i < 3; i++) add(P_SETTINGS, L"EDIT", L"", ED | ES_PASSWORD, 400, 112 + i * 38, 200, 28, E_OLD + i);
    add(P_SETTINGS, L"BUTTON", TR("Zmień PIN", "Change PIN"), BT, 620, 187, 150, 30, B_PIN);
    add(P_SETTINGS, L"BUTTON", TR("Prześlij uwagi", "Send feedback"), BT, 214, 384, 180, 34, B_FEEDBACK); add(P_SETTINGS, L"BUTTON", TR("Strona programu", "Website"), BT, 404, 384, 180, 34, B_SITE);
    HWND th = add(P_SETTINGS, L"COMBOBOX", L"", CB, 330, 430, 150, 200, C_THEME), la = add(P_SETTINGS, L"COMBOBOX", L"", CB, 614, 430, 230, 400, C_LANG);
    for (const wchar_t *x : {TR("System", "System"), TR("Jasny", "Light"), TR("Ciemny", "Dark")}) SendMessageW(th, CB_ADDSTRING, 0, (LPARAM)x);
    std::wstring now = setting(L"Theme"), lng = setting(L"Lang"); SendMessageW(th, CB_SETCURSEL, now == L"light" ? 1 : now == L"dark" ? 2 : 0, 0);
    SendMessageW(la, CB_ADDSTRING, 0, (LPARAM)TR("Język systemu", "System language")); int at = 0, k = 0;
    for (const wchar_t *x : {L"Polski", L"English", L"Deutsch", L"Français", L"Español", L"Italiano", L"Português", L"Nederlands", L"Čeština", L"Slovenčina", L"Українська", L"Русский", L"Türkçe", L"简体中文"}) { SendMessageW(la, CB_ADDSTRING, 0, (LPARAM)x); if (lng == CODES[k++]) at = k; }
    SendMessageW(la, CB_SETCURSEL, at, 0);
    add(P_LOGIN, L"EDIT", L"", ED | ES_PASSWORD, 260, 200, 340, 32, E_LOGIN); if (firstPin) add(P_LOGIN, L"EDIT", L"", ED | ES_PASSWORD, 260, 270, 340, 32, E_LOGIN2);
    add(P_LOGIN, L"BUTTON", firstPin ? TR("Ustaw PIN", "Set PIN") : TR("Otwórz panel", "Open panel"), BT | BS_DEFPUSHBUTTON, 260, firstPin ? 318 : 250, 340, 38, B_LOGIN);
}
}

// ParentalControl.exe /ekrany <folder> <PIN> – zrzuty zakładek do prób i instrukcji
void shots(const std::wstring &dir, const std::wstring &code) {
    auto wait = [] { for (ULONGLONG t = GetTickCount64(); GetTickCount64() - t < 700; Sleep(10)) { MSG m; while (PeekMessageW(&m, NULL, 0, 0, PM_REMOVE)) { TranslateMessage(&m); DispatchMessageW(&m); } } };
    auto save = [&](int n) {
        wait(); RECT r; GetWindowRect(wnd, &r); int W = r.right - r.left, H = r.bottom - r.top; HDC dc = GetDC(NULL), mem = CreateCompatibleDC(dc);
        BITMAPINFO b = {}; b.bmiHeader = {sizeof(BITMAPINFOHEADER), W, H, 1, 24, BI_RGB, 0, 0, 0, 0, 0}; void *px; HBITMAP bm = CreateDIBSection(dc, &b, DIB_RGB_COLORS, &px, NULL, 0); HGDIOBJ o = SelectObject(mem, bm);
        SetWindowPos(wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE); RedrawWindow(wnd, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN | RDW_UPDATENOW); wait(); BitBlt(mem, 0, 0, W, H, dc, r.left, r.top, SRCCOPY | CAPTUREBLT); GdiFlush(); DWORD size = ((W * 3 + 3) & ~3) * H, w; BITMAPFILEHEADER f = {0x4D42, 54 + size, 0, 0, 54};
        HANDLE h = CreateFileW((dir + L"\\" + std::to_wstring(n) + L".bmp").c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
        if (h != INVALID_HANDLE_VALUE) { WriteFile(h, &f, 14, &w, NULL); WriteFile(h, &b.bmiHeader, 40, &w, NULL); WriteFile(h, px, size, &w, NULL); CloseHandle(h); }
        SelectObject(mem, o); DeleteObject(bm); DeleteDC(mem); ReleaseDC(NULL, dc);
    };
    save(0); SetWindowTextW(item(E_LOGIN), code.c_str()); login();
    for (int i = 0; i < 6; i++) { if (i == P_REPORT) loadReport(); showPage(i); save(i + 1); }
    DestroyWindow(wnd);
}
int panelMain(bool setup, const std::wstring &dir, const std::wstring &code, bool only) {
    pinOnly = only; inst = GetModuleHandleW(NULL); HDC dc = GetDC(NULL); dpi = GetDeviceCaps(dc, LOGPIXELSY); ReleaseDC(NULL, dc);
    std::string a; for (int i = 0; i < 20 && !ask("HELLO", a); i++) Sleep(250);
    const wchar_t *T = TR("Kontrola rodzicielska by Paker", "Parental Control by Paker"); auto p = split(a, '\n');
    if (p.size() < 3 || p[0] != "OK") { MessageBoxW(NULL, TR("Usługa programu nie działa. Uruchom ponownie komputer, a jeśli to nie pomoże – zainstaluj program ponownie.", "The program's service is not running. Restart the computer; if that does not help, reinstall the program."), T, MB_ICONERROR); return 1; }
    bool has = p[1] == "1", admin = p[2] == "1"; firstPin = !has;
#ifndef TESTMODE
    if (!has && !admin) {                                // pierwszy PIN ustawia tylko administrator, nie dziecko
        if (setup) return 1;
        return (INT_PTR)ShellExecuteW(NULL, L"runas", selfPath().c_str(), L"/setup", NULL, SW_SHOWNORMAL) > 32 ? 0 : 1;
    }
    if (only) { if (!admin) return 1; firstPin = true; }
    else if (has && admin && dir.empty() && MessageBoxW(NULL, TR("Panel działa jako administrator. Ustawić nowy PIN?\n\nWybierz „Nie”, jeśli pamiętasz obecny.", "The panel is running as administrator. Set a new PIN?\n\nChoose No if you remember the current one."), T, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2) == IDYES) firstPin = true;
#else
    (void)setup; (void)admin; if (!dir.empty()) firstPin = false;
#endif
    INITCOMMONCONTROLSEX ic = {sizeof ic, ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES}; InitCommonControlsEx(&ic);
    auto mk = [](int px, int wt) { return CreateFontW(-S(px), 0, 0, 0, wt, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, language() == 13 ? L"Microsoft YaHei UI" : L"Segoe UI"); };
    font = mk(14, FW_NORMAL); bold = mk(14, FW_SEMIBOLD); head = mk(24, FW_SEMIBOLD); huge = mk(44, FW_SEMIBOLD); pickTheme();
    WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = inst; c.lpszClassName = L"PakerParentalPanel"; c.hCursor = LoadCursorW(NULL, IDC_ARROW); c.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1)); RegisterClassW(&c);
    const DWORD st = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN; RECT r = {0, 0, S(868), S(620)}; AdjustWindowRect(&r, st, FALSE);
    int W = r.right - r.left, H = r.bottom - r.top; RECT wa; SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    wnd = CreateWindowExW(WS_EX_CONTROLPARENT, c.lpszClassName, T, st, wa.left + std::max(0L, (wa.right - wa.left - W) / 2), wa.top + std::max(0L, (wa.bottom - wa.top - H) / 2), W, H, NULL, NULL, inst, NULL);
    titleBar(); build(); adReload(); showPage(P_LOGIN); ShowWindow(wnd, SW_SHOW); SetFocus(item(E_LOGIN)); adStart(wnd, M_AD);
    paker_wersja::check(T, "parental-control", utf8(VERSION).c_str(), langCode);           // „Aktualizuj / Pomiń”
    if (!dir.empty()) { shots(dir, code); return 0; }
    MSG m; while (GetMessageW(&m, NULL, 0, 0) > 0) if (!IsDialogMessageW(wnd, &m)) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}
