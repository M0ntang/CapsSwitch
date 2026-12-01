#include "ui/suggestion_popup.hpp"
#include <dwmapi.h>
#include <windowsx.h>
#include <algorithm>
#include <cmath>

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif

#ifndef DWMWA_WINDOW_CORNER_PREFERENCE
#define DWMWA_WINDOW_CORNER_PREFERENCE 33
#endif

#ifndef DWMWA_BORDER_COLOR
#define DWMWA_BORDER_COLOR 34
#endif

#ifndef DWMWA_COLOR_NONE
#define DWMWA_COLOR_NONE 0xFFFFFFFEu
#endif

#ifndef DWMWCP_ROUND
#define DWMWCP_ROUND 2
#endif

namespace UI {

namespace {

struct AccentPolicy {
    int accentState;
    int accentFlags;
    DWORD gradientColor;
    int animationId;
};

struct WindowCompositionAttribData {
    int attrib;
    PVOID pvData;
    SIZE_T cbData;
};

bool ApplyWhiteTranslucentAcrylic(HWND hWnd) {
    if (!hWnd || !IsWindow(hWnd)) return false;

    BOOL darkAttr = FALSE;
    DwmSetWindowAttribute(hWnd, DWMWA_USE_IMMERSIVE_DARK_MODE, &darkAttr, sizeof(darkAttr));

    DWORD cornerPref = DWMWCP_ROUND;
    DwmSetWindowAttribute(hWnd, DWMWA_WINDOW_CORNER_PREFERENCE, &cornerPref, sizeof(cornerPref));

    DWORD borderCol = DWMWA_COLOR_NONE;
    DwmSetWindowAttribute(hWnd, DWMWA_BORDER_COLOR, &borderCol, sizeof(borderCol));

    using SetWindowCompositionAttributeFn = BOOL(WINAPI*)(HWND, WindowCompositionAttribData*);
    static SetWindowCompositionAttributeFn fnSetWca = []() -> SetWindowCompositionAttributeFn {
        HMODULE hUser32 = GetModuleHandleW(L"user32.dll");
        if (!hUser32) return nullptr;
        return reinterpret_cast<SetWindowCompositionAttributeFn>(
            reinterpret_cast<void*>(GetProcAddress(hUser32, "SetWindowCompositionAttribute"))
        );
    }();

    if (!fnSetWca) {
        return false;
    }

    constexpr int kWcaAccentPolicy = 19;
    constexpr int kAccentEnableAcrylicBlurBehind = 4;
    AccentPolicy policy = { kAccentEnableAcrylicBlurBehind, 2, 0xCCFCFCFCu, 0 };
    WindowCompositionAttribData data = { kWcaAccentPolicy, &policy, sizeof(policy) };
    return fnSetWca(hWnd, &data) != FALSE;
}

} // namespace

constexpr UINT WM_SUGGESTION_SYNC = WM_APP + 240;

constexpr float POPUP_PAD_X = 4.0f;
constexpr float POPUP_PAD_Y = 4.0f;
constexpr float POPUP_HEIGHT = 40.0f;
constexpr float ITEM_TEXT_PAD_X = 16.0f;
constexpr float ITEM_MIN_W = 72.0f;
constexpr float ITEM_MAX_W = 180.0f;
constexpr float DIVIDER_W = 1.0f;

SuggestionPopup& SuggestionPopup::Instance() {
    static SuggestionPopup s_instance;
    return s_instance;
}

SuggestionPopup::~SuggestionPopup() {
    Destroy();
}

void SuggestionPopup::EnsureFormats() {
    auto& gfx = FluentGraphics::Instance();
    if (!gfx.EnsureInitialized()) return;

    if (!fmtWord_) {
        fmtWord_ = gfx.CreateTextFormat(14.0f, DWRITE_FONT_WEIGHT_NORMAL, false,
            DWRITE_TEXT_ALIGNMENT_CENTER, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        if (fmtWord_) {
            fmtWord_->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            DWRITE_TRIMMING trim = { DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0 };
            fmtWord_->SetTrimming(&trim, nullptr);
        }
    }
}

void SuggestionPopup::ReleaseFormats() {
    if (fmtWord_) {
        fmtWord_->Release();
        fmtWord_ = nullptr;
    }
}

bool SuggestionPopup::EnsureWindow() {
    if (hWnd_ && IsWindow(hWnd_)) return true;

    bool gpuAvail = FluentGraphics::Instance().IsGpuAvailable();
    HINSTANCE hInst = GetModuleHandleW(nullptr);
    if (!classRegistered_) {
        WNDCLASSEXW wc = {};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.lpfnWndProc = WndProc;
        wc.hInstance = hInst;
        wc.lpszClassName = L"CapsSwitchSuggestionPopup";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = nullptr;
        wc.style = CS_DROPSHADOW;
        RegisterClassExW(&wc);
        classRegistered_ = true;
    }

    DWORD exStyle = WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE;
    if (gpuAvail) {
        exStyle |= WS_EX_NOREDIRECTIONBITMAP;
    }

    hWnd_ = CreateWindowExW(
        exStyle,
        L"CapsSwitchSuggestionPopup",
        L"",
        WS_POPUP,
        0, 0, 220, 40,
        nullptr, nullptr, hInst, this
    );
    return hWnd_ != nullptr;
}

void SuggestionPopup::Prewarm() {
    if (!EnsureWindow()) return;
    EnsureFormats();
    if (!backdropApplied_) {
        hasBackdrop_ = ApplyWhiteTranslucentAcrylic(hWnd_);
        backdropApplied_ = true;
    }
    surface_.EnsureSize(hWnd_, 220, 40);
}

void SuggestionPopup::Destroy() {
    HideInternal();
    if (hWnd_) {
        DestroyWindow(hWnd_);
        hWnd_ = nullptr;
    }
    backdropApplied_ = false;
    surface_.Release();
    ReleaseFormats();
}

void SuggestionPopup::PostUpdate(
    const std::vector<std::wstring>& words,
    const RECT& caretScreenRect
) {
    if (words.empty()) {
        PostHide();
        return;
    }

    std::vector<std::wstring> capped = words;
    if (capped.size() > 3) {
        capped.resize(3);
    }

    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        pendingVisible_ = true;
        pendingWords_ = std::move(capped);
        pendingCaretRect_ = caretScreenRect;
        visibleCount_.store(static_cast<int>(pendingWords_.size()), std::memory_order_release);
    }

    if (hWnd_ && IsWindow(hWnd_)) {
        PostMessageW(hWnd_, WM_SUGGESTION_SYNC, 0, 0);
    }
}

void SuggestionPopup::PostHide() {
    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        pendingVisible_ = false;
        pendingWords_.clear();
        visibleCount_.store(0, std::memory_order_release);
        boundsLeft_.store(0, std::memory_order_relaxed);
        boundsTop_.store(0, std::memory_order_relaxed);
        boundsRight_.store(0, std::memory_order_relaxed);
        boundsBottom_.store(0, std::memory_order_relaxed);
    }

