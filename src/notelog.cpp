#include "notelog.h"
#include "speech.h"

#include <windows.h>
#include <wininet.h>
#include <string>
#include <thread>

#pragma comment(lib, "wininet.lib")

namespace NoteLog {

HWND hLogEdit = nullptr;
HWND hInputEdit = nullptr;
HWND hSendButton = nullptr;

constexpr int ID_SEND_BUTTON = 2002;

// ------------------------------------------------------------
// Helpers
// ------------------------------------------------------------

std::string WideToUtf8(const std::wstring& text) {
    if (text.empty()) {
        return "";
    }

    int size = WideCharToMultiByte(
        CP_UTF8,
        0,
        text.c_str(),
        -1,
        nullptr,
        0,
        nullptr,
        nullptr
    );

    if (size <= 1) {
        return "";
    }

    std::string result(size - 1, '\0');

    WideCharToMultiByte(
        CP_UTF8,
        0,
        text.c_str(),
        -1,
        result.data(),
        size,
        nullptr,
        nullptr
    );

    return result;
}

std::wstring Utf8ToWide(const std::string& text) {
    if (text.empty()) {
        return L"";
    }

    int size = MultiByteToWideChar(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        nullptr,
        0
    );

    if (size <= 0) {
        return L"";
    }

    std::wstring result(size, L'\0');

    MultiByteToWideChar(
        CP_UTF8,
        0,
        text.data(),
        static_cast<int>(text.size()),
        result.data(),
        size
    );

    return result;
}

// Basic JSON string escaping.
std::string EscapeJson(const std::string& text) {
    std::string result;
    result.reserve(text.size());

    for (char c : text) {
        switch (c) {
            case '\\':
                result += "\\\\";
                break;

            case '"':
                result += "\\\"";
                break;

            case '\n':
                result += "\\n";
                break;

            case '\r':
                result += "\\r";
                break;

            case '\t':
                result += "\\t";
                break;

            default:
                result += c;
                break;
        }
    }

    return result;
}

// ------------------------------------------------------------
// WinINet HTTP POST
// ------------------------------------------------------------

std::string PostHttpRequest(
    const std::wstring& host,
    INTERNET_PORT port,
    const std::wstring& path,
    const std::string& jsonBody,
    const std::wstring& authHeader
) {
    HINTERNET hSession = InternetOpenW(
        L"CluelyHUD/1.0",
        INTERNET_OPEN_TYPE_PRECONFIG,
        nullptr,
        nullptr,
        0
    );

    if (!hSession) {
        return "";
    }

    HINTERNET hConnect = InternetConnectW(
        hSession,
        host.c_str(),
        port,
        nullptr,
        nullptr,
        INTERNET_SERVICE_HTTP,
        0,
        0
    );

    if (!hConnect) {
        InternetCloseHandle(hSession);
        return "";
    }

    DWORD flags = 0;

    if (port == INTERNET_DEFAULT_HTTPS_PORT) {
        flags |= INTERNET_FLAG_SECURE;
    }

    HINTERNET hRequest = HttpOpenRequestW(
        hConnect,
        L"POST",
        path.c_str(),
        nullptr,
        nullptr,
        nullptr,
        flags,
        0
    );

    if (!hRequest) {
        InternetCloseHandle(hConnect);
        InternetCloseHandle(hSession);
        return "";
    }

    std::wstring headers =
        L"Content-Type: application/json\r\n" +
        authHeader;

    std::string response;

    BOOL result = HttpSendRequestW(
        hRequest,
        headers.c_str(),
        static_cast<DWORD>(headers.length()),
        reinterpret_cast<LPVOID>(
            const_cast<char*>(jsonBody.data())
        ),
        static_cast<DWORD>(jsonBody.size())
    );

    if (result) {
        char buffer[4096];
        DWORD bytesRead = 0;

        while (
            InternetReadFile(
                hRequest,
                buffer,
                sizeof(buffer),
                &bytesRead
            ) &&
            bytesRead > 0
        ) {
            response.append(buffer, bytesRead);
        }
    }

    InternetCloseHandle(hRequest);
    InternetCloseHandle(hConnect);
    InternetCloseHandle(hSession);

    return response;
}

// ------------------------------------------------------------
// Window creation
// ------------------------------------------------------------

void Create(HWND parent, HINSTANCE hInstance) {

    hLogEdit = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD |
        WS_VISIBLE |
        ES_MULTILINE |
        ES_AUTOVSCROLL |
        ES_READONLY |
        WS_VSCROLL,
        10,
        10,
        500,
        300,
        parent,
        nullptr,
        hInstance,
        nullptr
    );

    hInputEdit = CreateWindowExW(
        WS_EX_CLIENTEDGE,
        L"EDIT",
        L"",
        WS_CHILD |
        WS_VISIBLE |
        ES_AUTOHSCROLL,
        10,
        320,
        400,
        30,
        parent,
        reinterpret_cast<HMENU>(
            static_cast<INT_PTR>(ID_INPUT_EDIT)
        ),
        hInstance,
        nullptr
    );

