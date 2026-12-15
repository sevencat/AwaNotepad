using System;
using AwAUI.UI;
using Monac.Interop;

namespace AwaNotepad.Services;

/// <summary>Light/dark palette shared between AwAUI shell and the native monac editor.</summary>
public sealed class AppTheme
{
    public State<bool> IsDark { get; } = new(false);

    public event Action? Changed;

    public MonacTheme CurrentNativeTheme => IsDark.Value ? DarkTheme : LightTheme;

    public void SetDark(bool dark)
    {
        if (IsDark.Value != dark)
        {
            IsDark.Value = dark;
            Changed?.Invoke();
        }
    }

    public void Toggle() => SetDark(!IsDark.Value);

    public static readonly MonacTheme LightTheme = new()
    {
        Bg = 0xFFFFFFFF,
        Fg = 0xFF1F1F1F,
        CurrentLineBg = 0xFFF3F7FD,
        SelectionBg = 0xFFADD6FF,
        GutterBg = 0xFFF3F3F3,
        GutterFg = 0xFF8C8C8C,
        GutterActiveFg = 0xFF1F1F1F,
        IndentGuide = 0xFFE1E1E1,
        Caret = 0xFF1F1F1F,
        ScrollbarThumb = 0xFFC2C2C2,
        BadgeBg = 0xFFE8EEF8,
        BadgeFg = 0xFF334155,
        BadgeBorder = 0xFFB7C7DE,
    };

    public static readonly MonacTheme DarkTheme = new()
    {
        Bg = 0xFF1E1E2E,
        Fg = 0xFFCDD6F4,
        CurrentLineBg = 0xFF262637,
        SelectionBg = 0xFF3B4A6B,
        GutterBg = 0xFF181825,
        GutterFg = 0xFF6C7086,
        GutterActiveFg = 0xFFCDD6F4,
        IndentGuide = 0xFF313244,
        Caret = 0xFFF5E0DC,
        ScrollbarThumb = 0x806C7086,
        BadgeBg = 0xFF2C3E55,
        BadgeFg = 0xFFD8DEE9,
        BadgeBorder = 0xFF4C6A92,
    };

    public static void ApplyTokenStyles(MonacEditor editor, bool dark)
    {
        if (dark)
        {
            Set(editor, 0, 0xFFCDD6F4, false, false); // default
            Set(editor, 1, 0xFF89B4FA, false, false); // json key
            Set(editor, 2, 0xFFA6E3A1, false, false); // string
            Set(editor, 3, 0xFFFAB387, false, false); // number
            Set(editor, 4, 0xFFCBA6F7, false, false); // bool
            Set(editor, 5, 0xFFCBA6F7, false, false); // null
            Set(editor, 6, 0xFF9399B2, false, false); // punct
            Set(editor, 7, 0xFF6C7086, false, true);  // comment
            Set(editor, 8, 0xFFF38BA8, false, false); // error
            Set(editor, 9, 0xFFCBA6F7, false, false); // keyword
            Set(editor, 10, 0xFFF9E2AF, false, false); // type
            Set(editor, 11, 0xFF89B4FA, false, false); // function
            Set(editor, 12, 0xFFCDD6F4, false, false); // variable
            Set(editor, 13, 0xFF94E2D5, false, false); // property
            Set(editor, 14, 0xFF89DCEB, false, false); // operator
            Set(editor, 15, 0xFFF5C2E7, false, false); // preproc
        }
        else
        {
            Set(editor, 0, 0xFF1F1F1F, false, false);
            Set(editor, 1, 0xFF0451A5, false, false);
            Set(editor, 2, 0xFFA31515, false, false);
            Set(editor, 3, 0xFF098658, false, false);
            Set(editor, 4, 0xFF0000FF, false, false);
            Set(editor, 5, 0xFF0000FF, false, false);
            Set(editor, 6, 0xFF333333, false, false);
            Set(editor, 7, 0xFF008000, false, true);
            Set(editor, 8, 0xFFE51400, false, false);
            Set(editor, 9, 0xFF0000FF, false, false);
            Set(editor, 10, 0xFF267F99, false, false);
            Set(editor, 11, 0xFF795E26, false, false);
            Set(editor, 12, 0xFF001080, false, false);
            Set(editor, 13, 0xFF001080, false, false);
            Set(editor, 14, 0xFF333333, false, false);
            Set(editor, 15, 0xFF808080, false, false);
        }
    }

    private static void Set(MonacEditor editor, uint styleId, uint color, bool bold, bool italic)
    {
        editor.SetTokenStyle(styleId, new MonacTokenStyle
        {
            FgColor = color,
            Bold = (byte)(bold ? 1 : 0),
            Italic = (byte)(italic ? 1 : 0),
        });
    }
}
