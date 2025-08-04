#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <time.h>

NOTIFYICONDATA nid;
HWND hwnd;
UINT WM_TASKBARCREATED;
#define ID_TRAY_APP_ICON 1001
#define ID_TRAY_EXIT 1002

ULONGLONG getBootTimeEpoch() {
    ULONGLONG uptime_ms = GetTickCount64();
    time_t now = time(NULL);
    return now - (uptime_ms / 1000);
}

void SetTooltip() {
    ULONGLONG boot_time = getBootTimeEpoch();
    struct tm *bt = localtime((time_t*)&boot_time);
    char tip[128];
    strftime(tip, sizeof(tip), "Boot Time: %Y-%m-%d %H:%M:%S", bt);
    strncpy(nid.szTip, tip, sizeof(nid.szTip));
    Shell_NotifyIcon(NIM_MODIFY, &nid);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_TASKBARCREATED) {
        Shell_NotifyIcon(NIM_ADD, &nid);
        SetTooltip();
        return 0;
    }

    switch (msg) {
        case WM_CREATE:
            SetTooltip();
            break;
        case WM_DESTROY:
            Shell_NotifyIcon(NIM_DELETE, &nid);
            PostQuitMessage(0);
            break;
        case WM_USER + 1:
            if (lParam == WM_RBUTTONUP) {
                HMENU hMenu = CreatePopupMenu();
                AppendMenu(hMenu, MF_STRING, ID_TRAY_EXIT, TEXT("Exit"));
                POINT pt; GetCursorPos(&pt);
                SetForegroundWindow(hwnd);
                TrackPopupMenu(hMenu, TPM_BOTTOMALIGN | TPM_LEFTALIGN, pt.x, pt.y, 0, hwnd, NULL);
                DestroyMenu(hMenu);
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == ID_TRAY_EXIT) {
                PostMessage(hwnd, WM_CLOSE, 0, 0);
            }
            break;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
                     LPSTR lpCmdLine, int nCmdShow) {
    const char CLASS_NAME[] = "TrayApp";
    WNDCLASS wc = { 0 };
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    RegisterClass(&wc);

    hwnd = CreateWindow(CLASS_NAME, "Tray", 0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL);

    WM_TASKBARCREATED = RegisterWindowMessage("TaskbarCreated");

    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = ID_TRAY_APP_ICON;
    nid.uFlags = NIF_MESSAGE | NIF_TIP | NIF_ICON;
    nid.uCallbackMessage = WM_USER + 1;
    nid.hIcon = LoadIcon(NULL, IDI_INFORMATION);

    Shell_NotifyIcon(NIM_ADD, &nid);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return 0;
}