    hSendButton = CreateWindowExW(
        0,
        L"BUTTON",
        L"Send",
        WS_CHILD |
        WS_VISIBLE |
        BS_PUSHBUTTON,
        420,
        320,
        90,
        30,
        parent,
        reinterpret_cast<HMENU>(
            static_cast<INT_PTR>(ID_SEND_BUTTON)
        ),
        hInstance,
        nullptr
    );
}

// ------------------------------------------------------------
// Log output
// ------------------------------------------------------------

void AppendEntry(const std::wstring& text) {

    if (!hLogEdit) {
        return;
    }

    std::wstring line = text + L"\r\n";

    int length = GetWindowTextLengthW(hLogEdit);

    SendMessageW(
        hLogEdit,
        EM_SETSEL,
        static_cast<WPARAM>(length),
        static_cast<LPARAM>(length)
    );

    SendMessageW(
        hLogEdit,
        EM_REPLACESEL,
        FALSE,
        reinterpret_cast<LPARAM>(line.c_str())
    );
}

// ------------------------------------------------------------
// Gemini
// ------------------------------------------------------------

void QueryGemini(const std::string& promptUtf8) {

    std::thread([promptUtf8]() {

        // Replace this with your Gemini API key.
        const std::string apiKey =
            "YOUR_GEMINI_API_KEY";

        if (apiKey == "YOUR_GEMINI_API_KEY") {
            AppendEntry(
                L"Gemini: API key has not been configured."
            );
            return;
        }

        std::wstring path =
            L"/v1beta/models/gemini-1.5-flash:generateContent?key=";

        path += std::wstring(
            apiKey.begin(),
            apiKey.end()
        );

        std::string escapedPrompt =
            EscapeJson(promptUtf8);

        std::string jsonBody =
            "{\"contents\":[{\"parts\":[{\"text\":\"" +
            escapedPrompt +
            "\"}]}]}";

        std::string response = PostHttpRequest(
            L"generativelanguage.googleapis.com",
            INTERNET_DEFAULT_HTTPS_PORT,
            path,
            jsonBody
        );

        if (response.empty()) {
            AppendEntry(
                L"Gemini: No response received."
            );
            return;
        }

        std::wstring wResponse =
            Utf8ToWide(response);

        AppendEntry(
            L"Gemini: " + wResponse
        );

    }).detach();
}

// ------------------------------------------------------------
// Fable / local server
// ------------------------------------------------------------

void QueryFable(const std::string& promptUtf8) {

    std::thread([promptUtf8]() {

        std::string escapedPrompt =
            EscapeJson(promptUtf8);

        std::string jsonBody =
            "{\"prompt\":\"" +
            escapedPrompt +
            "\"}";

        std::string response = PostHttpRequest(
            L"localhost",
            8000,
            L"/v1/chat",
            jsonBody
        );

        if (response.empty()) {
            AppendEntry(
                L"Fable: No response received."
            );
            return;
        }

        std::wstring wResponse =
            Utf8ToWide(response);

        AppendEntry(
            L"Fable: " + wResponse
        );

    }).detach();
}

// ------------------------------------------------------------
// Send user prompt to both agents
// ------------------------------------------------------------

void ProcessUserInput(
    const std::wstring& promptW
) {
    std::string promptUtf8 =
        WideToUtf8(promptW);

    if (promptUtf8.empty()) {
        return;
    }

    QueryGemini(promptUtf8);
    QueryFable(promptUtf8);
}

// ------------------------------------------------------------
// Existing local Ollama-style AI
// ------------------------------------------------------------

void QueryLocalAI(const std::wstring& prompt) {

    std::thread([prompt]() {

        std::string utf8Prompt =
            WideToUtf8(prompt);

        std::string jsonBody =
            "{\"model\":\"llama3\","
            "\"prompt\":\"" +
            EscapeJson(utf8Prompt) +
            "\",\"stream\":false}";

        std::string response = PostHttpRequest(
            L"localhost",
            11434,
            L"/api/generate",
            jsonBody
        );

        if (response.empty()) {
            AppendEntry(
                L"AI: Could not connect to local server."
            );
            return;
        }

        std::wstring wResponse =
            Utf8ToWide(response);

        AppendEntry(
            L"AI: " + wResponse
        );

    }).detach();
}

// ------------------------------------------------------------
// Button command
// ------------------------------------------------------------

void HandleCommand(
    HWND hwnd,
    WPARAM wParam,
    LPARAM lParam
) {
    if (LOWORD(wParam) != ID_SEND_BUTTON) {
        return;
    }

    wchar_t buffer[512] = {};

    GetWindowTextW(
        hInputEdit,
        buffer,
        ARRAYSIZE(buffer)
    );

    if (buffer[0] == L'\0') {
        return;
    }

    std::wstring userMsg =
        L"You: ";

    userMsg += buffer;

    AppendEntry(userMsg);

    // Send to Gemini + Fable.
    ProcessUserInput(buffer);

    // Keep the existing local AI if you want all three
    // services to receive the prompt.
    // QueryLocalAI(buffer);

    SetWindowTextW(
        hInputEdit,
        L""
    );
}

} // namespace NoteLog