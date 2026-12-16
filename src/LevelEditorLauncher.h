#pragma once

class LevelEditorLauncher {
public:
    enum class State { Idle, Starting, Ready, Canceling, Exited };

    LevelEditorLauncher() = default;
    ~LevelEditorLauncher();
    LevelEditorLauncher(const LevelEditorLauncher&) = delete;
    LevelEditorLauncher& operator=(const LevelEditorLauncher&) = delete;

    // Returns an empty string if the editor process was started.
    const char* Start();
    State Poll();
    bool Cancel();

private:
    void* process{};
    unsigned long processId{};
    State state{State::Idle};
};
