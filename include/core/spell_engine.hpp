#pragma once

#include <windows.h>
#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include "core/detector.hpp"

struct ISpellChecker;

namespace Core {

class SpellEngine {
public:
    static SpellEngine& Instance();

    // COM ISpellChecker lifecycle (must be called on the STA/MTA worker thread)
    bool Initialize();
    void Shutdown();

    bool HasRussianSystemSpellcheck() const { return hasRuSystem_.load(std::memory_order_relaxed); }
    bool HasEnglishSystemSpellcheck() const { return hasEnSystem_.load(std::memory_order_relaxed); }

    // Pure helpers (exposed for unit tests)
    static int DamerauLevenshteinDistance(std::wstring_view a, std::wstring_view b);
    static std::wstring ApplyOriginalCase(const std::wstring& original, const std::wstring& replacement);
    static bool IsSkippableForAutocorrect(const std::wstring& word);

    // Core autocorrection & predictive completion
    std::wstring SuggestAutoCorrection(const std::wstring& word, WordLanguage langHint = WordLanguage::Unknown);
    std::vector<std::wstring> GetPredictions(const std::wstring& prefix, WordLanguage langHint = WordLanguage::Unknown, size_t maxCount = 3);

    void RecordTypedWord(const std::wstring& word, WordLanguage langHint = WordLanguage::Unknown);
    void ResetSessionLearning();

private:
    struct LexiconEntry {
        std::wstring word;
        uint32_t rank = 0;
    };

    SpellEngine();
    ~SpellEngine();

    void BuildLexiconIndices();
    void SyncCustomDictionaryLocked();
    WordLanguage DetectScriptLanguage(const std::wstring& word, WordLanguage langHint) const;
    bool IsKnownInLexiconOrCustomLocked(const std::wstring& lower, WordLanguage lang) const;
    std::vector<std::wstring> QuerySystemSuggestionsLocked(ISpellChecker* checker, const std::wstring& word, size_t maxCount, std::wstring* outAutoReplace = nullptr) const;
    bool CheckSystemWordValidLocked(ISpellChecker* checker, const std::wstring& word) const;
    std::wstring FallbackLexiconCorrectionLocked(const std::wstring& lower, WordLanguage lang) const;
    std::vector<std::wstring> FallbackLexiconFuzzySuggestionsLocked(const std::wstring& lower, WordLanguage lang, size_t maxCount) const;

    mutable std::mutex mutex_;
    ISpellChecker* ruChecker_ = nullptr;
    ISpellChecker* enChecker_ = nullptr;
    bool comInitialized_ = false;
    std::atomic<bool> hasRuSystem_{ false };
    std::atomic<bool> hasEnSystem_{ false };

    std::vector<LexiconEntry> ruLexicon_;
    std::vector<LexiconEntry> enLexicon_;
    std::unordered_set<std::wstring> ruExactSet_;
    std::unordered_set<std::wstring> enExactSet_;

    std::unordered_map<std::wstring, uint32_t> ruMru_;
    std::unordered_map<std::wstring, uint32_t> enMru_;
    uint32_t mruSeq_ = 0;

    uint64_t cachedWordDictVersion_ = 0;
    std::vector<std::wstring> customRuWords_;
    std::vector<std::wstring> customEnWords_;
    std::unordered_set<std::wstring> customRuSet_;
    std::unordered_set<std::wstring> customEnSet_;
};

} // namespace Core
