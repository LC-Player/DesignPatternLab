// Editor.h

#pragma once
#include <stack>
#include <string>
#include <vector>

#include "Command.h"
#include "Editor.h"

struct TextEditorUndoPayload {
    EditorData data;
    std::vector<std::string> lines;
};

class TextEditor : public Editor {
public:
    TextEditor() = delete;
    explicit TextEditor(const std::string& filePathText, LogMode logMode = LogMode::None);

    void Save() override;

    const std::vector<std::string>& GetLines() const { return m_Lines; }
    Scope<TextEditorUndoPayload> CreateDataSnapshot() const {
        auto payload = CreateScope<TextEditorUndoPayload>();
        payload->data = this->m_Data;
        payload->lines = m_Lines;
        return payload;
    }
    friend class TextEditorModificationScope;

    virtual std::string GetTextToCheck() const override {
        std::ostringstream oss;
        for (const auto& line : m_Lines) {
            oss << line << "\n";
        }
        return oss.str();
    }

protected:
    void RegisterCommandHandlingStrategies() override;

private:
    bool HandleUndo    (const Command& command) override;
    bool HandleRedo    (const Command& command) override;
    bool HandleShow    (const Command& command);
    bool HandleAppend  (const Command& command);
    bool HandleInsert  (const Command& command);
    bool HandleDelete  (const Command& command);
    bool HandleReplace (const Command& command);
    bool GetAndValidateLineColRange(const Command& command, int& lineIndex, int& col) const;
    void Insert(int lineIndex, int col, const std::vector<std::string>::value_type& raw);

    std::vector<std::string> m_Lines;
    std::stack<Scope<TextEditorUndoPayload>> m_UndoStack;
    std::stack<Scope<TextEditorUndoPayload>> m_RedoStack;
};


class TextEditorModificationScope {
public:
    explicit TextEditorModificationScope(TextEditor* editor)
        : m_Editor(editor), m_Data(editor->CreateDataSnapshot()) {}
    ~TextEditorModificationScope() {
        m_Editor->m_RedoStack = {};
        m_Editor->m_Data.modified = true;
        m_Editor->UpdateTime();
        m_Editor->m_UndoStack.push(std::move(m_Data));
    }
private:
    TextEditor* m_Editor;
    Scope<TextEditorUndoPayload> m_Data;
};

#define TEXT_MODIFICATION_SCOPE auto _editorModificationScope##__LINE__ = TextEditorModificationScope(this);