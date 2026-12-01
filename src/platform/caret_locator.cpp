#include "platform/caret_locator.hpp"
#include "platform/win32_utils.hpp"
#include <oleacc.h>
#include <cmath>

namespace Platform {

namespace {

const GUID s_CLSID_CUIAutomation = { 0xff48dba4, 0x60ef, 0x4201, { 0xaa, 0x87, 0x54, 0x10, 0x3e, 0xef, 0x59, 0x4e } };
const GUID s_IID_IUIAutomation = { 0x30cbe57d, 0xd9d0, 0x452a, { 0xab, 0x13, 0x7a, 0xc5, 0xac, 0x48, 0x25, 0xee } };
const GUID s_IID_IUIAutomationTextPattern = { 0x32eba289, 0x3583, 0x42c9, { 0x9c, 0x59, 0x3b, 0x6d, 0x9a, 0x1e, 0x9b, 0x6a } };
const GUID s_IID_IUIAutomationTextPattern2 = { 0x506a921a, 0xfcc9, 0x409f, { 0xb2, 0x3b, 0x37, 0xeb, 0x74, 0x10, 0x68, 0x72 } };
const GUID s_IID_IAccessible = { 0x618736e0, 0x3c3d, 0x11cf, { 0x81, 0x0c, 0x00, 0xaa, 0x00, 0x38, 0x9b, 0x71 } };

template <typename T>
struct ComPtrGuard {
    T* ptr = nullptr;
    ComPtrGuard() = default;
    explicit ComPtrGuard(T* p) : ptr(p) {}
    ~ComPtrGuard() {
        if (ptr) {
            ptr->Release();
            ptr = nullptr;
        }
    }
    ComPtrGuard(const ComPtrGuard&) = delete;
    ComPtrGuard& operator=(const ComPtrGuard&) = delete;
    T** Out() { return &ptr; }
};

struct SafeArrayGuard {
    SAFEARRAY* psa = nullptr;
    ~SafeArrayGuard() {
        if (psa) {
            SafeArrayDestroy(psa);
            psa = nullptr;
        }
    }
};

bool IsReasonableCaretRect(const RECT& rc) {
    LONG w = rc.right - rc.left;
    LONG h = rc.bottom - rc.top;
    if (h < 6 || h > 260) return false;
    if (w < 0 || w > 400) return false;
    if (rc.left == 0 && rc.top == 0 && rc.right == 0 && rc.bottom == 0) return false;
    return MonitorFromRect(&rc, MONITOR_DEFAULTTONULL) != nullptr;
}

bool ExtractFirstRectFromSafeArray(SAFEARRAY* psa, RECT& outRect, double& outWidth, double& outHeight) {
    if (!psa) return false;
    LONG lBound = 0;
    LONG uBound = -1;
    if (FAILED(SafeArrayGetLBound(psa, 1, &lBound)) || FAILED(SafeArrayGetUBound(psa, 1, &uBound))) {
        return false;
    }
    if (uBound - lBound + 1 < 4) {
        return false;
    }

    double* data = nullptr;
    if (FAILED(SafeArrayAccessData(psa, reinterpret_cast<void**>(&data))) || !data) {
        return false;
    }

    double left = data[0];
    double top = data[1];
    outWidth = data[2];
    outHeight = data[3];
    SafeArrayUnaccessData(psa);

    outRect.left = static_cast<LONG>(std::llround(left));
    outRect.top = static_cast<LONG>(std::llround(top));
    outRect.right = static_cast<LONG>(std::llround(left + (outWidth > 1.0 ? outWidth : 2.0)));
    outRect.bottom = static_cast<LONG>(std::llround(top + outHeight));
    return true;
}

bool ExtractCaretRectFromTextRange(IUIAutomationTextRange* pRange, RECT& outRect) {
    if (!pRange) return false;

    SafeArrayGuard sa;
    if (SUCCEEDED(pRange->GetBoundingRectangles(&sa.psa)) && sa.psa) {
        RECT rc{};
        double w = 0.0;
        double h = 0.0;
        if (ExtractFirstRectFromSafeArray(sa.psa, rc, w, h) && h >= 4.0 && IsReasonableCaretRect(rc)) {
            outRect = { rc.left, rc.top, rc.left + 2, rc.bottom };
            return true;
        }
    }

    // Chromium / modern WinUI / Notepad often return an empty rect for collapsed ranges.
    // Step back 1 character and take the right edge of that character.
    ComPtrGuard<IUIAutomationTextRange> clone;
    if (SUCCEEDED(pRange->Clone(clone.Out())) && clone.ptr) {
        int moved = 0;
        if (SUCCEEDED(clone.ptr->MoveEndpointByUnit(TextPatternRangeEndpoint_Start, TextUnit_Character, -1, &moved)) && moved != 0) {
            SafeArrayGuard saPrev;
            if (SUCCEEDED(clone.ptr->GetBoundingRectangles(&saPrev.psa)) && saPrev.psa) {
                RECT rc{};
                double w = 0.0;
                double h = 0.0;
                if (ExtractFirstRectFromSafeArray(saPrev.psa, rc, w, h) && h >= 4.0) {
                    LONG rightEdge = static_cast<LONG>(std::llround(static_cast<double>(rc.left) + w));
                    RECT edgeRc = { rightEdge, rc.top, rightEdge + 2, rc.bottom };
                    if (IsReasonableCaretRect(edgeRc)) {
                        outRect = edgeRc;
                        return true;
                    }
                }
            }
        }

        // Fallback: expand to enclosing character and take its left edge.
        ComPtrGuard<IUIAutomationTextRange> cloneExpand;
        if (SUCCEEDED(pRange->Clone(cloneExpand.Out())) && cloneExpand.ptr) {
            if (SUCCEEDED(cloneExpand.ptr->ExpandToEnclosingUnit(TextUnit_Character))) {
                SafeArrayGuard saChar;
                if (SUCCEEDED(cloneExpand.ptr->GetBoundingRectangles(&saChar.psa)) && saChar.psa) {
                    RECT rc{};
                    double w = 0.0;
                    double h = 0.0;
                    if (ExtractFirstRectFromSafeArray(saChar.psa, rc, w, h) && h >= 4.0) {
                        RECT edgeRc = { rc.left, rc.top, rc.left + 2, rc.bottom };
                        if (IsReasonableCaretRect(edgeRc)) {
                            outRect = edgeRc;
                            return true;
                        }
                    }
                }
            }
        }
    }

    return false;
}

} // namespace

CaretLocator& CaretLocator::Instance() {
    static CaretLocator s_instance;
    return s_instance;
}

CaretLocator::~CaretLocator() {
    Shutdown();
}

bool CaretLocator::Initialize() {
    if (pAutomation_) return true;

    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) {
        comInitialized_ = true;
    }

