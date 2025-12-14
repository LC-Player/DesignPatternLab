#include "TextEditor.h"

#include <cassert>
#include <filesystem>
#include <fstream>

#include "Editor.h"
#include "Outputer.h"

//////////////////////
// helper functions //
//////////////////////

static std::pair<int, int> ParseRange(const std::string& range) {
    const auto seperator = range.find(':');
    if (seperator == std::string::npos) {
        throw std::invalid_argument("Invalid range");
    }
    return {std::stoi(range.substr(0, seperator)), std::stoi(range.substr(seperator+1))};
}

static std::vector<std::string> ParseLineBreaks(const std::string& line, const std::string& seperator = "\\n") {
    size_t start = 0, end = 0;
    std::vector<std::string> result;
    while (true) {
        end = line.find(seperator, start);
        if (end == std::string::npos) {
            result.emplace_back(line.substr(start));
            return result;
        }
        result.emplace_back(line.substr(start, end - start));
        start = end + seperator.length();
    }
}

/////////////
// methods //
/////////////

TextEditor::TextEditor(const std::string& filePathText, LogMode logMode)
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
    for (std::string line; std::getline(in, line); ) {
        m_Lines.push_back(line);
    }
    if (!m_Lines.empty()) {
        if (m_Lines[0] == "# log") {
            m_Data.logMode = LogMode::WithLog;
        }
    }
    if (logMode != LogMode::None) {
        m_Data.logMode = logMode;
    }
    if (logMode == LogMode::WithLog) {
        if (m_Lines.empty()) m_Lines.emplace_back("# log");
        else m_Lines[0] = m_Lines[0];
    }
    TextEditor::RegisterCommandHandlingStrategies();
}

void TextEditor::RegisterCommandHandlingStrategies() {
    m_Dispatcher.Register(Command::Type::Append,  BIND(TextEditor::HandleAppend));
    m_Dispatcher.Register(Command::Type::Insert,  BIND(TextEditor::HandleInsert));
    m_Dispatcher.Register(Command::Type::Delete,  BIND(TextEditor::HandleDelete));
    m_Dispatcher.Register(Command::Type::Replace, BIND(TextEditor::HandleReplace));
    m_Dispatcher.Register(Command::Type::Show,    BIND(TextEditor::HandleShow));
    m_Dispatcher.Register(Command::Type::Undo,    BIND(TextEditor::HandleUndo));
    m_Dispatcher.Register(Command::Type::Redo,    BIND(TextEditor::HandleRedo));
}

bool TextEditor::HandleShow(const Command& command) {
    int from = 0, to = static_cast<int>(m_Lines.size()) - 1;
    if (!command.GetArgs().empty()) {
        try {
            auto rangeStr = command.GetArgs()[0];
            auto r = ParseRange(rangeStr);
            from = r.first - 1;
            to = r.second - 1;
        } catch (const std::exception&) {
            Outputer::ErrorLn(command) << "Invalid range format";
            return false;
        }

        if (from < 0 || to < 0 || from >= m_Lines.size() || to >= m_Lines.size()) {
            Outputer::ErrorLn(command) << "Range out of bounds";
            return false;
        }
        if (from > to) {
            std::swap(from, to);
        }
    }

    for (int i = std::max(0, from); i < m_Lines.size() && i <= to; i++) {
        Outputer::Out() << m_Lines[i] << '\n';
    }
    return true;
}

bool TextEditor::HandleAppend(const Command& command) {
    TEXT_MODIFICATION_SCOPE;
    m_Lines.emplace_back(command.GetArgs()[0]);
    m_Data.modified = true;
    return true;
}

bool TextEditor::HandleInsert(const Command& command) {
    int lineIndex;
    int col;
    if (!GetAndValidateLineColRange(command, lineIndex, col)) return false;
    const auto& text = command.GetArgs()[1];
    TEXT_MODIFICATION_SCOPE;
    Insert(lineIndex, col, text);
    return true;
}

bool TextEditor::HandleDelete(const Command& command) {
    int lineIndex;
    int col;
    if (!GetAndValidateLineColRange(command, lineIndex, col)) return false;
    auto& lineText = m_Lines[lineIndex];
    int len = 0;
    try {
        len = std::stoi(command.GetArgs()[1]);
    } catch (const std::exception&) {
        Outputer::ErrorLn(command) << "Invalid length";
        return false;
    }
    if (static_cast<int>(lineText.size()) - col - len < 0) {
        Outputer::ErrorLn(command) << "Deleted part beyond the end of the line";
        return false;
    }
    TEXT_MODIFICATION_SCOPE;
    lineText.erase(lineText.begin() + col, lineText.begin() + col + len);
    return true;
}

