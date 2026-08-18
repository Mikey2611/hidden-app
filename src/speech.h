#pragma once
#include <windows.h>

namespace Speech {
    constexpr UINT WM_SPEECH_EVENT = WM_USER + 101;

    bool Init(HWND hwnd);
    void StartListening();
    void StopListening();
    void ToggleListening();
    bool IsListening();
    void HandleRecoEvent();
    void Shutdown();
}