#include "core/spell_engine.hpp"
#include "core/word_lexicon.hpp"
#include "config/config.hpp"
#include "platform/win32_utils.hpp"
#include <spellcheck.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace Core {

namespace {

const GUID s_CLSID_SpellCheckerFactory = { 0x7ab36653, 0x1796, 0x484b, { 0xbd, 0xfa, 0xe7, 0x4f, 0x1d, 0xb7, 0xc1, 0xdc } };
const GUID s_IID_ISpellCheckerFactory = { 0x8e018a9d, 0x2415, 0x4677, { 0xbf, 0x08, 0x79, 0x4e, 0xa6, 0x1f, 0x94, 0xbb } };

bool IsCyrillicChar(wchar_t ch) {
    return (ch >= L'а' && ch <= L'я') || (ch >= L'А' && ch <= L'Я') || ch == L'ё' || ch == L'Ё';
}

bool IsLatinChar(wchar_t ch) {
    return (ch >= L'a' && ch <= L'z') || (ch >= L'A' && ch <= L'Z');
}

bool IsUpperLetter(wchar_t ch) {
    return (ch >= L'A' && ch <= L'Z') || (ch >= L'А' && ch <= L'Я') || ch == L'Ё';
}

bool IsSinglePlainWord(const std::wstring& w) {
    if (w.empty()) return false;
    for (wchar_t ch : w) {
        if (ch == L' ' || ch == L'-' || ch == L'\t') {
            return false;
        }
    }
    return true;
}

bool IsAdjacentTransposition(std::wstring_view a, std::wstring_view b) {
    if (a.size() != b.size() || a.size() < 2) return false;
    size_t diff1 = std::wstring_view::npos;
    size_t diff2 = std::wstring_view::npos;
    for (size_t i = 0; i < a.size(); ++i) {
        if (a[i] != b[i]) {
            if (diff1 == std::wstring_view::npos) {
                diff1 = i;
            } else if (diff2 == std::wstring_view::npos) {
                diff2 = i;
            } else {
                return false;
            }
        }
    }
    return diff2 != std::wstring_view::npos && diff2 == diff1 + 1 && a[diff1] == b[diff2] && a[diff2] == b[diff1];
}

bool PassesConservativeCorrectionCheck(const std::wstring& origLower, const std::wstring& candLower, int dist) {
    if (origLower.empty() || candLower.empty() || origLower == candLower) {
        return false;
    }
    size_t len = origLower.size();
    if (len < 3) {
        return false;
    }
    if (dist == 1) {
        if (len == 3) {
            return IsAdjacentTransposition(origLower, candLower);
        }
        return true;
    }
    if (dist == 2) {
        int lenDiff = static_cast<int>(origLower.size()) - static_cast<int>(candLower.size());
        return len >= 6 && origLower[0] == candLower[0] && std::abs(lenDiff) <= 1;
    }
    return false;
}

} // namespace

SpellEngine& SpellEngine::Instance() {
    static SpellEngine s_instance;
    return s_instance;
}

SpellEngine::SpellEngine() {
    BuildLexiconIndices();
}

SpellEngine::~SpellEngine() {
    Shutdown();
}

void SpellEngine::BuildLexiconIndices() {
    auto buildLang = [](const wchar_t* const* words, size_t count,
                        std::vector<LexiconEntry>& outVec,
                        std::unordered_set<std::wstring>& outSet) {
        outVec.reserve(count);
        outSet.reserve(count);
        for (size_t i = 0; i < count; ++i) {
            std::wstring w = Platform::ToLower(words[i]);
            if (w.empty()) continue;
            if (outSet.insert(w).second) {
                outVec.push_back({ std::move(w), static_cast<uint32_t>(i) });
            }
        }
        std::sort(outVec.begin(), outVec.end(), [](const LexiconEntry& a, const LexiconEntry& b) {
            return a.word < b.word;
        });
    };

    buildLang(Lexicon::kRussianFreqWords, Lexicon::kRussianFreqCount, ruLexicon_, ruExactSet_);
    buildLang(Lexicon::kEnglishFreqWords, Lexicon::kEnglishFreqCount, enLexicon_, enExactSet_);
}