bool TextEditor::HandleReplace(const Command& command) {
    int lineIndex;
    int col;
    if (!GetAndValidateLineColRange(command, lineIndex, col)) return false;
    auto& lineText = m_Lines[lineIndex];
    int len = 0;
    try {
        len = std::stoi(command.GetArgs()[1]);
    } catch (const std::exception&) {
        Outputer::ErrorLn(command) << "Invalid length";
        return false;
    }
    if (static_cast<int>(lineText.size()) - col - len < 0) {
        Outputer::ErrorLn(command) << "Replaced part beyond the end of the line";
        return false;
    }
    TEXT_MODIFICATION_SCOPE;
    lineText.erase(lineText.begin() + col, lineText.begin() + col + len);
    Insert(lineIndex, col, command.GetArgs()[2]);
    return true;
}

bool TextEditor::HandleUndo (const Command& command) {
    if (m_UndoStack.empty()) {
        Outputer::ErrorLn(command) << "Nothing to undo";
        return false;
    }
    auto snapshot = CreateDataSnapshot();
    m_RedoStack.emplace(std::move(snapshot));
    this->m_Data = m_UndoStack.top()->data;
    this->m_Lines = m_UndoStack.top()->lines;
    m_UndoStack.pop();
    UpdateTime();
    return true;
}
bool TextEditor::HandleRedo (const Command& command) {
    if (m_RedoStack.empty()) {
        Outputer::ErrorLn(command) << "Nothing to redo";
        return false;
    }
    auto snapshot = CreateDataSnapshot();
    m_UndoStack.emplace(std::move(snapshot));
    this->m_Data = m_RedoStack.top()->data;
    this->m_Lines = m_RedoStack.top()->lines;
    m_RedoStack.pop();
    UpdateTime();
    return true;
}

bool TextEditor::GetAndValidateLineColRange(const Command& command, int& lineIndex, int& col) const {
    std::pair<int, int> range;
    try {
        range = ParseRange(command.GetArgs()[0]);
    } catch (const std::exception&) {
        Outputer::ErrorLn(command) << "Invalid range format";
        return false;
    }
    lineIndex = range.first - 1;
    col = range.second - 1;
    if (lineIndex < 0 || lineIndex >= m_Lines.size()) {
        Outputer::ErrorLn(command) << "Line out of bounds";
        return false;
    }
    auto& lineText = m_Lines[lineIndex];
    if (col < 0 || col > lineText.size()) {
        Outputer::ErrorLn(command) << "Column out of bounds";
        return false;
    }
    return true;
}

void TextEditor::Insert(int lineIndex, int col, const std::string& raw) {
    auto inserted = ParseLineBreaks(raw);
    const auto lineText = m_Lines[lineIndex];
    const auto prefix = lineText.substr(0, col), suffix = lineText.substr(col);
    assert(!inserted.empty());
    if (inserted.size() == 1) {
        m_Lines[lineIndex] = prefix + inserted[0] + suffix;
    }
    else {
        std::vector<std::string> lineReplacement;
        lineReplacement.reserve(inserted.size());
        for (int i = 0; i < inserted.size(); i++) {
            if (i == 0) {
                lineReplacement.emplace_back(prefix + inserted[i]);
            } else if (i == inserted.size() - 1) {
                lineReplacement.emplace_back(inserted[i] + suffix);
            } else {
                lineReplacement.emplace_back(inserted[i]);
            }
        }
        m_Lines.erase(m_Lines.begin() + lineIndex);
        m_Lines.insert(m_Lines.begin() + lineIndex, lineReplacement.begin(), lineReplacement.end());
    }
}

void TextEditor::Save() {
    std::ofstream out(m_FilePath);
    if (!out.is_open()) {
        throw std::runtime_error("Could not open file: " + m_FilePath);
    }
    for (const auto& line : m_Lines) {
        out << line << std::endl;
    }
    out.close();
    m_Data.modified = false;
    Outputer::InfoLn() << "File saved: " << m_FilePath;
}