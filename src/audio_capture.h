#pragma once
#include <windows.h>
#include <vector>
#include <atomic>
#include <thread>

namespace AudioCapture {
    // Starts recording microphone audio in a background thread
    bool Start();

    // Stops recording and returns the accumulated 16kHz float PCM samples for whisper.cpp
    std::vector<float> Stop();

    // Checks if recording is currently active
    bool IsRecording();
}