bool SpellEngine::Initialize() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (ruChecker_ || enChecker_) {
        return true;
    }

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) {
        comInitialized_ = true;
    }

    ISpellCheckerFactory* factory = nullptr;
    hr = CoCreateInstance(
        s_CLSID_SpellCheckerFactory,
        nullptr,
        CLSCTX_INPROC_SERVER,
        s_IID_ISpellCheckerFactory,
        reinterpret_cast<void**>(&factory)
    );
    if (FAILED(hr) || !factory) {
        return false;
    }

    auto tryCreate = [factory](const wchar_t* langTag, ISpellChecker** outChecker) -> bool {
        BOOL supported = FALSE;
        if (SUCCEEDED(factory->IsSupported(langTag, &supported)) && supported) {
            if (SUCCEEDED(factory->CreateSpellChecker(langTag, outChecker)) && *outChecker) {
                return true;
            }
        }
        return false;
    };

    hasRuSystem_.store(tryCreate(L"ru-RU", &ruChecker_), std::memory_order_relaxed);
    hasEnSystem_.store(tryCreate(L"en-US", &enChecker_), std::memory_order_relaxed);

    factory->Release();
    return hasRuSystem_.load(std::memory_order_relaxed) || hasEnSystem_.load(std::memory_order_relaxed);
}

void SpellEngine::Shutdown() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (ruChecker_) {
        ruChecker_->Release();
        ruChecker_ = nullptr;
    }
    if (enChecker_) {
        enChecker_->Release();
        enChecker_ = nullptr;
    }
    hasRuSystem_.store(false, std::memory_order_relaxed);
    hasEnSystem_.store(false, std::memory_order_relaxed);
    if (comInitialized_) {
        CoUninitialize();
        comInitialized_ = false;
    }
}

int SpellEngine::DamerauLevenshteinDistance(std::wstring_view a, std::wstring_view b) {
    const size_t n = a.size();
    const size_t m = b.size();
    if (n == 0) return static_cast<int>(m);
    if (m == 0) return static_cast<int>(n);

    // Optimal String Alignment (OSA) distance
    const size_t stride = m + 1;
    std::vector<int> dp((n + 1) * stride, 0);
    for (size_t i = 0; i <= n; ++i) dp[i * stride] = static_cast<int>(i);
    for (size_t j = 0; j <= m; ++j) dp[j] = static_cast<int>(j);

    for (size_t i = 1; i <= n; ++i) {
        for (size_t j = 1; j <= m; ++j) {
            int cost = (a[i - 1] == b[j - 1]) ? 0 : 1;
            int best = (std::min)({
                dp[(i - 1) * stride + j] + 1,
                dp[i * stride + (j - 1)] + 1,
                dp[(i - 1) * stride + (j - 1)] + cost
            });
            if (i > 1 && j > 1 && a[i - 1] == b[j - 2] && a[i - 2] == b[j - 1]) {
                best = (std::min)(best, dp[(i - 2) * stride + (j - 2)] + 1);
            }
            dp[i * stride + j] = best;
        }
    }
    return dp[n * stride + m];
}

std::wstring SpellEngine::ApplyOriginalCase(const std::wstring& original, const std::wstring& replacement) {
    if (original.empty() || replacement.empty()) {
        return replacement;
    }

    size_t letterCount = 0;
    size_t upperCount = 0;
    for (wchar_t ch : original) {
        if (IsCyrillicChar(ch) || IsLatinChar(ch)) {
            ++letterCount;
            if (IsUpperLetter(ch)) {
                ++upperCount;
            }
        }
    }

    if (letterCount > 0 && upperCount == letterCount && letterCount >= 2) {
        return Platform::ToUpper(replacement);
    }

    if (IsUpperLetter(original[0])) {
        std::wstring res = Platform::ToLower(replacement);
        res[0] = Platform::ToUpperChar(res[0]);
        return res;
    }

    return replacement;
}

