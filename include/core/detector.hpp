#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <unordered_set>
#include <vector>
#include <windows.h>

namespace Core {

enum class WordLanguage {
    Unknown,
    Russian,
    English
};

struct DetectedSwitch {
    bool shouldSwitch = false;
    WordLanguage currentLang = WordLanguage::Unknown;
    WordLanguage targetLang = WordLanguage::Unknown;
    std::wstring originalWord;
    std::wstring convertedWord;
    wchar_t delimiter = 0;
};

class Detector {
public:
    static Detector& Instance();

    // Input buffer tracking
    void OnChar(wchar_t ch);
    void OnBackspace();
    void Reset();

    // Evaluation on word delimiter (Space, Enter, Tab, Punctuation)
    DetectedSwitch EvaluateWord(wchar_t delimiter);

    // Immediate check during typing for impossible letter sequences
    DetectedSwitch CheckImmediate();

    std::wstring GetCurrentBuffer() const;
    void SetCurrentBuffer(const std::wstring& buf);
    std::wstring GetLastWordOrCurrent() const;
    wchar_t GetLastDelimiter() const;
    void SetLastWord(const std::wstring& word, wchar_t delim);

    bool IsImpossibleRussian(const std::wstring& word) const;
    bool IsImpossibleEnglish(const std::wstring& word) const;
    bool IsCommonRussianWord(const std::wstring& word) const;
    bool IsCommonEnglishWord(const std::wstring& word) const;
    bool ShouldTreatEnPunctAsLayoutLetter(const std::wstring& currentWord, wchar_t punctCh);

private:
    Detector();

    // Linguistic checks
    bool HasRussianVowels(const std::wstring& word) const;
    bool HasEnglishVowels(const std::wstring& word) const;
    bool MatchesRussianMorphology(const std::wstring& word) const;
    bool IsEnglishContractionOrPossessive(const std::wstring& lower) const;

    void SyncCustomDictionaryLocked();

    mutable std::mutex mutex_;
    std::wstring currentBuffer_;
    std::wstring lastWord_;
    wchar_t lastDelimiter_ = 0;

    uint64_t cachedWordDictVersion_ = 0;
    std::unordered_set<std::wstring> customEnToRuTriggers_;
    std::unordered_set<std::wstring> customRuToEnTriggers_;
    std::unordered_set<std::wstring> customRuProtected_;
    std::unordered_set<std::wstring> customEnProtected_;
};

} // namespace Core