    if (hWnd_ && IsWindow(hWnd_)) {
        PostMessageW(hWnd_, WM_SUGGESTION_SYNC, 0, 0);
    }
}

bool SuggestionPopup::ContainsScreenPoint(POINT pt) const {
    if (visibleCount_.load(std::memory_order_acquire) <= 0) {
        return false;
    }
    LONG l = boundsLeft_.load(std::memory_order_relaxed);
    LONG t = boundsTop_.load(std::memory_order_relaxed);
    LONG r = boundsRight_.load(std::memory_order_relaxed);
    LONG b = boundsBottom_.load(std::memory_order_relaxed);
    return pt.x >= l && pt.x < r && pt.y >= t && pt.y < b;
}

bool SuggestionPopup::IsVisible() const {
    return hWnd_ && IsWindowVisible(hWnd_);
}

void SuggestionPopup::HideInternal() {
    if (hWnd_ && IsWindowVisible(hWnd_)) {
        ShowWindow(hWnd_, SW_HIDE);
    }
    hoveredIndex_ = -1;
    pressedIndex_ = -1;
    trackingMouse_ = false;
    visibleCount_.store(0, std::memory_order_release);
    boundsLeft_.store(0, std::memory_order_relaxed);
    boundsTop_.store(0, std::memory_order_relaxed);
    boundsRight_.store(0, std::memory_order_relaxed);
    boundsBottom_.store(0, std::memory_order_relaxed);
}

void SuggestionPopup::ComputeLayout() {
    EnsureFormats();

    itemSpans_.resize(words_.size());
    float curX = POPUP_PAD_X;
    IDWriteFactory* dw = FluentGraphics::Instance().DWriteFactory();

    for (size_t i = 0; i < words_.size(); ++i) {
        float textW = 36.0f;
        if (dw && fmtWord_ && !words_[i].empty()) {
            IDWriteTextLayout* layout = nullptr;
            if (SUCCEEDED(dw->CreateTextLayout(words_[i].c_str(), static_cast<UINT32>(words_[i].size()),
                fmtWord_, 400.0f, POPUP_HEIGHT, &layout)) && layout) {
                DWRITE_TEXT_METRICS tm = {};
                if (SUCCEEDED(layout->GetMetrics(&tm))) {
                    textW = tm.widthIncludingTrailingWhitespace;
                }
                layout->Release();
            }
        }

        float cellW = (std::clamp)(std::ceil(textW + ITEM_TEXT_PAD_X * 2.0f), ITEM_MIN_W, ITEM_MAX_W);
        itemSpans_[i] = { curX, cellW };
        curX += cellW;
        if (i + 1 < words_.size()) {
            curX += DIVIDER_W;
        }
    }

    popupWidth_ = curX + POPUP_PAD_X;
    popupHeight_ = POPUP_HEIGHT;
}

