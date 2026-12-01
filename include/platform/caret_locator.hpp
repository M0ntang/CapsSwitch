#pragma once

#include <windows.h>
#include <uiautomation.h>

namespace Platform {

class CaretLocator {
public:
    static CaretLocator& Instance();

    bool Initialize();
    void Shutdown();
    void ResetCache();

    // Resolves screen-space caret bounding rectangle for the active foreground window.
    bool TryGetCaretScreenRect(HWND foregroundHwnd, RECT& outRect);

private:
    CaretLocator() = default;
    ~CaretLocator();

    bool TryGuiThreadInfo(HWND focusWnd, DWORD threadId, RECT& outRect) const;
    bool TryMsaaCaret(HWND focusWnd, HWND foregroundHwnd, RECT& outRect) const;
    bool TryUiaCaret(RECT& outRect, RECT* outFocusedElemRect) const;

    IUIAutomation* pAutomation_ = nullptr;
    bool comInitialized_ = false;

    HWND lastFocusHwnd_ = nullptr;
    RECT lastValidRect_{};
    DWORD lastValidTick_ = 0;
};

} // namespace Platform
