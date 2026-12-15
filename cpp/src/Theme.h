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
    bool IsDark();
    void SetDark(bool dark);
    const ThemePalette& Palette();
    COLORREF Color(uint32_t argb);
    monac_theme_t NativeTheme();
    void ApplyTokenStyles(monac_editor_t* ed);
    void ApplyWindowDark(HWND hwnd, bool dark);
    int Scale(int px, UINT dpi);
    UINT DpiOf(HWND hwnd);
}
