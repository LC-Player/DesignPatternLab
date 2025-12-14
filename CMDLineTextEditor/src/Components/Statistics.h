#pragma once
#include <chrono>
#include <vector>
#include <string>
#include <sstream>
class Statistics {
public:
    Statistics() = default;
    ~Statistics() = default;
    void Initiate();
    void SwitchTo(int editorIndex);
    void Pause();
    const std::vector<std::chrono::milliseconds>& GetEditorDuration() const { return m_EditorDurations; }
    std::chrono::milliseconds GetTotalDuration() const;
    std::string GetLabel(int index);

private:
    int m_Current = -1;
    std::chrono::system_clock::time_point m_InitiateTime;
    std::chrono::system_clock::time_point m_LastStartTime;
    std::vector<std::chrono::milliseconds> m_EditorDurations;
};