void SuggestionPopup::ApplySyncState() {
    bool show = false;
    std::vector<std::wstring> nextWords;
    RECT caretRc{};

    {
        std::lock_guard<std::mutex> lock(stateMutex_);
        show = pendingVisible_ && !pendingWords_.empty();
        if (show) {
            nextWords = pendingWords_;
            caretRc = pendingCaretRect_;
        }
    }

    if (!show) {
        HideInternal();
        return;
    }

    if (!EnsureWindow()) return;

    words_ = std::move(nextWords);
    hoveredIndex_ = -1;
    pressedIndex_ = -1;

    if (!backdropApplied_) {
        hasBackdrop_ = ApplyWhiteTranslucentAcrylic(hWnd_);
        backdropApplied_ = true;
    }

    POINT anchor = { caretRc.left, caretRc.bottom };
    HMONITOR hMon = MonitorFromPoint(anchor, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi = {};
    mi.cbSize = sizeof(MONITORINFO);
    GetMonitorInfoW(hMon, &mi);

    dpi_ = GetWindowDpiSafe(hWnd_);
    float scale = dpi_ / 96.0f;

    ComputeLayout();

    int pxW = static_cast<int>(std::ceil(popupWidth_ * scale));
    int pxH = static_cast<int>(std::ceil(popupHeight_ * scale));
    int gap = static_cast<int>(std::round(4.0f * scale));
    int margin = static_cast<int>(std::round(8.0f * scale));

    int posX = caretRc.left;
    int posY = caretRc.bottom + gap;

    RECT wr = mi.rcWork;
    if (posX + pxW > wr.right - margin) {
        posX = wr.right - margin - pxW;
    }
    if (posX < wr.left + margin) {
        posX = wr.left + margin;
    }
    if (posY + pxH > wr.bottom - margin) {
        int aboveY = caretRc.top - pxH - gap;
        if (aboveY >= wr.top + margin) {
            posY = aboveY;
        } else {
            posY = wr.bottom - margin - pxH;
        }
    }
    if (posY < wr.top + margin) {
        posY = wr.top + margin;
    }

    boundsLeft_.store(posX, std::memory_order_relaxed);
    boundsTop_.store(posY, std::memory_order_relaxed);
    boundsRight_.store(posX + pxW, std::memory_order_relaxed);
    boundsBottom_.store(posY + pxH, std::memory_order_relaxed);

    SetWindowPos(hWnd_, HWND_TOPMOST, posX, posY, pxW, pxH, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    surface_.EnsureSize(hWnd_, pxW, pxH);
    RenderNow();
}

void SuggestionPopup::RequestRedraw() {
    if (!hWnd_) return;
    if (surface_.IsGpu()) {
        RenderNow();
    } else {
        InvalidateRect(hWnd_, nullptr, FALSE);
    }
}

int SuggestionPopup::HitTestItem(float dipX, float dipY) const {
    if (dipY < POPUP_PAD_Y || dipY >= popupHeight_ - POPUP_PAD_Y) return -1;

    for (size_t i = 0; i < itemSpans_.size(); ++i) {
        if (dipX >= itemSpans_[i].x && dipX < itemSpans_[i].x + itemSpans_[i].width) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

void SuggestionPopup::RenderNow(HDC fallbackDstDC) {
    if (!hWnd_ || words_.empty() || itemSpans_.size() != words_.size()) return;

    RECT rcClient{};
    GetClientRect(hWnd_, &rcClient);
    int pxW = rcClient.right - rcClient.left;
    int pxH = rcClient.bottom - rcClient.top;
    if (pxW <= 0 || pxH <= 0) return;

    EnsureFormats();
    float scale = dpi_ / 96.0f;
    if (!surface_.EnsureSize(hWnd_, pxW, pxH)) return;
    ID2D1RenderTarget* rt = surface_.BeginDraw(scale, fallbackDstDC);
    if (!rt) return;

    ID2D1SolidColorBrush* brush = surface_.Brush();

    if (hasBackdrop_ && surface_.IsGpu()) {
        rt->Clear(D2D1::ColorF(0, 0, 0, 0));
        if (brush) {
            brush->SetColor(Rgba(0, 0, 0, 0.09f));
            rt->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(0.5f, 0.5f, popupWidth_ - 0.5f, popupHeight_ - 0.5f), 8.0f, 8.0f),
                brush, 1.0f
            );
        }
    } else {
        rt->Clear(Rgba(249, 249, 249, 1.0f));
        if (brush) {
            brush->SetColor(Rgba(0, 0, 0, 0.14f));
            rt->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(0.5f, 0.5f, popupWidth_ - 0.5f, popupHeight_ - 0.5f), 8.0f, 8.0f),
                brush, 1.0f
            );
        }
    }

    D2D1_COLOR_F textCol = Rgba(0, 0, 0, 0.90f);
    D2D1_COLOR_F dividerCol = Rgba(0, 0, 0, 0.095f);

    for (size_t i = 0; i < words_.size(); ++i) {
        const ItemSpan& span = itemSpans_[i];
        bool isHovered = (static_cast<int>(i) == hoveredIndex_);
        bool isPressed = (static_cast<int>(i) == pressedIndex_);

        if ((isHovered || isPressed) && brush) {
            D2D1_COLOR_F hlCol = Rgba(0, 0, 0, isPressed ? 0.065f : 0.04f);
            D2D1_RECT_F rcHl = D2D1::RectF(
                span.x + 3.0f,
                POPUP_PAD_Y,
                span.x + span.width - 3.0f,
                popupHeight_ - POPUP_PAD_Y
            );
            brush->SetColor(hlCol);
            rt->FillRoundedRectangle(D2D1::RoundedRect(rcHl, 4.0f, 4.0f), brush);
        }

        if (fmtWord_ && !words_[i].empty() && brush) {
            brush->SetColor(textCol);
            rt->DrawText(
                words_[i].c_str(),
                static_cast<UINT32>(words_[i].size()),
                fmtWord_,
                D2D1::RectF(span.x + 6.0f, 0.0f, span.x + span.width - 6.0f, popupHeight_),
                brush
            );
        }

        if (i + 1 < words_.size() && brush) {
            float divX = span.x + span.width + 0.5f;
            brush->SetColor(dividerCol);
            rt->DrawLine(
                D2D1::Point2F(divX, 8.0f),
                D2D1::Point2F(divX, popupHeight_ - 8.0f),
                brush, 1.0f
            );
        }
    }

    HRESULT hr = surface_.EndDrawAndPresent(fallbackDstDC);
    if (hr == D2DERR_RECREATE_TARGET || hr == DXGI_ERROR_DEVICE_REMOVED) {
        RequestRedraw();
    }
}

