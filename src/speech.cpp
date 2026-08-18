#include "speech.h"
#include "audio_capture.h"
#include "notelog.h"
#include <whisper.h>

#include <vector>
#include <thread>
#include <string>

std::wstring GetExecutablePath() {
    wchar_t buffer[MAX_PATH];
    GetModuleFileNameW(NULL, buffer, MAX_PATH);
    std::wstring path(buffer);
    size_t pos = path.find_last_of(L"\\/");
    return (pos != std::wstring::npos) ? path.substr(0, pos) : L"";
}

bool Speech::Init(HWND hwnd) {
    // 1. Resolve absolute path to the model file next to CluelyHUD.exe
    std::wstring exeDir = GetExecutablePath();
    std::wstring modelPathW = exeDir + L"\\ggml-tiny.en.bin";

    // 2. Convert UTF-16 wstring to UTF-8 string for whisper API
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, modelPathW.c_str(), -1, NULL, 0, NULL, NULL);
    std::string modelPathA(size_needed - 1, 0);
    WideCharToMultiByte(CP_UTF8, 0, modelPathW.c_str(), -1, &modelPathA[0], size_needed, NULL, NULL);

    struct whisper_context_params cparams = whisper_context_default_params();
    cparams.use_gpu = false;

    // 3. Initialize Whisper with full path
    g_whisper_ctx = whisper_init_from_file_with_params(modelPathA.c_str(), cparams);

    if (!g_whisper_ctx) {
        OutputDebugStringW(L"[Whisper] Failed to load model at executable directory!\n");
        return false;
    }
    return true;
}

void StartListening() {
    AudioCapture::Start();
}

void StopListening() {
    if (!AudioCapture::IsRecording()) return;

    // 1. Stop audio capture and retrieve 16kHz float PCM samples
    std::vector<float> pcm16k = AudioCapture::Stop();

    if (pcm16k.empty() || !g_whisper_ctx) return;

    // 2. Run transcription off the UI thread
    std::thread([pcm16k]() {
        whisper_full_params wparams = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
        wparams.print_progress   = false;
        wparams.print_special    = false;
        wparams.print_realtime   = false;
        wparams.language         = "en";
        wparams.no_context       = true;

        if (whisper_full(g_whisper_ctx, wparams, pcm16k.data(), static_cast<int>(pcm16k.size())) == 0) {
            int n_segments = whisper_full_n_segments(g_whisper_ctx);
            std::wstring transcript;

            for (int i = 0; i < n_segments; ++i) {
                const char* text = whisper_full_get_segment_text(g_whisper_ctx, i);
                
                // Convert UTF-8 to Wide String for Win32 Edit control
                int size_needed = MultiByteToWideChar(CP_UTF8, 0, text, -1, NULL, 0);
                if (size_needed > 0) {
                    std::wstring wstr(size_needed - 1, 0);
                    MultiByteToWideChar(CP_UTF8, 0, text, -1, &wstr[0], size_needed);
                    transcript += wstr;
                }
            }

            if (!transcript.empty()) {
                NoteLog::AppendEntry(transcript.c_str());
            }
        }
    }).detach();
}

void ToggleListening() {
    if (AudioCapture::IsRecording()) {
        StopListening();
    } else {
        StartListening();
    }
}

bool IsListening() {
    return AudioCapture::IsRecording();
}

void HandleRecoEvent() {
    // Handled asynchronously via WASAPI thread completion
}

void Shutdown() {
    if (AudioCapture::IsRecording()) {
        AudioCapture::Stop();
    }
    if (g_whisper_ctx) {
        whisper_free(g_whisper_ctx);
        g_whisper_ctx = nullptr;
    }
}

} // namespace Speech