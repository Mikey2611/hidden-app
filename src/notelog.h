#pragma once

#include <string>
#include <windows.h>

namespace NoteLog {

void Create(HWND parent, HINSTANCE hInstance);
void AppendEntry(const std::wstring& text);
void HandleCommand(HWND hwnd, WPARAM wParam, LPARAM lParam);

extern HWND hLogEdit;
extern HWND hInputEdit;
extern HWND hSendButton;

constexpr int ID_INPUT_EDIT = 2001;

}