bool SpellEngine::IsSkippableForAutocorrect(const std::wstring& word) {
    if (word.length() < 3 || word.length() > 32) {
        return true;
    }

    size_t letterCount = 0;
    size_t upperCount = 0;
    size_t aposCount = 0;
    bool hasInternalUpper = false;

    for (size_t i = 0; i < word.size(); ++i) {
        wchar_t ch = word[i];
        if (IsCyrillicChar(ch) || IsLatinChar(ch)) {
            ++letterCount;
            if (IsUpperLetter(ch)) {
                ++upperCount;
                if (i > 0) {
                    hasInternalUpper = true;
                }
            }
        } else if (ch == L'\'') {
            ++aposCount;
            if (aposCount > 1 || i == 0 || i + 1 == word.size()) {
                return true;
            }
        } else {
            return true;
        }
    }

    if (letterCount < 3) {
        return true;
    }

    // Skip ALL CAPS acronyms (USA, NASA, СССР) and mixed/camelCase identifiers (CapsSwitch, iPhone)
    if (upperCount == letterCount) {
        return true;
    }
    if (hasInternalUpper) {
        return true;
    }

    return false;
}

void SpellEngine::SyncCustomDictionaryLocked() {
    uint64_t ver = Config::ConfigManager::Instance().GetWordDictionaryVersion();
    if (ver == cachedWordDictVersion_) {
        return;
    }
    cachedWordDictVersion_ = ver;
    customRuWords_.clear();
    customEnWords_.clear();
    customRuSet_.clear();
    customEnSet_.clear();

    auto rules = Config::ConfigManager::Instance().GetWordDictionarySnapshot();
    for (const auto& rule : rules) {
        std::wstring w = Platform::ToLower(rule.word);
        if (w.empty()) continue;

        bool hasCyr = false;
        bool hasLat = false;
        for (wchar_t ch : w) {
            if (IsCyrillicChar(ch)) hasCyr = true;
            else if (IsLatinChar(ch)) hasLat = true;
        }
        if (hasCyr && !hasLat) {
            if (customRuSet_.insert(w).second) {
                customRuWords_.push_back(w);
            }
        } else if (hasLat && !hasCyr) {
            if (customEnSet_.insert(w).second) {
                customEnWords_.push_back(w);
            }
        }
    }
}

WordLanguage SpellEngine::DetectScriptLanguage(const std::wstring& word, WordLanguage langHint) const {
    bool hasCyr = false;
    bool hasLat = false;
    for (wchar_t ch : word) {
        if (IsCyrillicChar(ch)) hasCyr = true;
        else if (IsLatinChar(ch)) hasLat = true;
    }
    if (hasCyr && hasLat) return WordLanguage::Unknown;
    if (hasCyr) return WordLanguage::Russian;
    if (hasLat) return WordLanguage::English;
    return langHint;
}

bool SpellEngine::IsKnownInLexiconOrCustomLocked(const std::wstring& lower, WordLanguage lang) const {
    if (lang == WordLanguage::Russian) {
        return ruExactSet_.count(lower) > 0 || customRuSet_.count(lower) > 0;
    }
    if (lang == WordLanguage::English) {
        return enExactSet_.count(lower) > 0 || customEnSet_.count(lower) > 0;
    }
    return false;
}

bool SpellEngine::CheckSystemWordValidLocked(ISpellChecker* checker, const std::wstring& word) const {
    if (!checker) return false;
    IEnumSpellingError* enumErr = nullptr;
    if (FAILED(checker->ComprehensiveCheck(word.c_str(), &enumErr)) || !enumErr) {
        return false;
    }
    ISpellingError* err = nullptr;
    HRESULT hr = enumErr->Next(&err);
    bool valid = (hr != S_OK || err == nullptr);
    if (err) err->Release();
    enumErr->Release();
    return valid;
}

