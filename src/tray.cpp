#include "tray.h"

namespace Tray {

static NOTIFYICONDATAW nid{};

void Init(HWND hwnd, HINSTANCE hInstance)
{
    nid = {};
    nid.cbSize = sizeof(NOTIFYICONDATAW);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;

    nid.hIcon = LoadIconW(
    nullptr,
    MAKEINTRESOURCEW(32512)
);

    wcscpy_s(nid.szTip, L"My App");

    Shell_NotifyIconW(NIM_ADD, &nid);
}

void Remove()
{
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

void HandleMessage(HWND hwnd, WPARAM wParam, LPARAM lParam)
{
    if (lParam == WM_RBUTTONUP)
    {
        HMENU menu = CreatePopupMenu();

        AppendMenuW(
            menu,
            MF_STRING,
            ID_TRAY_TOGGLE,
            L"Show/Hide"
        );

        AppendMenuW(
            menu,
            MF_STRING,
            ID_TRAY_EXIT,
            L"Exit"
        );

        POINT pt;
        GetCursorPos(&pt);

        SetForegroundWindow(hwnd);

        TrackPopupMenu(
            menu,
            TPM_RIGHTBUTTON,
            pt.x,
            pt.y,
            0,
            hwnd,
            nullptr
        );

        DestroyMenu(menu);
    }
}

} // namespace Tray