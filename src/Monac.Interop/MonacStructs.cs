using System;
using System.Runtime.InteropServices;

namespace Monac.Interop;

public enum MonacEolMode : int
{
    Lf = 0,
    CrLf = 1,
}

public enum MonacWrapMode : int
{
    Off = 0,
    Word = 1,
}

public enum MonacStickiness : int
{
    AlwaysGrows = 0,
    NeverGrows = 1,
    GrowsOnlyBefore = 2,
    GrowsOnlyAfter = 3,
}

public enum MonacUnderlineStyle : int
{
    None = 0,
    Solid = 1,
    SquigglyError = 2,
    SquigglyWarning = 3,
    SquigglyInfo = 4,
}

public enum MonacCompletionKind : int
{
    Text = 0,
    Method = 1,
    Function = 2,
    Constructor = 3,
    Field = 4,
    Variable = 5,
    Class = 6,
    Interface = 7,
    Module = 8,
    Property = 9,
    Keyword = 10,
    Snippet = 11,
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacPos
{
    public uint Line;
    public uint Col;

    public MonacPos(uint line, uint col)
    {
        Line = line;
        Col = col;
    }
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacRange
{
    public MonacPos Start;
    public MonacPos End;

    public MonacRange(MonacPos start, MonacPos end)
    {
        Start = start;
        End = end;
    }
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacViewPos
{
    public uint ViewLine;
    public uint ViewCol;
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacSelection
{
    public MonacPos Anchor;
    public MonacPos Active;
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacRectF
{
    public float Left;
    public float Top;
    public float Right;
    public float Bottom;
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacTheme
{
    public uint StructSize;
    public uint Bg;
    public uint Fg;
    public uint CurrentLineBg;
    public uint SelectionBg;
    public uint GutterBg;
    public uint GutterFg;
    public uint GutterActiveFg;
    public uint IndentGuide;
    public uint Caret;
    public uint ScrollbarThumb;
    public uint BadgeBg;
    public uint BadgeFg;
    public uint BadgeBorder;

    public static int NativeSize => Marshal.SizeOf<MonacTheme>();
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacOptions
{
    public uint StructSize;
    public nint FontFamily;
    public float FontSize;
    public uint TabSize;
    public byte InsertSpaces;
    public MonacWrapMode WrapMode;
    public MonacEolMode EolMode;
    public byte ShowLineNumbers;
    public byte ShowIndentGuides;
    public nint Theme;

    public static int NativeSize => Marshal.SizeOf<MonacOptions>();
}

[StructLayout(LayoutKind.Sequential)]
public unsafe struct MonacTextEdit
{
    public MonacRange Range;
    public char* Text;
    public nuint Len;
}

[StructLayout(LayoutKind.Sequential)]
public unsafe struct MonacInlay
{
    public MonacPos Pos;
    public char* Text;
    public uint FgColor;
    public uint BgColor;
}

[StructLayout(LayoutKind.Sequential)]
public unsafe struct MonacDecoration
{
    public MonacRange Range;
    public MonacStickiness Stickiness;
    public byte CollapseOnDelete;
    public uint FgColor;
    public uint BgColor;
    public uint BorderColor;
    public uint UnderlineColor;
    public MonacUnderlineStyle UnderlineStyle;
    public uint GutterColor;
    public byte GutterIcon;
    public char* HoverText;
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacToken
{
    public uint StartCol;
    public uint Length;
    public uint StyleId;
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacTokenStyle
{
    public uint FgColor;
    public byte Bold;
    public byte Italic;
}

[StructLayout(LayoutKind.Sequential)]
public unsafe struct MonacFoldRange
{
    public MonacRange Range;
    public char* Placeholder;
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacLexerVtable
{
    public uint StructSize;
    public nint InitialState;
    public nint TokenizeLine;
    public nint FoldRanges;

    public static int NativeSize => Marshal.SizeOf<MonacLexerVtable>();
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacSemanticToken
{
    public uint Line;
    public uint Col;
    public uint Len;
    public uint StyleId;
}

[StructLayout(LayoutKind.Sequential)]
public unsafe struct MonacCompletionItem
{
    public char* Label;
    public char* Detail;
    public char* InsertText;
    public MonacCompletionKind Kind;
    public byte HasTextEdit;
    public MonacRange EditRange;
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacCallbacks
{
    public uint StructSize;
    public nint OnTextChanged;
    public nint OnCursorChanged;
    public nint OnHoverRequest;
    public nint OnCompletionRequest;
    public nint OnFoldToggled;

    public static int NativeSize => Marshal.SizeOf<MonacCallbacks>();
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacFrameStats
{
    public uint FrameCount;
    public double MinMs;
    public double AvgMs;
    public double P95Ms;
    public double MaxMs;
}

/// <summary>Provides a typed view over the native monac_lexer_vtable_t layout.</summary>
public static class MonacNativeSizes
{
    public static void Validate()
    {
        // These are asserted by the interop tests; mismatches indicate struct layout drift.
        _ = MonacTheme.NativeSize;
        _ = MonacOptions.NativeSize;
        _ = MonacLexerVtable.NativeSize;
        _ = MonacCallbacks.NativeSize;
    }
}