std::vector<std::wstring> SpellEngine::QuerySystemSuggestionsLocked(
    ISpellChecker* checker,
    const std::wstring& word,
    size_t maxCount,
    std::wstring* outAutoReplace
) const {
    std::vector<std::wstring> out;
    if (outAutoReplace) outAutoReplace->clear();
    if (!checker || word.empty()) return out;

    IEnumSpellingError* enumErr = nullptr;
    if (SUCCEEDED(checker->ComprehensiveCheck(word.c_str(), &enumErr)) && enumErr) {
        ISpellingError* err = nullptr;
        if (enumErr->Next(&err) == S_OK && err) {
            CORRECTIVE_ACTION action = CORRECTIVE_ACTION_NONE;
            err->get_CorrectiveAction(&action);
            if (action == CORRECTIVE_ACTION_REPLACE) {
                LPWSTR repl = nullptr;
                if (SUCCEEDED(err->get_Replacement(&repl)) && repl) {
                    std::wstring replStr(repl);
                    CoTaskMemFree(repl);
                    if (IsSinglePlainWord(replStr)) {
                        if (outAutoReplace) *outAutoReplace = replStr;
                        out.push_back(replStr);
                    }
                }
            }
            err->Release();
        } else {
            // Word is already spelled correctly per system dictionary
            enumErr->Release();
            return out;
        }
        enumErr->Release();
    }

    IEnumString* enumSug = nullptr;
    if (SUCCEEDED(checker->Suggest(word.c_str(), &enumSug)) && enumSug) {
        LPWSTR buf[1] = { nullptr };
        ULONG fetched = 0;
        while (out.size() < maxCount && enumSug->Next(1, buf, &fetched) == S_OK && fetched == 1) {
            if (buf[0]) {
                std::wstring cand(buf[0]);
                CoTaskMemFree(buf[0]);
                buf[0] = nullptr;
                if (IsSinglePlainWord(cand)) {
                    std::wstring candLower = Platform::ToLower(cand);
                    bool dup = false;
                    for (const auto& existing : out) {
                        if (Platform::ToLower(existing) == candLower) {
                            dup = true;
                            break;
                        }
                    }
                    if (!dup) {
                        out.push_back(std::move(cand));
                    }
                }
            }
        }
        enumSug->Release();
    }

    return out;
}

std::wstring SpellEngine::FallbackLexiconCorrectionLocked(const std::wstring& lower, WordLanguage lang) const {
    const auto& lex = (lang == WordLanguage::Russian) ? ruLexicon_ : enLexicon_;
    if (lex.empty()) return L"";

    std::wstring bestWord;
    int bestDist = 3;
    uint32_t bestRank = UINT32_MAX;

    for (const auto& entry : lex) {
        int lenDiff = static_cast<int>(lower.size()) - static_cast<int>(entry.word.size());
        if (std::abs(lenDiff) > 2) continue;

        int dist = DamerauLevenshteinDistance(lower, entry.word);
        if (!PassesConservativeCorrectionCheck(lower, entry.word, dist)) {
            continue;
        }
        if (dist < bestDist || (dist == bestDist && entry.rank < bestRank)) {
            bestDist = dist;
            bestRank = entry.rank;
            bestWord = entry.word;
        }
    }

    return bestWord;
}

std::vector<std::wstring> SpellEngine::FallbackLexiconFuzzySuggestionsLocked(
    const std::wstring& lower,
    WordLanguage lang,
    size_t maxCount
) const {
    const auto& lex = (lang == WordLanguage::Russian) ? ruLexicon_ : enLexicon_;
    struct Scored {
        std::wstring word;
        int dist = 0;
        uint32_t rank = 0;
    };
    std::vector<Scored> matches;

    for (const auto& entry : lex) {
        int lenDiff = static_cast<int>(lower.size()) - static_cast<int>(entry.word.size());
        if (std::abs(lenDiff) > 2) continue;
        int dist = DamerauLevenshteinDistance(lower, entry.word);
        if (dist >= 1 && dist <= 2 && entry.word != lower) {
            if (dist == 2 && lower.size() < 4) continue;
            matches.push_back({ entry.word, dist, entry.rank });
        }
    }

    std::sort(matches.begin(), matches.end(), [](const Scored& a, const Scored& b) {
        if (a.dist != b.dist) return a.dist < b.dist;
        return a.rank < b.rank;
    });

    std::vector<std::wstring> out;
    for (size_t i = 0; i < matches.size() && out.size() < maxCount; ++i) {
        out.push_back(matches[i].word);
    }
    return out;
}

