#pragma once
#include <stack>
#include <string>
#include <unordered_map>
#include <vector>

#include "Core.h"
#include "Command.h"
#include "Editor.h"
#include "XMLNode.h"

struct XMLEditorUndoPayload {
    EditorData data;
    XMLDocument document;
};


class XMLEditor : public Editor {
public:
    XMLEditor() = delete;
    explicit XMLEditor(const std::string& filePathText, LogMode logMode = LogMode::None);

    void Save() override;

    const XMLDocument& GetDocument() const { return m_Document; }
    Scope<XMLEditorUndoPayload> CreateDataSnapshot() const {
        auto payload = CreateScope<XMLEditorUndoPayload>();
        payload->data = this->m_Data;
        payload->document = m_Document;
        return payload;
    }
    friend class XMLEditorModificationScope;

    virtual std::string GetTextToCheck() const override {
        return m_Document.ToString();
    }

protected:
    void RegisterCommandHandlingStrategies() override;

private:
    bool HandleUndo    (const Command& command) override;
    bool HandleRedo    (const Command& command) override;

    std::string SerializeToTree(const std::string& prefix = "") const;

    DECL_HANDLER(HandleInsertBefore);
    DECL_HANDLER(HandleAppendChild);
    DECL_HANDLER(HandleEditId);
    DECL_HANDLER(HandleEditText);
    DECL_HANDLER(HandleDeleteElement);
    DECL_HANDLER(HandleXMLTree);

    XMLDocument m_Document;
    std::stack<Scope<XMLEditorUndoPayload>> m_UndoStack;
    std::stack<Scope<XMLEditorUndoPayload>> m_RedoStack;
};


class XMLEditorModificationScope {
public:
    explicit XMLEditorModificationScope(XMLEditor* editor)
        : m_Editor(editor), m_Data(editor->CreateDataSnapshot()) {}
    ~XMLEditorModificationScope() {
        m_Editor->m_RedoStack = {};
        m_Editor->m_Data.modified = true;
        m_Editor->UpdateTime();
        m_Editor->m_UndoStack.push(std::move(m_Data));
    }
private:
    XMLEditor* m_Editor;
    Scope<XMLEditorUndoPayload> m_Data;
};

#define XML_MODIFICATION_SCOPE auto _editorModificationScope##__LINE__ = XMLditorModificationScope(this);