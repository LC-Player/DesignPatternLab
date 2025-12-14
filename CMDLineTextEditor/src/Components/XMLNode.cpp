#include "XMLNode.h"

static std::string& trim(std::string &s)
{
    if (s.empty()) {
        return s;
    }

    s.erase(0,s.find_first_not_of(" \t\n"));
    s.erase(s.find_last_not_of(" \t\n") + 1);
    return s;
}

Ref<XMLNode> XMLNode::CreateByText(std::string& _content) {

    std::string content = _content;
    trim(content);
    if (content.empty()) return nullptr;

    Ref<XMLNode> newNode = CreateRef<XMLNode>();
    newNode->label = "";
    newNode->content = "";
    newNode->id = "";

    // -------------------------
    // 1. 解析开始标签：<label ...>
    // -------------------------
    if (content[0] != '<') return nullptr;

    size_t lt = 1; // skip '<'

    // 标签名结束位置应是 空格 或 '>'
    size_t spacePos = content.find(' ', lt);
    size_t gtPos = content.find('>', lt);
    if (gtPos == std::string::npos) return nullptr;

    size_t labelEnd = (spacePos == std::string::npos ? gtPos : std::min(spacePos, gtPos));

    std::string label = content.substr(lt, labelEnd - lt);
    if (label.empty()) return nullptr;
    newNode->label = label;

    // -------------------------
    // 2. 若为 <label> 无属性
    // -------------------------
    size_t attrsStart = content.find_first_not_of(" ", labelEnd);
    if (attrsStart == std::string::npos) return nullptr;

    size_t startTagEnd = content.find('>', attrsStart);
    if (startTagEnd == std::string::npos) return nullptr;

    if (attrsStart == startTagEnd) {
        return nullptr;
    } else {
        // -------------------------
        // 3. 解析属性 key="value"
        // -------------------------
        std::string attribText = content.substr(attrsStart, startTagEnd - attrsStart);
        trim(attribText);

        size_t pos = 0;
        bool idFound = false;

        while (pos < attribText.size()) {

            // key
            size_t keyEnd = attribText.find('=', pos);
            if (keyEnd == std::string::npos) break;

            std::string key = attribText.substr(pos, keyEnd - pos);
            trim(key);
            if (key.empty()) return nullptr;

            // value: start quote
            size_t quote1 = attribText.find('"', keyEnd);
            if (quote1 == std::string::npos) return nullptr;

            size_t quote2 = attribText.find('"', quote1 + 1);
            if (quote2 == std::string::npos) return nullptr;

            std::string value = attribText.substr(quote1 + 1, quote2 - quote1 - 1);

            if (key == "id") {
                if (idFound || value.empty()) return nullptr;
                idFound = true;
                newNode->id = value;
            } else {
                newNode->attributes[key] = value;
            }

            pos = attribText.find_first_not_of(" ", quote2 + 1);
            if (pos == std::string::npos) break;
        }
    }

    // -------------------------
    // 4. 解析结束标签 </label>
    // -------------------------
    std::string endTag = "</" + label + ">";
    size_t endPos = content.rfind(endTag);
    if (endPos == std::string::npos) return nullptr;

    // 内容区
    size_t contentsBegin = startTagEnd + 1;
    size_t contentsEnd = endPos - 1;

    if (contentsBegin > contentsEnd) return newNode;

    std::string inner = content.substr(contentsBegin, contentsEnd - contentsBegin + 1);
    trim(inner);
    if (inner.empty()) return newNode;

    // -------------------------
    // 5. 判断是否含子节点（看有没有 '<'）
    // -------------------------
    if (inner.find('<') == std::string::npos) {
        // plain text
        newNode->content = inner;
        return newNode;
    }

    // -------------------------
    // 6. 解析所有子节点
    //    （寻找 子标签 的精确范围）
    // -------------------------
    size_t pos = 0;
    while (true) {
        size_t childStart = inner.find('<', pos);
        if (childStart == std::string::npos) break;

        // 找子标签名
        size_t nameStart = childStart + 1;
        size_t nameEnd = inner.find_first_of(" >", nameStart);
        if (nameEnd == std::string::npos) return nullptr;
        std::string childLabel = inner.substr(nameStart, nameEnd - nameStart);

        // 找结束标签
        std::string childEndTag = "</" + childLabel + ">";
        size_t endTagPos = inner.find(childEndTag, nameEnd);
        if (endTagPos == std::string::npos) return nullptr;

        // 完整子节点文本
        size_t childEnd = endTagPos + childEndTag.size() - 1;
        std::string childContent = inner.substr(childStart, childEnd - childStart + 1);

        auto child = CreateByText(childContent);
        if (!child) return nullptr;
        newNode->AddChild(child);

        pos = childEnd + 1;
    }

    return newNode;
}


bool XMLNode::HasId(const std::string& _id) const {
    if (this->id == _id) {
        return true;
    }
    if (HasText()) {
        return false;
    }
    for (const auto& child : this->children) {
        if (child->HasId(_id))
            return true;
    }
    return false;
}

Ref<XMLNode> XMLNode::Clone() const {
    Ref<XMLNode> clonedNode = CreateRef<XMLNode>();

    clonedNode->label = this->label;
    clonedNode->id = this->id;
    clonedNode->attributes = this->attributes;
    clonedNode->content = this->content;

    clonedNode->children.reserve(this->children.size());
    for (const auto& child : this->children) {
        if (child) {
            auto clonedChild = child->Clone();
            clonedChild->parent = clonedNode;
            clonedNode->children.push_back(clonedChild);
        } else {
            clonedNode->children.push_back(nullptr);
        }
    }
    return clonedNode;
}

void XMLNode::ToStringStream(std::ostringstream& out, const int depth, const bool pretty) const {
    std::string indent(pretty ? depth * 4 : 0, ' ');
    std::string newline = pretty ? "\n" : "";

    out << indent << "<" << label;

    if (!id.empty()) {
        out << " id=\"" << id << "\"";
    }

    for (const auto& [key, value] : attributes) {
        if (key == "id") continue;
        out << " " << key << "=\"" << value << "\"";
    }
    out << ">";

    if (HasText()) {
        out << content;
    } else {
        out << newline;
        for (const auto& child : children) {
            child->ToStringStream(out, depth+1, pretty);
        }
        out << indent;
    }
    out << "</" << label << ">" << newline;
}

XMLNode* XMLNode::GetById(const std::string& _id) {
    if (this->id == _id) {
        return this;
    }
    if (HasText()) {
        return nullptr;
    }
    for (const auto& child : this->children) {
        const auto result = child->GetById(_id);
        if (result) {
            return result;
        }
    }
    return nullptr;
}

XMLDocument::XMLDocument(const std::string& fileContent) {
    std::string content = fileContent;
    trim(content);
    if (content.empty()) {
        this->root = CreateRef<XMLNode>("root", "root");
        return;
    }
    auto firstLineEnd = content.find("?>");
    if (firstLineEnd == std::string::npos) {
        throw std::runtime_error("not a valid XML file");
    }
    content = content.substr(firstLineEnd + 2);
    trim(content);
    this->root = XMLNode::CreateByText(content);
    if (root == nullptr) {
        throw std::runtime_error("not a valid XML file");
    }
}

std::string XMLDocument::ToString() const {
    if (!root) return "";

    std::ostringstream oss;
    constexpr bool pretty = true;

    oss << R"(<?xml version="1.0" encoding="UTF-8"?>)" << (pretty ? "\n" : "");
    root->ToStringStream(oss, 0, pretty);
    return oss.str();
}
