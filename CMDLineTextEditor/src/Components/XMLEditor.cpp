#include "XMLEditor.h"
#include "algorithm"

XMLEditor::XMLEditor(const std::string& filePathText, LogMode logMode)
    : Editor(filePathText, logMode)
{
    std::ifstream in(filePathText);
    if (!in.is_open()) {
        std::ofstream out(filePathText);
        if (!out.is_open())
            throw std::runtime_error("Could not open file: " + filePathText);
        out.close();

        in.open(filePathText);;
        if (!in.is_open())
            throw std::runtime_error("Could not open newly created file: " + filePathText);
        m_Data.modified = true;
    }
    std::ostringstream oss;
    oss << in.rdbuf();
    m_Document = XMLDocument(oss.str());

    if (logMode == LogMode::WithLog) {
        m_Document.root->GetAttributes()["log"] = "true";
    }
    const auto& attrib = m_Document.root->GetAttributes();
    if (attrib.find("log") !=  attrib.end()) {
        if (attrib.at("log") == "true" && logMode != LogMode::NoLog) {
            m_Data.logMode = LogMode::WithLog;
        }
    }
    XMLEditor::RegisterCommandHandlingStrategies();
}

void XMLEditor::Save() {
    std::ofstream out(m_FilePath);
    if (!out.is_open()) {
        throw std::runtime_error("Could not open file: " + m_FilePath);
    }
    out << m_Document.ToString();
    out.close();
    m_Data.modified = false;
    Outputer::InfoLn() << "File saved: " << m_FilePath;
}

void XMLEditor::RegisterCommandHandlingStrategies() {
    m_Dispatcher.Register(Command::Type::DeleteElement, BIND(XMLEditor::HandleDeleteElement));
    m_Dispatcher.Register(Command::Type::AppendChild,   BIND(XMLEditor::HandleAppendChild));
    m_Dispatcher.Register(Command::Type::EditId,        BIND(XMLEditor::HandleEditId));
    m_Dispatcher.Register(Command::Type::EditText,      BIND(XMLEditor::HandleEditText));
    m_Dispatcher.Register(Command::Type::InsertBefore,  BIND(XMLEditor::HandleInsertBefore));
    m_Dispatcher.Register(Command::Type::Redo,          BIND(XMLEditor::HandleRedo));
    m_Dispatcher.Register(Command::Type::Undo,          BIND(XMLEditor::HandleUndo));
    m_Dispatcher.Register(Command::Type::XMLTree,       BIND(XMLEditor::HandleXMLTree));
}

bool XMLEditor::HandleUndo(const Command& command) {
    if (m_UndoStack.empty()) {
        Outputer::ErrorLn(command) << "Nothing to undo";
        return false;
    }
    auto snapshot = CreateDataSnapshot();
    m_RedoStack.emplace(std::move(snapshot));
    this->m_Data = m_UndoStack.top()->data;
    this->m_Document = m_UndoStack.top()->document;
    m_UndoStack.pop();
    UpdateTime();
    return true;
}

bool XMLEditor::HandleRedo(const Command& command) {
    if (m_UndoStack.empty()) {
        Outputer::ErrorLn(command) << "Nothing to undo";
        return false;
    }
    auto snapshot = CreateDataSnapshot();
    m_UndoStack.emplace(std::move(snapshot));
    this->m_Data = m_RedoStack.top()->data;
    this->m_Document = m_RedoStack.top()->document;
    m_UndoStack.pop();
    UpdateTime();
    return true;
}

std::string XMLEditor::SerializeToTree(const std::string& prefix ) const {
    TreePrinter<Ref<XMLNode>> printer(
        CreateScope<XMLNodeAccessor>()
    );
    std::ostringstream out;
    Ref<XMLNode> root = m_Document.root;
    Outputer::Out() << m_FilePath << std::endl;
    printer.Serialize(root, out, prefix);
    return out.str();
}

