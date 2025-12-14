#include "SpellChecker.h"
std::vector<VocabularyEntry> SpellChecker::CheckText(const std::string& text) {
    std::vector<VocabularyEntry> corrections;
    size_t start = 0;
    size_t end = text.find_first_of(" \t\n.,;?!");

    while (end != std::string::npos) {
        std::string word = text.substr(start, end - start);
        auto entry = CheckWord(word);
        if (!entry.wrong.empty()) {
            corrections.push_back(entry);
        }
        start = end + 1;
        end = text.find_first_of(" \t\n.,;?!", start);
    }
    return corrections;
}

VocabularyEntry SpellChecker::CheckWord(const std::string& word) {
    if (!m_Hunspell.spell(word)) {
        auto suggestions = m_Hunspell.suggest(word);
        if (!suggestions.empty()) {
            VocabularyEntry entry;
            entry.wrong = word;
            entry.correct = suggestions[0];  // 选择第一个建议
            return entry;
        }
    }
    return VocabularyEntry{"", ""};
}
