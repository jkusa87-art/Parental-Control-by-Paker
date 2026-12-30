// Udawana gra: otwiera puste okno i czeka.
#include <windows.h>
int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int) { CreateWindowW(L"STATIC", L"Gra", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 50, 50, 300, 200, 0, 0, 0, 0); MSG m; while (GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m); return 0; }