std::wstring SpellEngine::SuggestAutoCorrection(const std::wstring& word, WordLanguage langHint) {
    if (IsSkippableForAutocorrect(word)) {
        return L"";
    }

    WordLanguage lang = DetectScriptLanguage(word, langHint);
    if (lang != WordLanguage::Russian && lang != WordLanguage::English) {
        return L"";
    }

    std::lock_guard<std::mutex> lock(mutex_);
    SyncCustomDictionaryLocked();

    std::wstring lower = Platform::ToLower(word);
    if (IsKnownInLexiconOrCustomLocked(lower, lang)) {
        return L"";
    }

    ISpellChecker* checker = (lang == WordLanguage::Russian) ? ruChecker_ : enChecker_;
    if (checker) {
        std::wstring autoReplace;
        auto sugs = QuerySystemSuggestionsLocked(checker, word, 5, &autoReplace);
        if (!autoReplace.empty() && Platform::ToLower(autoReplace) != lower) {
            return ApplyOriginalCase(word, autoReplace);
        }
        for (const auto& cand : sugs) {
            std::wstring candLower = Platform::ToLower(cand);
            int dist = DamerauLevenshteinDistance(lower, candLower);
            if (PassesConservativeCorrectionCheck(lower, candLower, dist)) {
                return ApplyOriginalCase(word, cand);
            }
        }
        return L"";
    }

    std::wstring fallback = FallbackLexiconCorrectionLocked(lower, lang);
    if (!fallback.empty()) {
        return ApplyOriginalCase(word, fallback);
    }
    return L"";
}

std::vector<std::wstring> SpellEngine::GetPredictions(
    const std::wstring& prefix,
    WordLanguage langHint,
    size_t maxCount
) {
    std::vector<std::wstring> result;
    if (maxCount == 0 || prefix.length() < 2 || prefix.length() > 32) {
        return result;
    }

    bool hasCyr = false;
    bool hasLat = false;
    for (size_t i = 0; i < prefix.size(); ++i) {
        wchar_t ch = prefix[i];
        if (IsCyrillicChar(ch)) {
            hasCyr = true;
        } else if (IsLatinChar(ch)) {
            hasLat = true;
        } else if (ch == L'\'' && i > 0) {
            continue;
        } else {
            return result;
        }
    }

    if (hasCyr && hasLat) {
        return result;
    }

    WordLanguage lang = hasCyr ? WordLanguage::Russian : (hasLat ? WordLanguage::English : langHint);
    if (lang != WordLanguage::Russian && lang != WordLanguage::English) {
        return result;
    }

    std::wstring lower = Platform::ToLower(prefix);

    std::lock_guard<std::mutex> lock(mutex_);
    SyncCustomDictionaryLocked();

    struct RankedCand {
        std::wstring word;
        uint32_t mruScore = 0;
        uint32_t lexRank = UINT32_MAX;
    };
    std::vector<RankedCand> prefixMatches;

    const auto& lex = (lang == WordLanguage::Russian) ? ruLexicon_ : enLexicon_;
    const auto& mru = (lang == WordLanguage::Russian) ? ruMru_ : enMru_;
    const auto& customWords = (lang == WordLanguage::Russian) ? customRuWords_ : customEnWords_;

    // 1. Binary search prefix range in sorted lexicon
    auto it = std::lower_bound(lex.begin(), lex.end(), lower, [](const LexiconEntry& entry, const std::wstring& key) {
        return entry.word < key;
    });
    for (; it != lex.end(); ++it) {
        if (it->word.compare(0, lower.size(), lower) != 0) {
            break;
        }
        if (it->word.size() > lower.size()) {
            auto mruIt = mru.find(it->word);
            uint32_t mScore = (mruIt != mru.end()) ? mruIt->second : 0;
            prefixMatches.push_back({ it->word, mScore, it->rank });
        }
    }

    // 2. Include user custom dictionary prefix matches
    for (const auto& cw : customWords) {
        if (cw.size() > lower.size() && cw.compare(0, lower.size(), lower) == 0) {
            prefixMatches.push_back({ cw, UINT32_MAX - 1, 0 });
        }
    }

    // 3. Include MRU-learned words not in static lexicon
    for (const auto& kv : mru) {
        if (kv.first.size() > lower.size() && kv.first.compare(0, lower.size(), lower) == 0) {
            bool exists = false;
            for (const auto& pm : prefixMatches) {
                if (pm.word == kv.first) {
                    exists = true;
                    break;
                }
            }
            if (!exists) {
                prefixMatches.push_back({ kv.first, kv.second, UINT32_MAX - 1 });
            }
        }
    }

    std::sort(prefixMatches.begin(), prefixMatches.end(), [](const RankedCand& a, const RankedCand& b) {
        if (a.mruScore != b.mruScore) return a.mruScore > b.mruScore;
        if (a.lexRank != b.lexRank) return a.lexRank < b.lexRank;
        return a.word.size() < b.word.size();
    });

    auto pushUnique = [&](const std::wstring& cand) {
        if (result.size() >= maxCount || cand.empty()) return;
        std::wstring candLower = Platform::ToLower(cand);
        if (candLower == lower) return;
        for (const auto& existing : result) {
            if (Platform::ToLower(existing) == candLower) return;
        }
        result.push_back(ApplyOriginalCase(prefix, cand));
    };

    // Guard: if typing Russian on EN layout (e.g. "ghbdtn") with 0 EN prefix matches,
    // allow spell suggestions only if edit distance <= 1 so we don't show bogus EN suggestions.
    ISpellChecker* checker = (lang == WordLanguage::Russian) ? ruChecker_ : enChecker_;

    if (prefix.length() >= 3) {
        bool isPrefixTypo = false;
        std::wstring autoReplace;
        std::vector<std::wstring> spellSugs;

        if (checker) {
            if (!CheckSystemWordValidLocked(checker, prefix)) {
                isPrefixTypo = true;
                spellSugs = QuerySystemSuggestionsLocked(checker, prefix, 5, &autoReplace);
            }
        } else if (!IsKnownInLexiconOrCustomLocked(lower, lang) && prefixMatches.empty()) {
            isPrefixTypo = true;
            spellSugs = FallbackLexiconFuzzySuggestionsLocked(lower, lang, 3);
        }

        if (isPrefixTypo && !autoReplace.empty()) {
            pushUnique(autoReplace);
        }

        if (prefixMatches.empty() && !spellSugs.empty()) {
            int maxDist = (lang == WordLanguage::English && Detector::Instance().IsImpossibleEnglish(lower)) ? 1 : 2;
            for (const auto& sug : spellSugs) {
                int dist = DamerauLevenshteinDistance(lower, Platform::ToLower(sug));
                if (dist <= maxDist) {
                    pushUnique(sug);
                }
            }
        } else {
            for (const auto& pm : prefixMatches) {
                if (result.size() >= maxCount) break;
                pushUnique(pm.word);
            }
            if (isPrefixTypo && result.size() < maxCount) {
                for (const auto& sug : spellSugs) {
                    if (result.size() >= maxCount) break;
                    int dist = DamerauLevenshteinDistance(lower, Platform::ToLower(sug));
                    if (dist == 1) {
                        pushUnique(sug);
                    }
                }
            }
        }
    } else {
        for (const auto& pm : prefixMatches) {
            if (result.size() >= maxCount) break;
            pushUnique(pm.word);
        }
    }

    return result;
}