    hr = CoCreateInstance(
        s_CLSID_CUIAutomation,
        nullptr,
        CLSCTX_INPROC_SERVER,
        s_IID_IUIAutomation,
        reinterpret_cast<void**>(&pAutomation_)
    );

    return SUCCEEDED(hr) && pAutomation_ != nullptr;
}

void CaretLocator::Shutdown() {
    if (pAutomation_) {
        pAutomation_->Release();
        pAutomation_ = nullptr;
    }
    if (comInitialized_) {
        CoUninitialize();
        comInitialized_ = false;
    }
    ResetCache();
}

void CaretLocator::ResetCache() {
    lastFocusHwnd_ = nullptr;
    lastValidRect_ = {};
    lastValidTick_ = 0;
}

bool CaretLocator::TryGuiThreadInfo(HWND focusWnd, DWORD threadId, RECT& outRect) const {
    if (!threadId) return false;

    GUITHREADINFO gti = {};
    gti.cbSize = sizeof(GUITHREADINFO);
    if (!GetGUIThreadInfo(threadId, &gti)) {
        return false;
    }

    HWND caretHwnd = gti.hwndCaret ? gti.hwndCaret : focusWnd;
    if (!caretHwnd || !IsWindow(caretHwnd)) {
        return false;
    }

    LONG h = gti.rcCaret.bottom - gti.rcCaret.top;
    if (h < 6 || h > 260) {
        return false;
    }

    RECT rc = gti.rcCaret;
    if (rc.right <= rc.left) {
        rc.right = rc.left + 2;
    }

    POINT pts[2] = { { rc.left, rc.top }, { rc.right, rc.bottom } };
    if (!MapWindowPoints(caretHwnd, nullptr, pts, 2)) {
        return false;
    }

    RECT screenRc = { pts[0].x, pts[0].y, pts[1].x, pts[1].y };
    if (!IsReasonableCaretRect(screenRc)) {
        return false;
    }

    outRect = screenRc;
    return true;
}

bool CaretLocator::TryMsaaCaret(HWND focusWnd, HWND foregroundHwnd, RECT& outRect) const {
    HWND candidates[2] = { focusWnd, (foregroundHwnd != focusWnd) ? foregroundHwnd : nullptr };
    for (HWND target : candidates) {
        if (!target || !IsWindow(target)) continue;

        ComPtrGuard<IAccessible> pAcc;
        HRESULT hr = AccessibleObjectFromWindow(
            target,
            OBJID_CARET,
            s_IID_IAccessible,
            reinterpret_cast<void**>(pAcc.Out())
        );
        if (FAILED(hr) || !pAcc.ptr) {
            continue;
        }

        VARIANT varChild;
        VariantInit(&varChild);
        varChild.vt = VT_I4;
        varChild.lVal = CHILDID_SELF;

        long x = 0;
        long y = 0;
        long w = 0;
        long h = 0;
        hr = pAcc.ptr->accLocation(&x, &y, &w, &h, varChild);
        VariantClear(&varChild);

        if (SUCCEEDED(hr) && h >= 6 && h <= 260 && (x != 0 || y != 0)) {
            RECT rc = { x, y, x + (w > 1 ? w : 2), y + h };
            if (IsReasonableCaretRect(rc)) {
                outRect = rc;
                return true;
            }
        }
    }
    return false;
}

