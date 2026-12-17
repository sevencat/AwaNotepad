#pragma once

#include <string>

struct ThemePalette
{
    COLORREF bg;
    COLORREF fg;
    COLORREF muted;
    COLORREF border;
    COLORREF toolbarBg;
    COLORREF toolbarBorder;
    COLORREF tabbarBg;
    COLORREF tabBg;
    COLORREF tabActiveBg;
    COLORREF tabFg;
    COLORREF tabActiveFg;
    COLORREF tabHover;
    COLORREF statusBg;
    COLORREF statusFg;
    COLORREF accent;
    COLORREF editorBg;
    COLORREF buttonHover;
    COLORREF buttonActive;
    COLORREF dialogBg;
    COLORREF inputBg;
};

namespace theme
{
    // Colours used by the Scintilla editor surface (light/dark aware).
    struct EditorColors
    {
        COLORREF bg;
        COLORREF fg;
        COLORREF currentLineBg;
        COLORREF selectionBg;
        COLORREF selectionFg;
        COLORREF gutterBg;
        COLORREF gutterFg;
        COLORREF gutterActiveFg;
        COLORREF indentGuide;
        COLORREF foldLine;
        COLORREF caret;
        COLORREF scrollbarThumb;
    };

    bool IsDark();
    void SetDark(bool dark);
    const ThemePalette& Palette();
    COLORREF Color(uint32_t argb);
    EditorColors EditorColorsForTheme();
    void ApplyWindowDark(HWND hwnd, bool dark);
    int Scale(int px, UINT dpi);
    UINT DpiOf(HWND hwnd);
}