void SpellEngine::RecordTypedWord(const std::wstring& word, WordLanguage langHint) {
    if (word.length() < 3 || word.length() > 32) {
        return;
    }

    WordLanguage lang = DetectScriptLanguage(word, langHint);
    if (lang != WordLanguage::Russian && lang != WordLanguage::English) {
        return;
    }

    for (size_t i = 0; i < word.size(); ++i) {
        wchar_t ch = word[i];
        if (!IsCyrillicChar(ch) && !IsLatinChar(ch) && !(ch == L'\'' && i > 0 && i + 1 < word.size())) {
            return;
        }
    }

    std::wstring lower = Platform::ToLower(word);

    std::lock_guard<std::mutex> lock(mutex_);
    ISpellChecker* checker = (lang == WordLanguage::Russian) ? ruChecker_ : enChecker_;
    if (!IsKnownInLexiconOrCustomLocked(lower, lang)) {
        if (!checker || !CheckSystemWordValidLocked(checker, word)) {
            return;
        }
    }

    auto& mru = (lang == WordLanguage::Russian) ? ruMru_ : enMru_;
    if (mru.size() >= 512 && mru.find(lower) == mru.end()) {
        // Evict oldest entry
        auto oldest = mru.begin();
        for (auto it = mru.begin(); it != mru.end(); ++it) {
            if (it->second < oldest->second) {
                oldest = it;
            }
        }
        if (oldest != mru.end()) {
            mru.erase(oldest);
        }
    }
    mru[lower] = ++mruSeq_;
}

void SpellEngine::ResetSessionLearning() {
    std::lock_guard<std::mutex> lock(mutex_);
    ruMru_.clear();
    enMru_.clear();
    mruSeq_ = 0;
}

} // namespace Core
