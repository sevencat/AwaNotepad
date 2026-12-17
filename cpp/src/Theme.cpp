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

    EditorColors EditorColorsForTheme()
    {
        EditorColors c{};
        if (g_dark)
        {
            c.bg = RGB(0x1e, 0x1e, 0x2e);
            c.fg = RGB(0xcd, 0xd6, 0xf4);
            c.currentLineBg = RGB(0x26, 0x26, 0x37);
            c.selectionBg = RGB(0x3b, 0x4a, 0x6b);
            c.selectionFg = RGB(0xcd, 0xd6, 0xf4);
            c.gutterBg = RGB(0x18, 0x18, 0x25);
            c.gutterFg = RGB(0x6c, 0x70, 0x86);
            c.gutterActiveFg = RGB(0xcd, 0xd6, 0xf4);
            c.indentGuide = RGB(0x60, 0x5f, 0x63);
            c.foldLine = RGB(0x80, 0x80, 0x80);
            c.caret = RGB(0xf5, 0xe0, 0xdc);
            c.scrollbarThumb = RGB(0x6c, 0x70, 0x86);
        }
        else
        {
            c.bg = RGB(0xff, 0xff, 0xff);
            c.fg = RGB(0x1f, 0x1f, 0x1f);
            c.currentLineBg = RGB(0xf3, 0xf7, 0xfd);
            c.selectionBg = RGB(0xad, 0xd6, 0xff);
            c.selectionFg = RGB(0x1f, 0x1f, 0x1f);
            c.gutterBg = RGB(0xf3, 0xf3, 0xf3);
            c.gutterFg = RGB(0x8c, 0x8c, 0x8c);
            c.gutterActiveFg = RGB(0x1f, 0x1f, 0x1f);
            // Dotted indent guides and box-tree fold markers, in the Notepad4 style.
            c.indentGuide = RGB(0xff, 0x40, 0x00);
            c.foldLine = RGB(0xff, 0x40, 0x00);
            c.caret = RGB(0x1f, 0x1f, 0x1f);
            c.scrollbarThumb = RGB(0xc2, 0xc2, 0xc2);
        }
        return c;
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
