#include "audio_capture.h"
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <vector>
#include <thread>
#include <atomic>
#include <mutex>

#pragma comment(lib, "ole32.lib")

namespace AudioCapture {

static std::atomic<bool> g_isRecording(false);
static std::thread g_captureThread;
static std::vector<float> g_pcm16kBuffer;
static std::mutex g_bufferMutex;

// Simple linear interpolator to resample native audio rates (e.g. 48kHz/44.1kHz) to 16kHz
static std::vector<float> ResampleTo16k(const float* input, UINT32 inputFrames, UINT32 nativeSampleRate, UINT32 channels) {
    if (inputFrames == 0) return {};

    double ratio = 16000.0 / static_cast<double>(nativeSampleRate);
    size_t outputFrames = static_cast<size_t>(inputFrames * ratio);
    std::vector<float> output(outputFrames);

    for (size_t i = 0; i < outputFrames; ++i) {
        double srcIdx = i / ratio;
        size_t idx0 = static_cast<size_t>(srcIdx);
        size_t idx1 = (idx0 + 1 < inputFrames) ? idx0 + 1 : idx0;
        double frac = srcIdx - idx0;

        // Downmix multi-channel audio to mono
        float sample0 = 0.0f;
        float sample1 = 0.0f;
        for (UINT32 c = 0; c < channels; ++c) {
            sample0 += input[idx0 * channels + c];
            sample1 += input[idx1 * channels + c];
        }
        sample0 /= channels;
        sample1 /= channels;

        output[i] = static_cast<float>(sample0 + frac * (sample1 - sample0));
    }

    return output;
}

static void CaptureLoop() {
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(hr)) return;

    IMMDeviceEnumerator* pEnumerator = nullptr;
    IMMDevice* pDevice = nullptr;
    IAudioClient* pAudioClient = nullptr;
    IAudioCaptureClient* pCaptureClient = nullptr;
    WAVEFORMATEX* pwfx = nullptr;

    // 1. Get default audio capture device (Microphone)
    hr = CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                          IID_PPV_ARGS(&pEnumerator));
    if (FAILED(hr)) goto Cleanup;

    hr = pEnumerator->GetDefaultAudioEndpoint(eCapture, eConsole, &pDevice);
    if (FAILED(hr)) goto Cleanup;

    // 2. Initialize WASAPI Audio Client
    hr = pDevice->Activate(__uuidof(IAudioClient), CLSCTX_ALL, nullptr, (void**)&pAudioClient);
    if (FAILED(hr)) goto Cleanup;

    hr = pAudioClient->GetMixFormat(&pwfx);
    if (FAILED(hr)) goto Cleanup;

    // Request 100ms buffer size
    hr = pAudioClient->Initialize(AUDCLNT_SHAREMODE_SHARED,
                                  AUDCLNT_STREAMFLAGS_LOOPBACK ? 0 : 0,
                                  1000000, 0, pwfx, nullptr);
    if (FAILED(hr)) goto Cleanup;

    hr = pAudioClient->GetService(IID_PPV_ARGS(&pCaptureClient));
    if (FAILED(hr)) goto Cleanup;

    hr = pAudioClient->Start();
    if (FAILED(hr)) goto Cleanup;

    // 3. Continuous Audio Capture Loop
    while (g_isRecording) {
        Sleep(40); // Poll every 40ms

        UINT32 packetLength = 0;
        hr = pCaptureClient->GetNextPacketSize(&packetLength);
        if (FAILED(hr)) break;

        while (packetLength > 0) {
            BYTE* pData = nullptr;
            UINT32 numFramesAvailable = 0;
            DWORD flags = 0;

            hr = pCaptureClient->GetBuffer(&pData, &numFramesAvailable, &flags, nullptr, nullptr);
            if (FAILED(hr)) break;

            if (numFramesAvailable > 0 && !(flags & AUDCLNT_BUFFERFLAGS_SILENT)) {
                const float* floatData = reinterpret_cast<const float*>(pData);
                
                // Convert & Resample audio frames to 16kHz
                std::vector<float> resampled = ResampleTo16k(floatData, numFramesAvailable, pwfx->nSamplesPerSec, pwfx->nChannels);

                std::lock_guard<std::mutex> lock(g_bufferMutex);
                g_pcm16kBuffer.insert(g_pcm16kBuffer.end(), resampled.begin(), resampled.end());
            }

            pCaptureClient->ReleaseBuffer(numFramesAvailable);
            pCaptureClient->GetNextPacketSize(&packetLength);
        }
    }

    pAudioClient->Stop();

Cleanup:
    if (pwfx) CoTaskMemFree(pwfx);
    if (pCaptureClient) pCaptureClient->Release();
    if (pAudioClient) pAudioClient->Release();
    if (pDevice) pDevice->Release();
    if (pEnumerator) pEnumerator->Release();
    CoUninitialize();
}

bool Start() {
    if (g_isRecording) return false;

    {
        std::lock_guard<std::mutex> lock(g_bufferMutex);
        g_pcm16kBuffer.clear();
    }

    g_isRecording = true;
    g_captureThread = std::thread(CaptureLoop);
    return true;
}

std::vector<float> Stop() {
    if (!g_isRecording) return {};

    g_isRecording = false;
    if (g_captureThread.joinable()) {
        g_captureThread.join();
    }

    std::lock_guard<std::mutex> lock(g_bufferMutex);
    return g_pcm16kBuffer;
}

bool IsRecording() {
    return g_isRecording;
}

} // namespace AudioCapture