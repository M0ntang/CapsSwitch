#pragma once

#include <windows.h>
#include <d2d1_1.h>
#include <dwrite.h>
#include <atomic>
#include <functional>
#include <mutex>
#include <string>
#include <vector>
#include "ui/fluent_theme.hpp"

namespace UI {

class SuggestionPopup {
public:
    static SuggestionPopup& Instance();

    void Prewarm();
    void Destroy();

    // Thread-safe calls from worker thread (marshaled to UI thread via PostMessageW)
    void PostUpdate(
        const std::vector<std::wstring>& words,
        const RECT& caretScreenRect
    );
    void PostHide();

    // Lock-free accessors for low-level hooks
    int GetVisibleCount() const { return visibleCount_.load(std::memory_order_acquire); }
    bool ContainsScreenPoint(POINT pt) const;
    bool IsVisible() const;

    void SetOnSuggestionClicked(std::function<void(int)> cb) {
        std::lock_guard<std::mutex> lock(stateMutex_);
        onClicked_ = std::move(cb);
    }

private:
    struct ItemSpan {
        float x = 0.0f;
        float width = 0.0f;
    };

    SuggestionPopup() = default;
    ~SuggestionPopup();

    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

    bool EnsureWindow();
    void EnsureFormats();
    void ReleaseFormats();
    void ApplySyncState();
    void HideInternal();
    void ComputeLayout();
    void RenderNow(HDC fallbackDstDC = nullptr);
    void RequestRedraw();
    int HitTestItem(float dipX, float dipY) const;

    HWND hWnd_ = nullptr;
    bool classRegistered_ = false;
    bool backdropApplied_ = false;
    bool hasBackdrop_ = false;
    UINT dpi_ = 96;

    mutable std::mutex stateMutex_;
    bool pendingVisible_ = false;
    std::vector<std::wstring> pendingWords_;
    RECT pendingCaretRect_{};
    std::function<void(int)> onClicked_;

    std::vector<std::wstring> words_;
    std::vector<ItemSpan> itemSpans_;
    float popupWidth_ = 220.0f;
    float popupHeight_ = 40.0f;
    int hoveredIndex_ = -1;
    int pressedIndex_ = -1;
    bool trackingMouse_ = false;

    std::atomic<int> visibleCount_{ 0 };
    std::atomic<LONG> boundsLeft_{ 0 };
    std::atomic<LONG> boundsTop_{ 0 };
    std::atomic<LONG> boundsRight_{ 0 };
    std::atomic<LONG> boundsBottom_{ 0 };

    GpuSurface surface_;
    IDWriteTextFormat* fmtWord_ = nullptr;
};

} // namespace UI
