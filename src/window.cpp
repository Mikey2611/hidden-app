#include "window.h"
#include "tray.h"
#include "notelog.h"
#include "speech.h" // Now wrapping whisper.cpp
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif


namespace AppWindow {

// Close Button Control ID
constexpr UINT ID_CLOSE_BUTTON = 1002;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {

        // Title bar drag handle (Top 36px, excluding rightmost 40px reserved for the Close 'X' button)
        case WM_NCHITTEST: {
            POINT pt = { LOWORD(lParam), HIWORD(lParam) };
            ScreenToClient(hwnd, &pt);

            RECT rc;
            GetClientRect(hwnd, &rc);

            if (pt.y <= 36) {
                // Reserved right corner for close button
                if (pt.x >= (rc.right - 40)) {
                    return HTCLIENT;
                }
                return HTCAPTION;
            }
            return HTCLIENT;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);

            RECT clientRect;
            GetClientRect(hwnd, &clientRect);

            // Black background triggers Windows DWM Acrylic blur
            HBRUSH glassBrush = CreateSolidBrush(RGB(0, 0, 0));
            FillRect(hdc, &clientRect, glassBrush);
            DeleteObject(glassBrush);

            // Draw Header Text ("Cluely HUD")
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, RGB(200, 210, 225));
            RECT textRect = { 15, 8, 200, 32 };
            DrawTextW(hdc, L"CLUELY HUD", -1, &textRect, DT_SINGLELINE | DT_VCENTER);

            EndPaint(hwnd, &ps);
            return 0;
        }

        case Tray::WM_TRAYICON:
            Tray::HandleMessage(hwnd, wParam, lParam);
            return 0;

        case Speech::WM_SPEECH_EVENT:
            Speech::HandleRecoEvent();
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_CLOSE_BUTTON:
                case Tray::ID_TRAY_EXIT:
                    Tray::Remove();
                    Speech::Shutdown();
                    DestroyWindow(hwnd);
                    return 0;

                case Tray::ID_TRAY_TOGGLE:
                    ShowWindow(hwnd, IsWindowVisible(hwnd) ? SW_HIDE : SW_SHOW);
                    return 0;

                case NoteLog::ID_SEND_BUTTON:
                    NoteLog::HandleCommand(hwnd, wParam, lParam);
                    return 0;

                case 1001: // Record / STT Toggle
                    Speech::ToggleListening();
                    return 0;
            }
            break;

        case WM_DESTROY:
            Tray::Remove();
            Speech::Shutdown();
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProc(hwnd, msg, wParam, lParam);
}

HWND Create(HINSTANCE hInstance) {
    const wchar_t CLASS_NAME[] = L"CluelyHUDWindowClass";

    WNDCLASSW wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    
    RegisterClassW(&wc);

    DWORD dwStyle = WS_POPUP | WS_VISIBLE;
    DWORD dwExStyle = WS_EX_TOOLWINDOW;

    // --- LANDSCAPE LAYOUT DIMENSIONS ---
    int windowWidth = 560;  // Wider for landscape orientation
    int windowHeight = 360; // Compact height

    int posX = GetSystemMetrics(SM_CXSCREEN) - windowWidth - 40;
    int posY = 80;

    HWND hwnd = CreateWindowExW(
        dwExStyle, CLASS_NAME, L"Cluely HUD",
        dwStyle,
        posX, posY, windowWidth, windowHeight,
        nullptr, nullptr, hInstance, nullptr
    );

    if (hwnd) {
        // Acrylic backdrop & rounded corners
        DWM_SYSTEMBACKDROP_TYPE backdrop = DWMSBT_TRANSIENTWINDOW;
        DwmSetWindowAttribute(hwnd, DWMWA_SYSTEMBACKDROP_TYPE, &backdrop, sizeof(backdrop));

        DWM_WINDOW_CORNER_PREFERENCE corner = DWMWCP_ROUND;
        DwmSetWindowAttribute(hwnd, DWMWA_WINDOW_CORNER_PREFERENCE, &corner, sizeof(corner));

        MARGINS margins = { -1, -1, -1, -1 };
        DwmExtendFrameIntoClientArea(hwnd, &margins);

        SetWindowDisplayAffinity(hwnd, WDA_EXCLUDEFROMCAPTURE);

        // --- Custom Close Button ('X') in Top-Right ---
        CreateWindowW(
            L"BUTTON", L"✕",
            WS_CHILD | WS_VISIBLE | BS_FLAT,
            windowWidth - 36, 6, 28, 24,
            hwnd, (HMENU)(UINT_PTR)ID_CLOSE_BUTTON, hInstance, nullptr
        );

        // Initialize embedded modules
        NoteLog::Create(hwnd, hInstance);
        Tray::Init(hwnd, hInstance);
        Speech::Init(hwnd);
    }

    return hwnd;
}

} // namespace AppWindow