bool XMLEditor::HandleInsertBefore(const Command& command) {
    const auto& args = command.GetArgs();
    auto tagName = args[0];
    auto newId = args[1];
    const auto& targetId = args[2];
    std::string content;
    if (args.size() == 4) {
        content = args[3];
    }
    if (m_Document.HasId(newId)) {
        Outputer::ErrorLn(command) << "ID exists";
        return false;
    }
    const auto node = m_Document.root->GetById(targetId);
    if (!node) {
        Outputer::ErrorLn(command) << "xml node with such id doesn't exist";
        return false;
    }
    const auto& parent = node->GetParent();
    if (parent == nullptr) {
        Outputer::ErrorLn(command) << "attempt to insert before root";
        return false;
    }
    const auto& children = parent->GetChildren();
    const auto newNode = CreateRef<XMLNode>(tagName, newId, content);
    for (int i = 0; i < children.size(); i++) {
        if (children[i]->GetId() == targetId) {
            parent->AddChild(newNode, i);
            break;
        }
    }
    return true;
}
bool XMLEditor::HandleAppendChild(const Command& command) {
    const auto& args = command.GetArgs();
    auto tagName = args[0];
    auto newId = args[1];
    const auto& targetId = args[2];
    std::string content;
    if (args.size() == 4) {
        content = args[3];
    }
    if (m_Document.HasId(newId)) {
        Outputer::ErrorLn(command) << "ID exists";
        return false;
    }
    const auto node = m_Document.root->GetById(targetId);
    if (!node) {
        Outputer::ErrorLn(command) << "xml node with such id doesn't exist";
        return false;
    }
    if (node->HasText()) {
        Outputer::ErrorLn(command) << "attempt to append children to a xml node which already has text content";
        return false;
    }
    const auto newNode = CreateRef<XMLNode>(tagName, newId, content);
    node->AddChild(newNode);
    return true;
}
bool XMLEditor::HandleEditId(const Command& command) {
    const auto& args = command.GetArgs();
    const auto& oldId = args[0];
    const auto& newId = args[1];
    const auto node = m_Document.root->GetById(oldId);
    if (!node) {
        Outputer::ErrorLn(command) << "xml node with such id doesn't exist";
        return false;
    }
    if (m_Document.HasId(newId)) {
        Outputer::ErrorLn(command) << "new id already exists";
        return false;
    }
    if (node->GetParent() == nullptr) {
        Outputer::ErrorLn(command) << "attempt to modify id of the root node";
        return false;
    }
    node->SetId(newId);
    return true;
}
bool XMLEditor::HandleEditText(const Command& command) {
    const auto& args = command.GetArgs();
    const auto& elementId = args[0];
    const auto& newText = args[1];
    XMLNode* node = m_Document.root->GetById(elementId);
    if (!node) {
        Outputer::ErrorLn(command) << "xml node with such id doesn't exist";
        return false;
    }
    if (node->HasChildren() && !newText.empty()) {
        Outputer::ErrorLn(command) << "attempt to add text to a xml node which already has children";
        return false;
    }
    node->SetContent(newText);
    return true;
}
bool XMLEditor::HandleDeleteElement(const Command& command) {
    const auto& args = command.GetArgs();
    const auto& targetId = args[0];
    const auto node = m_Document.root->GetById(targetId);
    if (!node) {
        Outputer::ErrorLn(command) << "xml node with such id doesn't exist";
        return false;
    }
    const auto parent = node->GetParent();
    if (parent == nullptr) {
        Outputer::ErrorLn(command) << "attempt to delete root";
        return false;
    }
    const auto& children = parent->GetChildren();
    for (int i = 0; i < children.size(); i++) {
        if (children[i]->GetId() == targetId) {
            parent->RemoveChild(i);
        }
    }
    return true;
}
bool XMLEditor::HandleXMLTree(const Command& command) {
    Outputer::Out() << SerializeToTree();
    return true;
}