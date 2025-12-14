//
// Created by Reyalpcl on 2025/12/12.
//

#include "Statistics.h"
void Statistics::Initiate() {
    m_InitiateTime = std::chrono::system_clock::now();
}

void Statistics::SwitchTo(int editorIndex) {
    if (m_Current >= 0 && m_Current < m_EditorDurations.size()) {
        const std::chrono::time_point<std::chrono::system_clock> now = std::chrono::system_clock::now();
        m_EditorDurations[m_Current] =
            m_EditorDurations[m_Current] + std::chrono::duration_cast<std::chrono::milliseconds>(now - m_LastStartTime);
    }
    m_Current = editorIndex;
    m_LastStartTime = std::chrono::system_clock::now();
    if (editorIndex >= m_EditorDurations.size()) {
        for (int i = m_EditorDurations.size(); i <= editorIndex; i++) {
            m_EditorDurations.emplace_back(std::chrono::milliseconds(0));
        }
    }
}
void Statistics::Pause() {
    if (m_Current >= 0) {
        std::chrono::time_point<std::chrono::system_clock> now = std::chrono::system_clock::now();
        m_EditorDurations[m_Current] =
            m_EditorDurations[m_Current] + std::chrono::duration_cast<std::chrono::milliseconds>(now - m_LastStartTime);
    }
    m_Current = -1;
}

std::chrono::milliseconds Statistics::GetTotalDuration() const {
    const std::chrono::time_point<std::chrono::system_clock> now = std::chrono::system_clock::now();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now - m_InitiateTime);
}

std::string Statistics::GetLabel(int index) {
    SwitchTo(m_Current);
    long int second;
    if (index < 0) {
        second = GetTotalDuration().count() / 1000;
    } else if (index >= m_EditorDurations.size()) {
        second = 0;
    } else {
        second = m_EditorDurations[index].count() / 1000;
    }
    std::ostringstream oss;
    if (second < 60) {
        oss << second << " s";
        return oss.str();
    }
    long int minute = second / 60;
    if (minute < 60) {
        oss << minute << " min";
        return oss.str();
    }
    long int hour = minute / 60;
    if (hour < 24) {
        oss << hour << " h" << minute % 60 << " min";
        return oss.str();
    }
    long int day = hour / 24;
    oss << day << " d" << hour % 24 << "h";
    return oss.str();
}