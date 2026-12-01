#pragma once

#include <windows.h>
#include <string>
#include "config/config.hpp"

namespace Core {

inline int MatchSuggestionHotkey(
    Config::SuggestionHotkey mode,
    DWORD vkCode,
    bool isShift,
    bool isCtrl,
    bool isAlt,
    bool isWin
) {
    if (isWin) {
        return -1;
    }

    auto digitSlot = [](DWORD vk) -> int {
        if (vk == '1' || vk == VK_NUMPAD1) return 0;
        if (vk == '2' || vk == VK_NUMPAD2) return 1;
        if (vk == '3' || vk == VK_NUMPAD3) return 2;
        return -1;
    };

    switch (mode) {
    case Config::SuggestionHotkey::Ctrl123:
        if (isCtrl && !isAlt && !isShift) return digitSlot(vkCode);
        break;
    case Config::SuggestionHotkey::Alt123:
        if (isAlt && !isCtrl && !isShift) return digitSlot(vkCode);
        break;
    case Config::SuggestionHotkey::CtrlShift123:
        if (isCtrl && isShift && !isAlt) return digitSlot(vkCode);
        break;
    case Config::SuggestionHotkey::CtrlAlt123:
        if (isCtrl && isAlt && !isShift) return digitSlot(vkCode);
        break;
    case Config::SuggestionHotkey::F1F2F3:
        if (!isCtrl && !isAlt && !isShift) {
            if (vkCode == VK_F1) return 0;
            if (vkCode == VK_F2) return 1;
            if (vkCode == VK_F3) return 2;
        }
        break;
    case Config::SuggestionHotkey::AltQWE:
        if (isAlt && !isCtrl && !isShift) {
            if (vkCode == 'Q') return 0;
            if (vkCode == 'W') return 1;
            if (vkCode == 'E') return 2;
        }
        break;
    }

    return -1;
}

inline bool DoesSuggestionHotkeyUseAlt(Config::SuggestionHotkey mode) {
    return mode == Config::SuggestionHotkey::Alt123 ||
           mode == Config::SuggestionHotkey::CtrlAlt123 ||
           mode == Config::SuggestionHotkey::AltQWE;
}

inline std::wstring GetSuggestionHotkeyDisplayName(Config::SuggestionHotkey mode) {
    switch (mode) {
    case Config::SuggestionHotkey::Ctrl123:      return L"Ctrl + 1 / 2 / 3";
    case Config::SuggestionHotkey::Alt123:       return L"Alt + 1 / 2 / 3";
    case Config::SuggestionHotkey::CtrlShift123: return L"Ctrl + Shift + 1 / 2 / 3";
    case Config::SuggestionHotkey::CtrlAlt123:   return L"Ctrl + Alt + 1 / 2 / 3";
    case Config::SuggestionHotkey::F1F2F3:       return L"F1 / F2 / F3";
    case Config::SuggestionHotkey::AltQWE:       return L"Alt + Q / W / E";
    }
    return L"Ctrl + 1 / 2 / 3";
}

inline std::wstring GetSuggestionSlotShortcut(Config::SuggestionHotkey mode, int slotIndex) {
    if (slotIndex < 0 || slotIndex > 2) return L"";
    const wchar_t numChar = static_cast<wchar_t>(L'1' + slotIndex);
    switch (mode) {
    case Config::SuggestionHotkey::Ctrl123:
        return std::wstring(L"Ctrl+") + numChar;
    case Config::SuggestionHotkey::Alt123:
        return std::wstring(L"Alt+") + numChar;
    case Config::SuggestionHotkey::CtrlShift123:
        return std::wstring(L"Ctrl+Shift+") + numChar;
    case Config::SuggestionHotkey::CtrlAlt123:
        return std::wstring(L"Ctrl+Alt+") + numChar;
    case Config::SuggestionHotkey::F1F2F3:
        return std::wstring(L"F") + numChar;
    case Config::SuggestionHotkey::AltQWE: {
        static constexpr wchar_t kQwe[3] = { L'Q', L'W', L'E' };
        return std::wstring(L"Alt+") + kQwe[slotIndex];
    }
    }
    return std::wstring(L"Ctrl+") + numChar;
}

} // namespace Core
