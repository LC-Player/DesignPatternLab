#include "TreeDrawer.h"
#include <filesystem>

#include "Outputer.h"

void DrawDirTree(const std::string& dirpath, const std::string& prefix ) {
    TreePrinter<std::filesystem::directory_entry> printer(
        CreateScope<FilesystemNodeAccessor>()
    );

    try {
        std::ostringstream out;
        std::filesystem::directory_entry root(dirpath);
        if (prefix.empty()) {
            out << "Directory Tree:\n";
            out << dirpath << "\n";
            printer.Serialize(root, out);
        } else {
            printer.Serialize(root, out, prefix);
        }
        Outputer::Out() << out.str();
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error: " << e.what() << std::endl;
    }
}