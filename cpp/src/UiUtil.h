#pragma once

#include <string>

namespace ui
{
    HFONT CreateFontPx(const std::wstring& family, int px, UINT dpi, bool bold = false);
    HFONT CreateIconFont(int px, UINT dpi);
    void FillRectColor(HDC hdc, const RECT& rc, COLORREF color);
    void FillBorder(HDC hdc, const RECT& rc, COLORREF color, int thickness = 1);
    void DrawTextLine(HDC hdc, const std::wstring& text, const RECT& rc, COLORREF color, HFONT font, UINT format);
    void DrawGlyph(HDC hdc, const std::wstring& glyph, const RECT& rc, COLORREF color, HFONT iconFont);
    void DrawRoundRect(HDC hdc, const RECT& rc, int radius, COLORREF fill);
    SIZE MeasureText(HDC hdc, const std::wstring& text, HFONT font);

    // Paints a single control with a double-buffered DC.
    class BufferedPaintDC
    {
    public:
        BufferedPaintDC(HWND hwnd, PAINTSTRUCT& ps);
        ~BufferedPaintDC();
        BufferedPaintDC(const BufferedPaintDC&) = delete;
        BufferedPaintDC& operator=(const BufferedPaintDC&) = delete;
        HDC get() const { return memDc_; }
        const RECT& bounds() const { return rect_; }

    private:
        HWND hwnd_ = nullptr;
        HDC targetDc_ = nullptr;
        HDC memDc_ = nullptr;
        HBITMAP bitmap_ = nullptr;
        HGDIOBJ oldBitmap_ = nullptr;
        RECT rect_{};
    };
}
