#pragma once
#include <filesystem>
#include <string>
#include "Core.h"
#include "CommandDispatcher.h"
#include "Logging.h"
#include "Outputer.h"

enum class EditorType {
    TextEditor,
    XMLEditor,
};

enum class LogMode{
    None,
    WithLog,
    NoLog,
};

struct EditorData {
    bool modified = false;
    LogMode logMode = LogMode::None;
};

class Editor : public CommandExecutor {
public:
    Editor() = default;
    ~Editor() override = default;
    Editor(const std::string& filePathText, LogMode logMode = LogMode::None)
        : m_FilePath(filePathText)
    {
        const std::filesystem::path fp(m_FilePath);
        if (!std::filesystem::exists(fp.parent_path())) {
            std::filesystem::create_directories(fp.parent_path());
        }
        if (!std::filesystem::is_directory(fp.parent_path())) {
            throw std::runtime_error("The parent directory of `" + filePathText + "` is an existing file");
        }
        m_Data.modified = false;
        if (logMode != LogMode::None) {
            m_Data.logMode = logMode;
        }
        auto loggingPath = fp.parent_path().string() + "/." + fp.filename().string() + ".log";
        m_Logger = CreateRef<Logger>(loggingPath);
    }
    void Handle(const Command& command) override {
        bool success = false;
        try {
            success = m_Dispatcher.Dispatch(this, command);
            if (success && m_Data.logMode == LogMode::WithLog) {
                m_Logger->Log(command);
            }
        } catch (const std::exception& e) {
            Outputer::ErrorLn(command) << "command not handled in editor: " << e.what();
        }

    }

    virtual void Save() = 0;
    virtual std::string GetTextToCheck() const = 0;
    void UpdateTime() {
        m_LastTime = std::chrono::system_clock::now();
    }

    void AskSaving() {
        if (m_Data.modified) {
            Outputer::InfoLn() << "File `" << m_FilePath << "` has been modified. Save before Closing?(y/n)";
            std::string input;
            std::getline(std::cin, input);
            if (input.at(0) != 'n' && input.at(0) != 'N') {
                Save();
            }
        }
    }

    const std::string& GetFilePath() { return m_FilePath; }
    const std::chrono::time_point<std::chrono::system_clock>& GetLastTime() const { return m_LastTime; }
    LogMode GetLogMode() const { return m_Data.logMode; }
    const Ref<Logger>& GetLogger() const { return m_Logger; }
    void SetLogMode(LogMode m) { m_Data.logMode = m; }
    bool IsModified() const { return m_Data.modified; }
    void SetModified(bool m) { m_Data.modified = m; }

protected:
    void RegisterCommandHandlingStrategies() override = 0;
    virtual bool HandleUndo (const Command& command) = 0;
    virtual bool HandleRedo (const Command& command) = 0;
    CommandDispatcher<Editor> m_Dispatcher;
    std::string m_FilePath;
    EditorData m_Data;
    std::chrono::time_point<std::chrono::system_clock> m_LastTime;
    Ref<Logger> m_Logger;
};