LRESULT CALLBACK SuggestionPopup::WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    SuggestionPopup* pThis = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        pThis = reinterpret_cast<SuggestionPopup*>(cs->lpCreateParams);
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pThis));
    } else {
        pThis = reinterpret_cast<SuggestionPopup*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));
    }
    if (pThis) {
        return pThis->HandleMessage(hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT SuggestionPopup::HandleMessage(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_ERASEBKGND:
        return 1;
    case WM_MOUSEACTIVATE:
        return MA_NOACTIVATE;
    case WM_SUGGESTION_SYNC:
        ApplySyncState();
        return 0;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        RenderNow(hdc);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE: {
        if (!trackingMouse_) {
            TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, hWnd, 0 };
            TrackMouseEvent(&tme);
            trackingMouse_ = true;
        }
        float scale = dpi_ / 96.0f;
        int hit = HitTestItem(GET_X_LPARAM(lParam) / scale, GET_Y_LPARAM(lParam) / scale);
        if (hit != hoveredIndex_) {
            hoveredIndex_ = hit;
            RequestRedraw();
        }
        return 0;
    }
    case WM_MOUSELEAVE: {
        trackingMouse_ = false;
        if (hoveredIndex_ != -1 || pressedIndex_ != -1) {
            hoveredIndex_ = -1;
            pressedIndex_ = -1;
            RequestRedraw();
        }
        return 0;
    }
    case WM_LBUTTONDOWN: {
        float scale = dpi_ / 96.0f;
        int hit = HitTestItem(GET_X_LPARAM(lParam) / scale, GET_Y_LPARAM(lParam) / scale);
        pressedIndex_ = hit;
        hoveredIndex_ = hit;
        RequestRedraw();
        return 0;
    }
    case WM_LBUTTONUP: {
        float scale = dpi_ / 96.0f;
        int hit = HitTestItem(GET_X_LPARAM(lParam) / scale, GET_Y_LPARAM(lParam) / scale);
        int pressed = pressedIndex_;
        pressedIndex_ = -1;
        if (hit >= 0 && hit == pressed) {
            std::function<void(int)> cb;
            {
                std::lock_guard<std::mutex> lock(stateMutex_);
                cb = onClicked_;
            }
            HideInternal();
            if (cb) {
                cb(hit);
            }
        } else {
            RequestRedraw();
        }
        return 0;
    }
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

} // namespace UI
