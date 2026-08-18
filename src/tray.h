#pragma once

#include <windows.h>
#include <shellapi.h>

namespace Tray {

constexpr UINT WM_TRAYICON = WM_USER + 1;
constexpr UINT ID_TRAY_TOGGLE = 3001;
constexpr UINT ID_TRAY_EXIT = 3002;

void Init(HWND hwnd, HINSTANCE hInstance);
void Remove();
void HandleMessage(HWND hwnd, WPARAM wParam, LPARAM lParam);

}