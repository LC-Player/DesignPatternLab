// CommandExecuting.h

#pragma once

#include <Command.h>
#include <functional>
#include <utility>

enum class ExecutorType {
    None,
    Workspace, Editor
};

#define BIND(x) std::bind(&x, this, std::placeholders::_1)

inline ExecutorType GetExecutorFromType(const Command::Type type) {
    if (type == Command::Type::None) {
        return ExecutorType::None;
    }
    return (Command::Type::WorkspaceCommandBegin < type && type < Command::Type::WorkspaceCommandEnd) ? ExecutorType::Workspace :
        ((Command::Type::EditorCommandBegin < type && type < Command::Type::EditorCommandEnd) ? ExecutorType::Editor :
            ExecutorType::None);
}


// inherited by Workspace and Editor
class CommandExecutor
{
public:
    virtual ~CommandExecutor() = default;
    virtual void Handle(const Command& command) = 0;
protected:
    virtual void RegisterCommandHandlingStrategies() = 0;
};

template<typename T>
class CommandDispatcher {
public:
    using Strategy = std::function<bool(const Command&)>;
    void Register(const Command::Type type, Strategy strategy) {
        m_Strategies[type] = std::move(strategy);
    }
    bool Dispatch(T* obj, const Command& command) {
        const auto it = m_Strategies.find(command.GetType());
        if (it == m_Strategies.end()) {
            throw std::runtime_error("unknown command");
        }
        return (it->second)(command);
    }
private:
    std::unordered_map<Command::Type, Strategy> m_Strategies;
};

#define DECL_HANDLER(x) bool x (const Command& command)