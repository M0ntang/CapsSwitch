#pragma once

#include <windows.h>
#include <atomic>
#include <string>
#include <vector>
#include "core/detector.hpp"

namespace Core {

struct TextAssistConfig {
    bool autoSpacePunctuation = true;
    bool autoCapitalize = true;
    bool autoCorrectWords = true;
    bool wordSuggestions = true;
};

struct TextAssistAction {
    bool hasReplacement = false;
    size_t eraseCount = 0;
    std::wstring replacementText;
    wchar_t appendChar = 0;

    bool syncDetectorBuffer = false;
    std::wstring newDetectorBuffer;

    bool syncDetectorLastWord = false;
    std::wstring newLastWord;
    wchar_t newLastDelimiter = 0;

    bool updateSuggestions = false;
    bool hideSuggestions = false;
    std::vector<std::wstring> suggestions;
};

class TextAssistant {
public:
    static TextAssistant& Instance();

    TextAssistant() = default;

    void Reset(bool capitalizeAtFieldStart = false);
    void OnExternalWordReplaced(const std::wstring& newWord, wchar_t delimiter, const TextAssistConfig& cfg);
    bool NeedsDeliveryWaitForChar(wchar_t ch) const;

    TextAssistAction OnChar(
        wchar_t ch,
        WORD currentLang,
        bool isShift,
        bool isCapsLock,
        bool hasMoreQueuedKeys,
        const TextAssistConfig& cfg
    );

    TextAssistAction OnDelimiter(
        wchar_t delimiter,
        bool isShift,
        WORD currentLang,
        const TextAssistConfig& cfg
    );

    TextAssistAction OnBackspace(WORD currentLang, const TextAssistConfig& cfg);
    TextAssistAction AcceptSuggestion(int slotIndex, const TextAssistConfig& cfg);

    // Lock-free space-suppression helpers used by LowLevelKeyboardProc
    bool ConsumeSuppressedSpace() {
        return suppressNextSpace_.exchange(false, std::memory_order_acq_rel);
    }
    void ClearSuppressedSpace() {
        suppressNextSpace_.store(false, std::memory_order_release);
    }

    const std::wstring& CurrentWord() const { return currentWord_; }
    const std::vector<std::wstring>& ActiveSuggestions() const { return activeSuggestions_; }
    bool ShouldCapitalizeNext() const { return capitalizeNext_; }

private:
    static bool IsLetter(wchar_t ch);
    static bool IsLowerLetter(wchar_t ch);
    static bool IsAutoSpacePunct(wchar_t ch);
    static bool IsSentenceEndPunct(wchar_t ch);
    static bool IsOpeningQuoteOrBracket(wchar_t ch);
    static bool IsClosingOrPunctCollapseChar(wchar_t ch);
    static bool IsUrlOrEmailOrCodeToken(const std::wstring& word);
    static bool IsCommonAbbreviation(const std::wstring& word);
    static WordLanguage ResolveLanguage(const std::wstring& word, WORD currentLang);

    bool ShouldTreatPunctAsReal(wchar_t ch, WORD currentLang) const;

    std::wstring currentWord_;
    std::vector<std::wstring> activeSuggestions_;

    bool capitalizeNext_ = false;
    bool wordStartedCap_ = false;
    bool pendingCapWord_ = false;
    bool pendingAutoSpace_ = false;
    bool autoSpaceInserted_ = false;
    bool suggestionSpaceActive_ = false;
    bool sawSentenceEndPunct_ = false;

    std::atomic<bool> suppressNextSpace_{ false };
};

} // namespace Core
