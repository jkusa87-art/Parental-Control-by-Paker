// Okno dziecka: ikona obok zegara, ostrzeżenia przed końcem czasu i spokojny komunikat, gdy czas minie.
#include <windows.h>
#include <shellapi.h>
#include "core.h"
#include "ipc.h"

namespace {
HWND box; NOTIFYICONDATAW tray; HFONT big, small_; int dpi = 96; UINT taskbar;
std::wstring title, text; int hideIn = 0; int lastLeft = -2; bool wasBlocked = false; std::string lastClosed;
std::vector<std::string> st;
int S(int v) { return MulDiv(v, dpi, 96); }

std::wstring span(int s) {
    int m = (s + 59) / 60; wchar_t b[64];
    if (m >= 60) swprintf(b, 64, L"%d h %d min", m / 60, m % 60); else swprintf(b, 64, L"%d min", m);
    return b;
}
void show(const std::wstring &t, const std::wstring &x, int secs) {
    title = t; text = x; hideIn = secs;
    RECT w; SystemParametersInfoW(SPI_GETWORKAREA, 0, &w, 0); int W = S(400), H = S(124);
    SetWindowPos(box, HWND_TOPMOST, w.right - W - S(16), w.bottom - H - S(16), W, H, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(box, NULL, TRUE);
}
int num(size_t i) { int64_t v; return i < st.size() && number(st[i], v) ? (int)v : 0; }
void details() {
    if (num(1) != 1) return;
    std::wstring x;
    if (!num(2)) x = TR("Czas na dziś się skończył.", "Today's time is up.");
    else if (num(3) < 0) x = TR("Dziś bez limitu czasu.", "No time limit today.");
    else x = TR("Rodzic widzi czas i nazwy programów.", "Your parent can see time and app names.");
    show(num(2) && num(3) >= 0 ? TR("Zostało ", "Time left: ") + span(num(3)) : TR("Dzisiejszy czas", "Today's time"), x, 8);
}
void poll() {
    std::string a;
    if (HWND f = GetForegroundWindow()) { DWORD pid = 0; GetWindowThreadProcessId(f, &pid); if (pid) ask("FG\n" + std::to_string(pid), a); }
    if (!ask("STATUS", a)) return;
    st = split(a, '\n'); if (st.size() < 11 || num(1) != 1) { lastLeft = -2; return; }
    bool ok = num(2); int left = num(3);
    std::wstring tip = !ok ? TR("Koniec czasu", "Time is up") : left < 0 ? TR("Bez limitu czasu", "No time limit") : TR("Zostało ", "Time left: ") + span(left);
    lstrcpynW(tray.szTip, tip.c_str(), 128); Shell_NotifyIconW(NIM_MODIFY, &tray);
    if (!ok) {
        const wchar_t *why = num(4) == R_LOCKED ? TR("Rodzic zablokował teraz komputer.", "Your parent has paused this computer.")
            : num(4) == R_HOURS ? TR("O tej porze komputer ma przerwę.", "The computer is resting at this hour.") : TR("Dzisiejszy czas został wykorzystany.", "Today's time has been used.");
        if (!wasBlocked) MessageBeep(MB_ICONINFORMATION);
        show(TR("Koniec czasu", "Time is up"), std::wstring(why) + L"\n" + TR("Zapisz pracę – za chwilę ekran logowania.", "Save your work – returning to sign-in shortly."), 5);
    } else {
        for (int m : {15, 5, 1}) if (left >= 0 && left <= m * 60 && lastLeft > m * 60) {
            MessageBeep(MB_ICONINFORMATION);
            show(TR("Zostało ", "Time left: ") + span(left), TR("Dokończ, co robisz, i zapisz pracę.", "Finish up and save your work."), 12); break;
        }
        if (lastLeft == -2 && left > 0) show(TR("Zostało ", "Time left: ") + span(left), TR("Tyle masz na dziś. Rodzic widzi czas i nazwy używanych programów.", "That is for today. Your parent can see time and the apps you use."), 6);
        std::string c = st[10];
        if (!c.empty() && c != lastClosed) show(TR("Program zamknięty", "App closed"), wide(c) + TR(" jest dziś niedostępny.", " is not available today."), 6);
        lastClosed = c;
    }
    wasBlocked = !ok; lastLeft = ok ? left : 0;
}
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == taskbar && taskbar) { Shell_NotifyIconW(NIM_ADD, &tray); return 0; }
    switch (m) {
    case WM_TIMER:
        if (w == 1) poll();
        else if (hideIn > 0 && --hideIn == 0) ShowWindow(h, SW_HIDE);
        return 0;
    case WM_APP: if (l == WM_LBUTTONUP || l == WM_RBUTTONUP) details(); return 0;
    case WM_LBUTTONDOWN: if (!wasBlocked) { hideIn = 0; ShowWindow(h, SW_HIDE); } return 0;
    case WM_PAINT: {
        PAINTSTRUCT p; HDC dc = BeginPaint(h, &p); RECT r; GetClientRect(h, &r);
        HBRUSH bg = CreateSolidBrush(RGB(20, 27, 42)), bar = CreateSolidBrush(RGB(249, 115, 22));
        FillRect(dc, &r, bg); RECT b = {0, 0, S(6), r.bottom}; FillRect(dc, &b, bar); DeleteObject(bg); DeleteObject(bar);
        SetBkMode(dc, TRANSPARENT); SelectObject(dc, big); SetTextColor(dc, RGB(255, 255, 255));
        RECT a = {S(24), S(14), r.right - S(16), S(50)}; DrawTextW(dc, title.c_str(), -1, &a, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS);
        SelectObject(dc, small_); SetTextColor(dc, RGB(179, 191, 211));
        RECT c = {S(24), S(54), r.right - S(16), r.bottom - S(8)}; DrawTextW(dc, text.c_str(), -1, &c, DT_WORDBREAK | DT_NOPREFIX);
        EndPaint(h, &p); return 0;
    }
    case WM_DESTROY: Shell_NotifyIconW(NIM_DELETE, &tray); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(h, m, w, l);
}
}

int agentMain() {
    HANDLE one = CreateMutexW(NULL, FALSE, L"Local\\PakerParentalAgent");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    HDC dc = GetDC(NULL); dpi = GetDeviceCaps(dc, LOGPIXELSY); ReleaseDC(NULL, dc);
    HINSTANCE hi = GetModuleHandleW(NULL); taskbar = RegisterWindowMessageW(L"TaskbarCreated");
    WNDCLASSW c = {}; c.lpfnWndProc = proc; c.hInstance = hi; c.lpszClassName = L"PakerParentalAgent"; c.hCursor = LoadCursorW(NULL, IDC_ARROW);
    RegisterClassW(&c);
    big = CreateFontW(-S(22), 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    small_ = CreateFontW(-S(15), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    box = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, c.lpszClassName, TR("Czas przy komputerze", "Computer time"), WS_POPUP, 0, 0, 10, 10, NULL, NULL, hi, NULL);
    tray.cbSize = sizeof tray; tray.hWnd = box; tray.uID = 1; tray.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP; tray.uCallbackMessage = WM_APP;
    tray.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1)); lstrcpynW(tray.szTip, TR("Czas przy komputerze", "Computer time"), 128);
    Shell_NotifyIconW(NIM_ADD, &tray);
    poll(); SetTimer(box, 1, 3000, NULL); SetTimer(box, 2, 1000, NULL);
    MSG m; while (GetMessageW(&m, NULL, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    CloseHandle(one); return 0;
}
