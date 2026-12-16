#include "LevelEditorLauncher.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <filesystem>
#include <string>

namespace {
    BOOL CALLBACK FindEditorWindow(HWND window, LPARAM data) {
        auto& processId = *reinterpret_cast<DWORD*>(data);
        DWORD ownerId{};
        GetWindowThreadProcessId(window, &ownerId);
        if (ownerId != processId || !IsWindowVisible(window) || GetWindow(window, GW_OWNER)) {
            return TRUE;
        }
        processId = 0;
        return FALSE;
    }
}
#endif

LevelEditorLauncher::~LevelEditorLauncher() {
#if defined(_WIN32)
    if (process) CloseHandle(process);
#endif
}

const char* LevelEditorLauncher::Start() {
#if defined(_WIN32)
    Poll();
    if (process) return "The level editor is already open.";

    namespace fs = std::filesystem;
    std::wstring gamePath(32768, L'\0');
    const DWORD length = GetModuleFileNameW(nullptr, gamePath.data(), static_cast<DWORD>(gamePath.size()));
    if (length == 0 || length >= gamePath.size()) {
        return "Could not locate the game executable.";
    }
    gamePath.resize(length);
    const fs::path gameFolder = fs::path(gamePath).parent_path();

    const std::array<fs::path, 3> editorFolders{
        gameFolder,
        gameFolder.parent_path() / "LevelEditor",
        gameFolder.parent_path().parent_path() / "LevelEditor"
    };
    for (const fs::path& folder : editorFolders) {
        const fs::path executable = folder / "LevelEditor.exe";
        std::error_code error;
        if (!fs::is_regular_file(executable, error)) continue;

        STARTUPINFOW startup{};
        startup.cb = sizeof(startup);
        PROCESS_INFORMATION child{};
        if (!CreateProcessW(executable.c_str(), nullptr, nullptr, nullptr, FALSE, 0,
                nullptr, folder.c_str(), &startup, &child)) {
            return "Could not launch the level editor.";
        }
        CloseHandle(child.hThread);
        process = child.hProcess;
        processId = child.dwProcessId;
        state = State::Starting;
        return "";
    }
    return "Level editor not found. Build the LevelEditor target first.";
#else
    return "The level editor is available on Windows.";
#endif
}

LevelEditorLauncher::State LevelEditorLauncher::Poll() {
#if defined(_WIN32)
    if (!process) return state;
    if (WaitForSingleObject(process, 0) == WAIT_OBJECT_0) {
        CloseHandle(process);
        process = nullptr;
        state = state == State::Canceling ? State::Idle : State::Exited;
    } else if (state == State::Starting) {
        DWORD pendingId = processId;
        EnumWindows(FindEditorWindow, reinterpret_cast<LPARAM>(&pendingId));
        if (pendingId == 0) state = State::Ready;
    }
#endif
    return state;
}

bool LevelEditorLauncher::Cancel() {
#if defined(_WIN32)
    if (Poll() != State::Starting) return true;
    if (TerminateProcess(process, ERROR_CANCELLED)) {
        state = State::Canceling;
        return true;
    }
    return Poll() != State::Starting;
#else
    return true;
#endif
}