bool CaretLocator::TryUiaCaret(RECT& outRect, RECT* outFocusedElemRect) const {
    if (!pAutomation_) return false;

    ComPtrGuard<IUIAutomationElement> pFocused;
    if (FAILED(pAutomation_->GetFocusedElement(pFocused.Out())) || !pFocused.ptr) {
        return false;
    }

    if (outFocusedElemRect) {
        pFocused.ptr->get_CurrentBoundingRectangle(outFocusedElemRect);
    }

    // Tier 3a: TextPattern2::GetCaretRange
    ComPtrGuard<IUIAutomationTextPattern2> pText2;
    if (SUCCEEDED(pFocused.ptr->GetCurrentPatternAs(
            UIA_TextPattern2Id,
            s_IID_IUIAutomationTextPattern2,
            reinterpret_cast<void**>(pText2.Out()))) && pText2.ptr) {
        BOOL isActive = FALSE;
        ComPtrGuard<IUIAutomationTextRange> pCaretRange;
        if (SUCCEEDED(pText2.ptr->GetCaretRange(&isActive, pCaretRange.Out())) && pCaretRange.ptr) {
            if (ExtractCaretRectFromTextRange(pCaretRange.ptr, outRect)) {
                return true;
            }
        }
    }

    // Tier 3b: TextPattern::GetSelection
    ComPtrGuard<IUIAutomationTextPattern> pText;
    if (SUCCEEDED(pFocused.ptr->GetCurrentPatternAs(
            UIA_TextPatternId,
            s_IID_IUIAutomationTextPattern,
            reinterpret_cast<void**>(pText.Out()))) && pText.ptr) {
        ComPtrGuard<IUIAutomationTextRangeArray> pSel;
        if (SUCCEEDED(pText.ptr->GetSelection(pSel.Out())) && pSel.ptr) {
            int len = 0;
            if (SUCCEEDED(pSel.ptr->get_Length(&len)) && len > 0) {
                ComPtrGuard<IUIAutomationTextRange> pRange;
                if (SUCCEEDED(pSel.ptr->GetElement(0, pRange.Out())) && pRange.ptr) {
                    if (ExtractCaretRectFromTextRange(pRange.ptr, outRect)) {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

bool CaretLocator::TryGetCaretScreenRect(HWND foregroundHwnd, RECT& outRect) {
    if (!foregroundHwnd || !IsWindow(foregroundHwnd)) {
        return false;
    }

    DWORD threadId = 0;
    HWND focusWnd = ResolveFocusedWindow(foregroundHwnd, &threadId);
    if (!focusWnd) focusWnd = foregroundHwnd;

    DWORD nowTick = GetTickCount();

    // Tier 1: Win32 GUIThreadInfo
    if (TryGuiThreadInfo(focusWnd, threadId, outRect)) {
        lastFocusHwnd_ = focusWnd;
        lastValidRect_ = outRect;
        lastValidTick_ = nowTick;
        return true;
    }

    // Tier 2: MSAA OBJID_CARET
    if (TryMsaaCaret(focusWnd, foregroundHwnd, outRect)) {
        lastFocusHwnd_ = focusWnd;
        lastValidRect_ = outRect;
        lastValidTick_ = nowTick;
        return true;
    }

    // Tier 3: UI Automation TextPattern2 / TextPattern
    RECT focusedElemRc{};
    if (TryUiaCaret(outRect, &focusedElemRc)) {
        lastFocusHwnd_ = focusWnd;
        lastValidRect_ = outRect;
        lastValidTick_ = nowTick;
        return true;
    }

    // Tier 4a: Recent valid caret cache for same focus window
    if (focusWnd == lastFocusHwnd_ && lastValidTick_ != 0 && (nowTick - lastValidTick_) < 1500) {
        if (IsReasonableCaretRect(lastValidRect_)) {
            outRect = lastValidRect_;
            return true;
        }
    }

    // Tier 4b: Reasonable single-line focused control bounds
    LONG elemW = focusedElemRc.right - focusedElemRc.left;
    LONG elemH = focusedElemRc.bottom - focusedElemRc.top;
    if (elemH >= 12 && elemH <= 120 && elemW >= 40) {
        RECT rc = { focusedElemRc.left + 8, focusedElemRc.top, focusedElemRc.left + 10, focusedElemRc.bottom };
        if (IsReasonableCaretRect(rc)) {
            outRect = rc;
            return true;
        }
    }

    // Tier 4c: Mouse cursor if inside foreground window
    POINT pt{};
    RECT fgRc{};
    if (GetCursorPos(&pt) && GetWindowRect(foregroundHwnd, &fgRc) && PtInRect(&fgRc, pt)) {
        RECT rc = { pt.x, pt.y, pt.x + 2, pt.y + 18 };
        if (IsReasonableCaretRect(rc)) {
            outRect = rc;
            return true;
        }
    }

    return false;
}

} // namespace Platform
