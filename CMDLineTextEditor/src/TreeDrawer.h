#pragma once
#include <string>
#include <vector>
#include <filesystem>

#include "Core.h"
#include "Outputer.h"

inline std::vector<std::string> SplitByNewline(const std::string& str) {
    std::vector<std::string> result;
    std::string current;

    for (char c : str) {
        if (c == '\n') {
            result.push_back(current);
            current.clear();
        } else {
            current += c;
        }
    }

    // 添加最后一行（如果没有以\n结尾）
    if (!current.empty()) {
        result.push_back(current);
    }

    return result;
}

template<typename T>
class TreeNodeAccessor {
public:
    virtual ~TreeNodeAccessor() = default;

    virtual std::string GetLabel(const T& node) const = 0;

    virtual std::vector<T> GetChildren(const T& node) const = 0;

    virtual bool IsValid(const T& node) const = 0;

    virtual std::string GetId(const T& node) const {
        return GetLabel(node);
    }
};

class FilesystemNodeAccessor : public TreeNodeAccessor<std::filesystem::directory_entry> {
public:
    std::string GetLabel(const std::filesystem::directory_entry& entry) const override {
        return entry.path().filename().string();
    }

    std::vector<std::filesystem::directory_entry> GetChildren(
        const std::filesystem::directory_entry& entry) const override {

        std::vector<std::filesystem::directory_entry> children;
        if (std::filesystem::is_directory(entry)) {
            try {
                for (const auto& child : std::filesystem::directory_iterator(entry.path())) {
                    children.push_back(child);
                }
            } catch (const std::filesystem::filesystem_error&) {
                // 忽略无法访问的目录
            }
        }
        return children;
    }

    bool IsValid(const std::filesystem::directory_entry& entry) const override {
        return std::filesystem::exists(entry.path());
    }
};

template<typename T>
class TreePrinter {
private:
    Scope<TreeNodeAccessor<T>> accessor;

public:
    explicit TreePrinter(Scope<TreeNodeAccessor<T>> accessor)
        : accessor(std::move(accessor)) {}

    void Serialize(const T& root, std::ostream& out,
                   const std::string& prefix = "",
                   bool isLast = true) const {

        if (!accessor->IsValid(root)) {
            return;
        }

        out << prefix;
        std::string connector = isLast ? "└── " : "├── ";
        auto lines = SplitByNewline(accessor->GetLabel(root));
        out << connector << lines[0] << std::endl;
        auto indentSize = prefix.size() + connector.size();
        auto indent = std::string(indentSize, ' ');
        for (int i = 1; i < lines.size(); i++) {
            out << indent << lines[i] << std::endl;
        }

        auto children = accessor->GetChildren(root);

        for (size_t i = 0; i < children.size(); ++i) {
            bool childIsLast = (i == children.size() - 1);
            std::string childPrefix = prefix + (isLast ? "    " : "│   ");
            Serialize(children[i], out, childPrefix, childIsLast);
        }
    }
};

void DrawDirTree(const std::string& dirpath, const std::string& prefix = "");
