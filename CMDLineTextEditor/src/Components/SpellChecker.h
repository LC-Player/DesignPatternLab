#pragma once
#include "hunspell/hunspell.hxx"
#include <string>
#include <vector>
struct VocabularyEntry {
    std::string wrong;
    std::string correct;
};

class SpellChecker {
public:
    SpellChecker() = default;
    ~SpellChecker() = default;

    static SpellChecker& GetInstance() {
        static SpellChecker spellChecker;
        return spellChecker;
    }

    std::vector<VocabularyEntry> CheckText(const std::string& text);

    VocabularyEntry CheckWord(const std::string& word);

private:
    Hunspell m_Hunspell = Hunspell(
            "./data/dictionaries/en_US.aff", "./data/dictionaries/en_US.dic");
};