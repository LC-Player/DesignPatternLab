#pragma once
#include <string>
#include <unordered_map>
#include <vector>

#include "Core.h"
#include "TreeDrawer.h"
struct XMLNode : std::enable_shared_from_this<XMLNode> {
private:
    std::vector<Ref<XMLNode>> children;
    std::weak_ptr<XMLNode> parent;
    std::string label;
    std::string id;
    std::unordered_map<std::string, std::string> attributes;
    std::string content;
public:
    friend struct XMLDocument;
    inline XMLNode() = default;
    static Ref<XMLNode> CreateByText(std::string& _content);
    inline XMLNode(const std::string& _label, const std::string& _id, const std::string& _content = "")
        : label(_label), id(_id), content(_content) {}

    inline const std::vector<Ref<XMLNode>>& GetChildren() const { return children; }
    inline const std::string& GetLabel() const { return label; }
    inline const std::string& GetId() const { return id; }
    inline void SetId(const std::string& _id) { id = _id; }
    inline const std::string& GetContent() const { return content; }
    inline const std::unordered_map<std::string, std::string>& GetAttributes() const { return attributes; }
    inline std::unordered_map<std::string, std::string>& GetAttributes() { return attributes; }
    inline void SetContent(const std::string& _content) {
        if (HasChildren()) {
            throw std::runtime_error("attempt to add text to a xml node which already has children");
        }
        this->content = _content;
    }
    inline bool HasText() const {
        return !content.empty();
    }

    inline bool HasChildren() const {
        return !children.empty();
    }

    bool HasId(const std::string& _id) const;

    Ref<XMLNode> Clone() const;

    void ToStringStream(std::ostringstream& out, int depth = 0, bool pretty = true) const;

    inline void RemoveChild(int index) {
        children.erase(children.begin() + index);
    }
    void AddChild(const Ref<XMLNode>& child) {
        if (!child)
            return;
        child->parent = shared_from_this();
        children.push_back(child);
    }

    void AddChild(const Ref<XMLNode>& child, int index) {
        if (!child)
            return;
        child->parent = shared_from_this();
        children.insert(children.begin() + index, child);
    }

    XMLNode* GetById(const std::string& _id);

    Ref<XMLNode> GetParent() const {
        if (auto sp = parent.lock()) {
            return sp;
        } else {
            return nullptr;
        }
    }

    std::string GetDisplayLabel() const {
        auto text = label + " [id=\"" + id + "\"";
        for (const auto& [fst, snd] : attributes) {
            text += " " + fst + "=\"" + snd + "\"";
        }
        text += "] \n" + content;
        return text;
    }
};

struct XMLDocument {
    XMLDocument() {
        this->root = CreateRef<XMLNode>("root", "root");
    }
    explicit XMLDocument(const std::string& fileContent);
    XMLDocument(const std::string& label, const std::string& id) {
        this->root = CreateRef<XMLNode>();
        root->label = label;
        root->id = id;
    }
    ~XMLDocument() = default;
    XMLDocument(const XMLDocument& other) {
        this->root = other.root ? other.root->Clone() : nullptr;
    }

    XMLDocument& operator=(XMLDocument other) {
        if (this != &other) {
            this->root = other.root ? other.root->Clone() : nullptr;
        }
        return *this;
    }
    inline bool HasId(const std::string& id) const {
        return root->HasId(id);
    }

    std::string ToString() const;
    Ref<XMLNode> root;
};


class XMLNodeAccessor : public TreeNodeAccessor<Ref<XMLNode>> {
public:
    std::string GetLabel(const Ref<XMLNode>& node) const override {
        if (node) {
            return node->GetDisplayLabel();
        }
        return "(null)";
    }

    std::vector<Ref<XMLNode>> GetChildren(
        const Ref<XMLNode>& node) const override {

        if (node && !node->GetChildren().empty()) {
            return node->GetChildren();
        }
        return {};
    }

    bool IsValid(const Ref<XMLNode>& node) const override {
        return node != nullptr;
    }

    std::string GetId(const Ref<XMLNode>& node) const override {
        if (node && !node->GetId().empty()) {
            return node->GetId();
        }
        return TreeNodeAccessor<Ref<XMLNode>>::GetId(node);
    }
};