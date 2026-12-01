#include "core/text_assistant.hpp"
#include "core/layout_engine.hpp"
#include "core/spell_engine.hpp"
#include "platform/win32_utils.hpp"
#include <unordered_set>

namespace Core {

namespace {

const std::unordered_set<std::wstring> s_abbreviations = {
    L"т.е", L"т.д", L"т.п", L"и т.д", L"и т.п",
    L"см", L"стр", L"рис", L"табл", L"гл", L"п", L"пп", L"ст",
    L"г", L"гг", L"в", L"вв", L"ул", L"пер", L"пр", L"д", L"кв", L"корп",
    L"др", L"проф", L"акад", L"доц", L"руб", L"коп", L"тыс", L"млн", L"млрд",
    L"mr", L"mrs", L"ms", L"dr", L"prof", L"sr", L"jr", L"st", L"vs", L"etc",
    L"e.g", L"i.e", L"fig", L"vol", L"no", L"approx", L"dept", L"est"
};

bool IsDigit(wchar_t ch) {
    return ch >= L'0' && ch <= L'9';
}

bool EndsWithSentencePunct(const std::wstring& word) {
    if (word.empty()) return false;
    wchar_t last = word.back();
    return last == L'.' || last == L'!' || last == L'?';
}

} // namespace

TextAssistant& TextAssistant::Instance() {
    static TextAssistant s_instance;
    return s_instance;
}

bool TextAssistant::IsLetter(wchar_t ch) {
    return (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z') ||
           (ch >= L'а' && ch <= L'я') || (ch >= L'А' && ch <= L'Я') ||
           ch == L'ё' || ch == L'Ё';
}

bool TextAssistant::IsLowerLetter(wchar_t ch) {
    return (ch >= L'a' && ch <= L'z') || (ch >= L'а' && ch <= L'я') || ch == L'ё';
}

bool TextAssistant::IsAutoSpacePunct(wchar_t ch) {
    return ch == L',' || ch == L'.' || ch == L'!' || ch == L'?' || ch == L';' || ch == L':';
}

bool TextAssistant::IsSentenceEndPunct(wchar_t ch) {
    return ch == L'.' || ch == L'!' || ch == L'?';
}

bool TextAssistant::IsOpeningQuoteOrBracket(wchar_t ch) {
    return ch == L'(' || ch == L'[' || ch == L'{' || ch == L'\"' || ch == L'«' || ch == L'“' || ch == L'„';
}

bool TextAssistant::IsClosingOrPunctCollapseChar(wchar_t ch) {
    return IsAutoSpacePunct(ch) || ch == L')' || ch == L']' || ch == L'}' ||
           ch == L'\"' || ch == L'\'' || ch == L'»' || ch == L'”' || ch == L'/' || ch == L'\\';
}

bool TextAssistant::IsUrlOrEmailOrCodeToken(const std::wstring& word) {
    if (word.empty()) return false;
    std::wstring lower = Platform::ToLower(word);
    if (lower == L"http" || lower == L"https" || lower == L"ftp" || lower == L"mailto" || lower == L"www") {
        return true;
    }
    for (wchar_t ch : lower) {
        if (ch == L'@' || ch == L'/' || ch == L'\\' || ch == L'_' || ch == L'.' || ch == L':') {
            return true;
        }
    }
    return false;
}

bool TextAssistant::IsCommonAbbreviation(const std::wstring& word) {
    if (word.empty()) return false;
    std::wstring lower = Platform::ToLower(word);
    while (!lower.empty() && lower.back() == L'.') {
        lower.pop_back();
    }
    if (lower.empty()) return true;
    if (s_abbreviations.count(lower) > 0) {
        return true;
    }
    // Single uppercase initial (e.g. "А." or "J.")
    if (word.size() == 1 && IsLetter(word[0]) && !IsLowerLetter(word[0])) {
        return true;
    }
    return false;
}

WordLanguage TextAssistant::ResolveLanguage(const std::wstring& word, WORD currentLang) {
    bool hasCyr = false;
    bool hasLat = false;
    for (wchar_t ch : word) {
        if ((ch >= L'а' && ch <= L'я') || (ch >= L'А' && ch <= L'Я') || ch == L'ё' || ch == L'Ё') {
            hasCyr = true;
        } else if ((ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z')) {
            hasLat = true;
        }
    }
    if (hasCyr && !hasLat) return WordLanguage::Russian;
    if (hasLat && !hasCyr) return WordLanguage::English;
    return ((currentLang & 0xFF) == 0x19) ? WordLanguage::Russian : WordLanguage::English;
}

bool TextAssistant::ShouldTreatPunctAsReal(wchar_t ch, WORD currentLang) const {
    if (!IsAutoSpacePunct(ch) || currentWord_.empty()) {
        return false;
    }

    // Protect numbers (3.14, 12:30, 1,5)
    if (IsDigit(currentWord_.back())) {
        return false;
    }

    // Protect URLs, domains, paths, emails, snake_case code tokens (http://, a.b.c, user@host.com)
    if (IsUrlOrEmailOrCodeToken(currentWord_)) {
        return false;
    }

    // On English layout, protect Russian words typed in EN layout that use ',', '.', ';', ':' as letters (e.g. "vj;yj", "k.,k.", "htif.")
    bool isEnLayout = ((currentLang & 0xFF) != 0x19);
    if (isEnLayout && Detector::Instance().ShouldTreatEnPunctAsLayoutLetter(currentWord_, ch)) {
        return false;
    }

    return true;
}

bool TextAssistant::NeedsDeliveryWaitForChar(wchar_t ch) const {
    return IsAutoSpacePunct(ch) ||
           IsClosingOrPunctCollapseChar(ch) ||
           capitalizeNext_ ||
           autoSpaceInserted_ ||
           suggestionSpaceActive_ ||
           pendingAutoSpace_ ||
           pendingCapWord_;
}

void TextAssistant::Reset(bool capitalizeAtFieldStart) {
    currentWord_.clear();
    activeSuggestions_.clear();
    capitalizeNext_ = capitalizeAtFieldStart;
    wordStartedCap_ = false;
    pendingCapWord_ = false;
    pendingAutoSpace_ = false;
    autoSpaceInserted_ = false;
    suggestionSpaceActive_ = false;
    sawSentenceEndPunct_ = false;
    suppressNextSpace_.store(false, std::memory_order_release);
}

void TextAssistant::OnExternalWordReplaced(
    const std::wstring& newWord,
    wchar_t delimiter,
    const TextAssistConfig& cfg
) {
    currentWord_.clear();
    activeSuggestions_.clear();
    wordStartedCap_ = false;
    pendingCapWord_ = false;
    pendingAutoSpace_ = false;
    autoSpaceInserted_ = false;
    suggestionSpaceActive_ = false;
    sawSentenceEndPunct_ = false;
    suppressNextSpace_.store(false, std::memory_order_release);

    if (!newWord.empty()) {
        WordLanguage lang = ResolveLanguage(newWord, LANG_ID_EN);
        SpellEngine::Instance().RecordTypedWord(newWord, lang);
    }

    if (cfg.autoCapitalize) {
        if (delimiter == L'\n') {
            capitalizeNext_ = true;
        } else if (delimiter == L' ' && EndsWithSentencePunct(newWord)) {
            std::wstring stem = newWord.substr(0, newWord.size() - 1);
            capitalizeNext_ = !IsCommonAbbreviation(stem);
        } else {
            capitalizeNext_ = false;
        }
    } else {
        capitalizeNext_ = false;
    }
}

TextAssistAction TextAssistant::OnChar(
    wchar_t ch,
    WORD currentLang,
    bool isShift,
    bool isCapsLock,
    bool hasMoreQueuedKeys,
    const TextAssistConfig& cfg
) {
    TextAssistAction act;

    // 1. Handle trailing space collapse after auto-space or accepted 3-word suggestion
    if (autoSpaceInserted_ || suggestionSpaceActive_) {
        bool wasSuggestionSpace = suggestionSpaceActive_;
        suppressNextSpace_.store(false, std::memory_order_release);

        if (IsClosingOrPunctCollapseChar(ch)) {
            autoSpaceInserted_ = false;
            suggestionSpaceActive_ = false;

            if (wasSuggestionSpace && IsAutoSpacePunct(ch) && cfg.autoSpacePunctuation) {
                // "привет " + "," -> "привет, "
                act.hasReplacement = true;
                act.eraseCount = 2;
                act.replacementText = std::wstring(1, ch) + L" ";
                autoSpaceInserted_ = true;
                suppressNextSpace_.store(true, std::memory_order_release);
                capitalizeNext_ = cfg.autoCapitalize && IsSentenceEndPunct(ch);
                sawSentenceEndPunct_ = false;
            } else {
                // "привет. " + "." -> "привет.." or "http: " + "/" -> "http:/"
                act.hasReplacement = true;
                act.eraseCount = 2;
                act.replacementText = std::wstring(1, ch);
                capitalizeNext_ = false;
                sawSentenceEndPunct_ = IsSentenceEndPunct(ch);
            }
            activeSuggestions_.clear();
            act.hideSuggestions = true;
            return act;
        }

        autoSpaceInserted_ = false;
        suggestionSpaceActive_ = false;
    }

    // 2. Real sentence / clause punctuation
    if (ShouldTreatPunctAsReal(ch, currentLang)) {
        std::wstring word = currentWord_;
        WordLanguage lang = ResolveLanguage(word, currentLang);

        bool wordModified = pendingCapWord_;
        std::wstring effectiveWord = word;

        // Standalone lowercase "i" / "i'm" -> "I" / "I'm" in English
        if (cfg.autoCapitalize && lang == WordLanguage::English &&
            (effectiveWord == L"i" || (effectiveWord.size() >= 3 && effectiveWord[0] == L'i' && effectiveWord[1] == L'\''))) {
            effectiveWord[0] = L'I';
            wordModified = true;
        }

        if (cfg.autoCorrectWords) {
            std::wstring corrected = SpellEngine::Instance().SuggestAutoCorrection(effectiveWord, lang);
            if (!corrected.empty() && corrected != effectiveWord) {
                effectiveWord = corrected;
                wordModified = true;
            }
        }

        bool isSchemeColon = (ch == L':') &&
            (Platform::ToLower(effectiveWord) == L"http" ||
             Platform::ToLower(effectiveWord) == L"https" ||
             Platform::ToLower(effectiveWord) == L"ftp" ||
             Platform::ToLower(effectiveWord) == L"mailto");
        bool shouldAutoSpace = cfg.autoSpacePunctuation && !isSchemeColon;
        bool sentenceEnd = IsSentenceEndPunct(ch) && !IsCommonAbbreviation(effectiveWord);

        bool hadLeadingAutoSpace = pendingAutoSpace_;
        pendingAutoSpace_ = false;

        if (wordModified || hadLeadingAutoSpace) {
            act.hasReplacement = true;
            act.eraseCount = word.length() + 1;
            act.replacementText = (hadLeadingAutoSpace ? L" " : L"") + effectiveWord + std::wstring(1, ch) +
                                  (shouldAutoSpace ? L" " : L"");
        } else if (shouldAutoSpace) {
            if (!hasMoreQueuedKeys) {
                act.appendChar = L' ';
            } else {
                pendingAutoSpace_ = true;
            }
        }

        act.syncDetectorLastWord = true;
        act.newLastWord = effectiveWord;
        act.newLastDelimiter = ch;

        SpellEngine::Instance().RecordTypedWord(effectiveWord, lang);

        currentWord_.clear();
        activeSuggestions_.clear();
        wordStartedCap_ = false;
        pendingCapWord_ = false;
        act.hideSuggestions = true;

        if (shouldAutoSpace) {
            autoSpaceInserted_ = !pendingAutoSpace_;
            suppressNextSpace_.store(!pendingAutoSpace_, std::memory_order_release);
            capitalizeNext_ = cfg.autoCapitalize && sentenceEnd;
            sawSentenceEndPunct_ = false;
        } else {
            autoSpaceInserted_ = false;
            suppressNextSpace_.store(false, std::memory_order_release);
            capitalizeNext_ = false;
            sawSentenceEndPunct_ = sentenceEnd;
        }

        return act;
    }

    // 3. Opening quotes or brackets preserve pending auto-capitalization (e.g. Привет. "Как дела?")
    if (currentWord_.empty() && IsOpeningQuoteOrBracket(ch)) {
        if (pendingAutoSpace_ && !hasMoreQueuedKeys) {
            act.hasReplacement = true;
            act.eraseCount = 1;
            act.replacementText = std::wstring(L" ") + ch;
            pendingAutoSpace_ = false;
        }
        activeSuggestions_.clear();
        act.hideSuggestions = true;
        return act;
    }

    // 4. Normal word character (letter, digit, internal symbol)
    if (pendingAutoSpace_ && IsClosingOrPunctCollapseChar(ch)) {
        pendingAutoSpace_ = false;
    }

    if (currentWord_.empty() && IsLetter(ch)) {
        if (cfg.autoCapitalize && capitalizeNext_ && !isShift && !isCapsLock && IsLowerLetter(ch)) {
            wchar_t upper = Platform::ToUpperChar(ch);
            currentWord_.push_back(upper);
            wordStartedCap_ = true;
            pendingCapWord_ = true;
            capitalizeNext_ = false;
        } else {
            currentWord_.push_back(ch);
            wordStartedCap_ = false;
            capitalizeNext_ = false;
        }
        sawSentenceEndPunct_ = false;
    } else {
        currentWord_.push_back(ch);
        capitalizeNext_ = false;
        if (!IsSentenceEndPunct(ch)) {
            sawSentenceEndPunct_ = false;
        } else {
            sawSentenceEndPunct_ = true;
        }
    }

    if ((pendingCapWord_ || pendingAutoSpace_) && !hasMoreQueuedKeys) {
        act.hasReplacement = true;
        act.eraseCount = currentWord_.length();
        act.replacementText = (pendingAutoSpace_ ? L" " : L"") + currentWord_;
        act.syncDetectorBuffer = true;
        act.newDetectorBuffer = currentWord_;
        pendingCapWord_ = false;
        pendingAutoSpace_ = false;
    }

    if (cfg.wordSuggestions) {
        if (!hasMoreQueuedKeys) {
            if (currentWord_.length() >= 2) {
                WordLanguage lang = ResolveLanguage(currentWord_, currentLang);
                activeSuggestions_ = SpellEngine::Instance().GetPredictions(currentWord_, lang, 3);
                if (!activeSuggestions_.empty()) {
                    act.updateSuggestions = true;
                    act.suggestions = activeSuggestions_;
                } else {
                    act.hideSuggestions = true;
                }
            } else {
                activeSuggestions_.clear();
                act.hideSuggestions = true;
            }
        }
    } else if (!activeSuggestions_.empty()) {
        activeSuggestions_.clear();
        act.hideSuggestions = true;
    }

    return act;
}

TextAssistAction TextAssistant::OnDelimiter(
    wchar_t delimiter,
    bool isShift,
    WORD currentLang,
    const TextAssistConfig& cfg
) {
    TextAssistAction act;

    autoSpaceInserted_ = false;
    suggestionSpaceActive_ = false;
    suppressNextSpace_.store(false, std::memory_order_release);

    std::wstring word = currentWord_;
    std::wstring effectiveWord = word;
    bool wordModified = pendingCapWord_;
    bool hadLeadingAutoSpace = pendingAutoSpace_;
    pendingAutoSpace_ = false;
    pendingCapWord_ = false;

    bool isSoftNewline = (delimiter == L'\n' && isShift);

    if (!word.empty() && !isSoftNewline) {
        WordLanguage lang = ResolveLanguage(word, currentLang);

        if (cfg.autoCapitalize && lang == WordLanguage::English &&
            (effectiveWord == L"i" || (effectiveWord.size() >= 3 && effectiveWord[0] == L'i' && effectiveWord[1] == L'\''))) {
            effectiveWord[0] = L'I';
            wordModified = true;
        }

        if (cfg.autoCorrectWords) {
            std::wstring corrected = SpellEngine::Instance().SuggestAutoCorrection(effectiveWord, lang);
            if (!corrected.empty() && corrected != effectiveWord) {
                effectiveWord = corrected;
                wordModified = true;
            }
        }

        SpellEngine::Instance().RecordTypedWord(effectiveWord, lang);
    }

    if (!isSoftNewline && (wordModified || (hadLeadingAutoSpace && delimiter != L' '))) {
        act.hasReplacement = true;
        act.eraseCount = word.length() + 1;
        act.replacementText = (hadLeadingAutoSpace ? L" " : L"") + effectiveWord + delimiter;
        act.syncDetectorLastWord = true;
        act.newLastWord = effectiveWord;
        act.newLastDelimiter = delimiter;
    }

    bool nextCap = false;
    if (cfg.autoCapitalize) {
        if (delimiter == L'\n') {
            nextCap = true;
        } else if (delimiter == L' ') {
            if (!effectiveWord.empty() && EndsWithSentencePunct(effectiveWord)) {
                std::wstring stem = effectiveWord.substr(0, effectiveWord.size() - 1);
                nextCap = !IsCommonAbbreviation(stem);
            } else if (sawSentenceEndPunct_) {
                nextCap = true;
            }
        }
    }

    capitalizeNext_ = nextCap;
    currentWord_.clear();
    wordStartedCap_ = false;
    sawSentenceEndPunct_ = false;
    activeSuggestions_.clear();
    act.hideSuggestions = true;
    return act;
}

TextAssistAction TextAssistant::OnBackspace(WORD currentLang, const TextAssistConfig& cfg) {
    TextAssistAction act;

    if (autoSpaceInserted_ || suggestionSpaceActive_) {
        autoSpaceInserted_ = false;
        suggestionSpaceActive_ = false;
        suppressNextSpace_.store(false, std::memory_order_release);
        capitalizeNext_ = false;
        activeSuggestions_.clear();
        act.hideSuggestions = true;
        return act;
    }

    if (pendingAutoSpace_ && currentWord_.empty()) {
        pendingAutoSpace_ = false;
    }

    if (!currentWord_.empty()) {
        currentWord_.pop_back();
        if (currentWord_.empty()) {
            pendingCapWord_ = false;
            if (wordStartedCap_ && cfg.autoCapitalize) {
                capitalizeNext_ = true;
            }
            wordStartedCap_ = false;
            activeSuggestions_.clear();
            act.hideSuggestions = true;
        } else if (cfg.wordSuggestions && currentWord_.length() >= 2) {
            WordLanguage lang = ResolveLanguage(currentWord_, currentLang);
            activeSuggestions_ = SpellEngine::Instance().GetPredictions(currentWord_, lang, 3);
            if (!activeSuggestions_.empty()) {
                act.updateSuggestions = true;
                act.suggestions = activeSuggestions_;
            } else {
                act.hideSuggestions = true;
            }
        } else {
            activeSuggestions_.clear();
            act.hideSuggestions = true;
        }
    } else {
        activeSuggestions_.clear();
        act.hideSuggestions = true;
    }

    return act;
}

TextAssistAction TextAssistant::AcceptSuggestion(int slotIndex, const TextAssistConfig& cfg) {
    TextAssistAction act;
    if (slotIndex < 0 || static_cast<size_t>(slotIndex) >= activeSuggestions_.size() || currentWord_.empty()) {
        return act;
    }

    std::wstring chosen = activeSuggestions_[static_cast<size_t>(slotIndex)];
    bool hadLeadingAutoSpace = pendingAutoSpace_;
    pendingAutoSpace_ = false;
    pendingCapWord_ = false;

    act.hasReplacement = true;
    act.eraseCount = currentWord_.length();
    act.replacementText = (hadLeadingAutoSpace ? L" " : L"") + chosen + L" ";
    act.syncDetectorLastWord = true;
    act.newLastWord = chosen;
    act.newLastDelimiter = L' ';
    act.hideSuggestions = true;

    WordLanguage lang = ResolveLanguage(chosen, LANG_ID_EN);
    SpellEngine::Instance().RecordTypedWord(chosen, lang);

    currentWord_.clear();
    activeSuggestions_.clear();
    wordStartedCap_ = false;
    autoSpaceInserted_ = false;
    sawSentenceEndPunct_ = false;
    capitalizeNext_ = false;
    suggestionSpaceActive_ = cfg.wordSuggestions;
    suppressNextSpace_.store(true, std::memory_order_release);

    return act;
}

} // namespace Core
