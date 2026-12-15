#include "common.h"
#include "Theme.h"

namespace theme
{
    static bool g_dark = false;

    COLORREF Color(uint32_t argb)
    {
        return RGB((argb >> 16) & 0xFF, (argb >> 8) & 0xFF, argb & 0xFF);
    }

    static const ThemePalette& LightPalette()
    {
        static const ThemePalette p = {
            RGB(0xff, 0xff, 0xff), // bg
            RGB(0x1f, 0x1f, 0x1f), // fg
            RGB(0x6b, 0x6b, 0x6b), // muted
            RGB(0xd4, 0xd4, 0xd4), // border
            RGB(0xf5, 0xf5, 0xf5), // toolbarBg
            RGB(0xdc, 0xdc, 0xdc), // toolbarBorder
            RGB(0xec, 0xec, 0xec), // tabbarBg
            RGB(0xec, 0xec, 0xec), // tabBg
            RGB(0xff, 0xff, 0xff), // tabActiveBg
            RGB(0x4a, 0x4a, 0x4a), // tabFg
            RGB(0x11, 0x11, 0x11), // tabActiveFg
            RGB(0xe2, 0xe2, 0xe2), // tabHover
            RGB(0xf0, 0xf0, 0xf0), // statusBg
            RGB(0x33, 0x33, 0x33), // statusFg
            RGB(0x00, 0x67, 0xc0), // accent
            RGB(0xff, 0xff, 0xff), // editorBg
            RGB(0xe3, 0xe3, 0xe3), // buttonHover
            RGB(0xd2, 0xd2, 0xd2), // buttonActive
            RGB(0xf7, 0xf7, 0xf7), // dialogBg
            RGB(0xff, 0xff, 0xff), // inputBg
        };
        return p;
    }

    static const ThemePalette& DarkPalette()
    {
        static const ThemePalette p = {
            RGB(0x1e, 0x1e, 0x2e), // bg
            RGB(0xcd, 0xd6, 0xf4), // fg
            RGB(0x93, 0x99, 0xb2), // muted
            RGB(0x31, 0x32, 0x44), // border
            RGB(0x25, 0x25, 0x36), // toolbarBg
            RGB(0x31, 0x32, 0x44), // toolbarBorder
            RGB(0x18, 0x18, 0x25), // tabbarBg
            RGB(0x18, 0x18, 0x25), // tabBg
            RGB(0x1e, 0x1e, 0x2e), // tabActiveBg
            RGB(0xa6, 0xad, 0xc8), // tabFg
            RGB(0xcd, 0xd6, 0xf4), // tabActiveFg
            RGB(0x26, 0x26, 0x37), // tabHover
            RGB(0x18, 0x18, 0x25), // statusBg
            RGB(0xba, 0xc2, 0xde), // statusFg
            RGB(0x89, 0xb4, 0xfa), // accent
            RGB(0x1e, 0x1e, 0x2e), // editorBg
            RGB(0x31, 0x32, 0x44), // buttonHover
            RGB(0x45, 0x47, 0x5a), // buttonActive
            RGB(0x25, 0x25, 0x36), // dialogBg
            RGB(0x1e, 0x1e, 0x2e), // inputBg
        };
        return p;
    }

    bool IsDark()
    {
        return g_dark;
    }

    void SetDark(bool dark)
    {
        g_dark = dark;
    }

    const ThemePalette& Palette()
    {
        return g_dark ? DarkPalette() : LightPalette();
    }

    monac_theme_t NativeTheme()
    {
        monac_theme_t t{};
        t.struct_size = (uint32_t)sizeof(monac_theme_t);
        if (g_dark)
        {
            t.bg = 0xFF1E1E2E;
            t.fg = 0xFFCDD6F4;
            t.current_line_bg = 0xFF262637;
            t.selection_bg = 0xFF3B4A6B;
            t.gutter_bg = 0xFF181825;
            t.gutter_fg = 0xFF6C7086;
            t.gutter_active_fg = 0xFFCDD6F4;
            t.indent_guide = 0xFF313244;
            t.caret = 0xFFF5E0DC;
            t.scrollbar_thumb = 0x806C7086;
            t.badge_bg = 0xFF2C3E55;
            t.badge_fg = 0xFFD8DEE9;
            t.badge_border = 0xFF4C6A92;
        }
        else
        {
            t.bg = 0xFFFFFFFF;
            t.fg = 0xFF1F1F1F;
            t.current_line_bg = 0xFFF3F7FD;
            t.selection_bg = 0xFFADD6FF;
            t.gutter_bg = 0xFFF3F3F3;
            t.gutter_fg = 0xFF8C8C8C;
            t.gutter_active_fg = 0xFF1F1F1F;
            t.indent_guide = 0xFFE1E1E1;
            t.caret = 0xFF1F1F1F;
            t.scrollbar_thumb = 0xFFC2C2C2;
            t.badge_bg = 0xFFE8EEF8;
            t.badge_fg = 0xFF334155;
            t.badge_border = 0xFFB7C7DE;
        }
        return t;
    }

