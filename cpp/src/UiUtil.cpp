#include "common.h"
#include "UiUtil.h"
#include "Theme.h"

namespace ui
{
    HFONT CreateFontPx(const std::wstring& family, int px, UINT dpi, bool bold)
    {
        LOGFONTW lf{};
        lf.lfHeight = -theme::Scale(px, dpi);
        lf.lfWeight = bold ? FW_SEMIBOLD : FW_NORMAL;
        lf.lfCharSet = DEFAULT_CHARSET;
        lf.lfQuality = CLEARTYPE_QUALITY;
        wcsncpy_s(lf.lfFaceName, family.c_str(), _TRUNCATE);
        return ::CreateFontIndirectW(&lf);
    }

    HFONT CreateIconFont(int px, UINT dpi)
    {
        return CreateFontPx(L"Segoe MDL2 Assets", px, dpi);
    }

    void FillRectColor(HDC hdc, const RECT& rc, COLORREF color)
    {
        HBRUSH brush = ::CreateSolidBrush(color);
        ::FillRect(hdc, &rc, brush);
        ::DeleteObject(brush);
    }

    void FillBorder(HDC hdc, const RECT& rc, COLORREF color, int thickness)
    {
        RECT top{ rc.left, rc.top, rc.right, rc.top + thickness };
        RECT bottom{ rc.left, rc.bottom - thickness, rc.right, rc.bottom };
        RECT left{ rc.left, rc.top, rc.left + thickness, rc.bottom };
        RECT right{ rc.right - thickness, rc.top, rc.right, rc.bottom };
        FillRectColor(hdc, top, color);
        FillRectColor(hdc, bottom, color);
        FillRectColor(hdc, left, color);
        FillRectColor(hdc, right, color);
    }

    void DrawTextLine(HDC hdc, const std::wstring& text, const RECT& rc, COLORREF color, HFONT font, UINT format)
    {
        HGDIOBJ old = ::SelectObject(hdc, font);
        ::SetTextColor(hdc, color);
        ::SetBkMode(hdc, TRANSPARENT);
        RECT r = rc;
        ::DrawTextW(hdc, text.c_str(), (int)text.size(), &r, format | DT_NOPREFIX);
        ::SelectObject(hdc, old);
    }

    void DrawGlyph(HDC hdc, const std::wstring& glyph, const RECT& rc, COLORREF color, HFONT iconFont)
    {
        DrawTextLine(hdc, glyph, rc, color, iconFont, DT_SINGLELINE | DT_CENTER | DT_VCENTER);
    }

    void DrawRoundRect(HDC hdc, const RECT& rc, int radius, COLORREF fill)
    {
        HBRUSH brush = ::CreateSolidBrush(fill);
        HPEN pen = ::CreatePen(PS_SOLID, 1, fill);
        HGDIOBJ oldBrush = ::SelectObject(hdc, brush);
        HGDIOBJ oldPen = ::SelectObject(hdc, pen);
        ::RoundRect(hdc, rc.left, rc.top, rc.right, rc.bottom, radius * 2, radius * 2);
        ::SelectObject(hdc, oldBrush);
        ::SelectObject(hdc, oldPen);
        ::DeleteObject(brush);
        ::DeleteObject(pen);
    }

    SIZE MeasureText(HDC hdc, const std::wstring& text, HFONT font)
    {
        HGDIOBJ old = ::SelectObject(hdc, font);
        SIZE size{};
        ::GetTextExtentPoint32W(hdc, text.c_str(), (int)text.size(), &size);
        ::SelectObject(hdc, old);
        return size;
    }

    BufferedPaintDC::BufferedPaintDC(HWND hwnd, PAINTSTRUCT& ps)
        : hwnd_(hwnd), targetDc_(::BeginPaint(hwnd, &ps))
    {
        ::GetClientRect(hwnd_, &rect_);
        int w = std::max(1, (int)(rect_.right - rect_.left));
        int h = std::max(1, (int)(rect_.bottom - rect_.top));
        memDc_ = ::CreateCompatibleDC(targetDc_);
        bitmap_ = ::CreateCompatibleBitmap(targetDc_, w, h);
        oldBitmap_ = ::SelectObject(memDc_, bitmap_);
    }

    BufferedPaintDC::~BufferedPaintDC()
    {
        ::BitBlt(targetDc_, 0, 0, (int)(rect_.right - rect_.left), (int)(rect_.bottom - rect_.top), memDc_, 0, 0, SRCCOPY);
        ::SelectObject(memDc_, oldBitmap_);
        ::DeleteObject(bitmap_);
        ::DeleteDC(memDc_);
        ::EndPaint(hwnd_, nullptr);
    }
}
