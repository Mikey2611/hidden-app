#pragma once
#include <windows.h>

namespace AppWindow {
    HWND Create(HINSTANCE hInstance);
}

namespace NoteLog {
    constexpr UINT ID_LOG_DISPLAY = 1003;
    constexpr UINT ID_INPUT_BOX   = 1004;
    constexpr UINT ID_SEND_BUTTON = 1005;

    void Create(HWND hwndParent, HINSTANCE hInstance);
    void AppendEntry(const wchar_t* text);
    void HandleCommand(HWND hwnd, WPARAM wParam, LPARAM lParam);
}