    static void SetStyle(monac_editor_t* ed, uint32_t styleId, uint32_t color, bool bold, bool italic)
    {
        monac_token_style_t s{};
        s.fg_color = color;
        s.bold = bold;
        s.italic = italic;
        monac_set_token_style(ed, styleId, s);
    }

    void ApplyTokenStyles(monac_editor_t* ed)
    {
        if (ed == nullptr) return;
        if (g_dark)
        {
            SetStyle(ed, 0, 0xFFCDD6F4, false, false);
            SetStyle(ed, 1, 0xFF89B4FA, false, false);
            SetStyle(ed, 2, 0xFFA6E3A1, false, false);
            SetStyle(ed, 3, 0xFFFAB387, false, false);
            SetStyle(ed, 4, 0xFFCBA6F7, false, false);
            SetStyle(ed, 5, 0xFFCBA6F7, false, false);
            SetStyle(ed, 6, 0xFF9399B2, false, false);
            SetStyle(ed, 7, 0xFF6C7086, false, true);
            SetStyle(ed, 8, 0xFFF38BA8, false, false);
            SetStyle(ed, 9, 0xFFCBA6F7, false, false);
            SetStyle(ed, 10, 0xFFF9E2AF, false, false);
            SetStyle(ed, 11, 0xFF89B4FA, false, false);
            SetStyle(ed, 12, 0xFFCDD6F4, false, false);
            SetStyle(ed, 13, 0xFF94E2D5, false, false);
            SetStyle(ed, 14, 0xFF89DCEB, false, false);
            SetStyle(ed, 15, 0xFFF5C2E7, false, false);
        }
        else
        {
            SetStyle(ed, 0, 0xFF1F1F1F, false, false);
            SetStyle(ed, 1, 0xFF0451A5, false, false);
            SetStyle(ed, 2, 0xFFA31515, false, false);
            SetStyle(ed, 3, 0xFF098658, false, false);
            SetStyle(ed, 4, 0xFF0000FF, false, false);
            SetStyle(ed, 5, 0xFF0000FF, false, false);
            SetStyle(ed, 6, 0xFF333333, false, false);
            SetStyle(ed, 7, 0xFF008000, false, true);
            SetStyle(ed, 8, 0xFFE51400, false, false);
            SetStyle(ed, 9, 0xFF0000FF, false, false);
            SetStyle(ed, 10, 0xFF267F99, false, false);
            SetStyle(ed, 11, 0xFF795E26, false, false);
            SetStyle(ed, 12, 0xFF001080, false, false);
            SetStyle(ed, 13, 0xFF001080, false, false);
            SetStyle(ed, 14, 0xFF333333, false, false);
            SetStyle(ed, 15, 0xFF808080, false, false);
        }
    }

    void ApplyWindowDark(HWND hwnd, bool dark)
    {
        if (hwnd == nullptr) return;
        BOOL value = dark ? TRUE : FALSE;
        // DWMWA_USE_IMMERSIVE_DARK_MODE: 20 on current Windows 10/11, 19 on older builds.
        if (FAILED(::DwmSetWindowAttribute(hwnd, 20, &value, sizeof(value))))
        {
            ::DwmSetWindowAttribute(hwnd, 19, &value, sizeof(value));
        }
    }

    int Scale(int px, UINT dpi)
    {
        if (dpi == 0) dpi = 96;
        return ::MulDiv(px, (int)dpi, 96);
    }

    UINT DpiOf(HWND hwnd)
    {
        if (hwnd != nullptr)
        {
            UINT dpi = ::GetDpiForWindow(hwnd);
            if (dpi >= 48 && dpi <= 960) return dpi;
        }
        return 96;
    }
}
