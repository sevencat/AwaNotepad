using System.Linq;
using AwaNotepad.Services;
using Monac.Interop;
using Xunit;

namespace AwaNotepad.Tests;

public class MonacEditorTests
{
    private static MonacEditor CreateEditor(string text = "")
    {
        MonacEditor editor = MonacEditor.Create(new MonacEditorOptions
        {
            FontFamily = "Consolas",
            FontSize = 14,
            TabSize = 4,
            InsertSpaces = true,
            EolMode = MonacEolMode.CrLf,
        });
        if (text.Length > 0)
        {
            editor.SetText(TextFileService.NormalizeToLf(text));
        }
        return editor;
    }

    [Fact]
    public void SetAndGetTextRoundTripsLf()
    {
        using MonacEditor editor = CreateEditor();
        editor.SetText("alpha\nbeta\ngamma");
        Assert.Equal("alpha\nbeta\ngamma", editor.GetText());
        Assert.Equal(3, editor.LineCount);
        Assert.Equal("beta", editor.GetLine(1));
    }

    [Fact]
    public void CustomLexerTokenizesCSharp()
    {
        using MonacEditor editor = CreateEditor();
        Assert.True(CodeLexer.TryGetLexer("csharp", out MonacLexerVtable vtable, out nint ud));
        editor.SetCustomLexer(vtable, ud);
        editor.SetText("public class Foo\n{\n    // comment\n    int x = 1;\n}");
        Assert.True(editor.GetLineTokenCount(0) > 0);
        Assert.True(editor.GetLineTokenCount(2) > 0);
        Assert.True(editor.GetLineTokenCount(3) > 0);
    }

    [Fact]
    public void CustomLexerTokenizesIniAndXml()
    {
        using MonacEditor ini = CreateEditor();
        Assert.True(CodeLexer.TryGetLexer("ini", out MonacLexerVtable iv, out nint iud));
        ini.SetCustomLexer(iv, iud);
        ini.SetText("[section]\nkey=value");
        Assert.True(ini.GetLineTokenCount(0) > 0);
        Assert.True(ini.GetLineTokenCount(1) > 0);

        using MonacEditor xml = CreateEditor();
        Assert.True(CodeLexer.TryGetLexer("xml", out MonacLexerVtable xv, out nint xud));
        xml.SetCustomLexer(xv, xud);
        xml.SetText("<root attr=\"1\">text</root>");
        Assert.True(xml.GetLineTokenCount(0) > 0);
    }

    [Fact]
    public void BuiltinJsonLexerWorks()
    {
        using MonacEditor editor = CreateEditor();
        editor.SetLanguage("json");
        editor.SetText("{\"a\": [1, 2, 3]}");
        Assert.True(editor.GetLineTokenCount(0) > 0);
    }

    [Fact]
    public void UndoAndRedoRestoreText()
    {
        using MonacEditor editor = CreateEditor("hello");
        editor.SetSelections(new[] { new MonacSelection { Anchor = new MonacPos(0, 5), Active = new MonacPos(0, 5) } });
        editor.InsertTextAtCursors(" world");
        Assert.Equal("hello world", editor.GetText());
        editor.Undo();
        Assert.Equal("hello", editor.GetText());
        editor.Redo();
        Assert.Equal("hello world", editor.GetText());
    }

    [Fact]
    public void FindBarCountsMatches()
    {
        using MonacEditor editor = CreateEditor("one two one two one");
        editor.FindBarOpen(false);
        editor.FindBarSetQuery("one");
        Assert.Equal(3, editor.FindBarMatchCount);
        editor.FindBarClose();
    }

    [Fact]
    public void DuplicateLineCommand()
    {
        using MonacEditor editor = CreateEditor("first\nsecond\nthird");
        editor.SetSelections(new[] { new MonacSelection { Anchor = new MonacPos(1, 2), Active = new MonacPos(1, 2) } });
        TextCommands.DuplicateLine(editor);
        Assert.Equal("first\nsecond\nsecond\nthird", editor.GetText());
    }

    [Fact]
    public void DeleteLineCommand()
    {
        using MonacEditor editor = CreateEditor("first\nsecond\nthird");
        editor.SetSelections(new[] { new MonacSelection { Anchor = new MonacPos(1, 0), Active = new MonacPos(1, 0) } });
        TextCommands.DeleteLine(editor);
        Assert.Equal("first\nthird", editor.GetText());
    }

    [Fact]
    public void MoveLineAndSortAndTrimCommands()
    {
        using MonacEditor editor = CreateEditor("b  \na\t\nc");
        TextCommands.TrimTrailingBlanks(editor);
        Assert.Equal("b\na\nc", editor.GetText());

        TextCommands.SortLines(editor, descending: false, ignoreCase: true);
        Assert.Equal("a\nb\nc", editor.GetText());

        editor.SetSelections(new[] { new MonacSelection { Anchor = new MonacPos(0, 0), Active = new MonacPos(0, 0) } });
        TextCommands.MoveLine(editor, 1);
        Assert.Equal("b\na\nc", editor.GetText());
    }

    [Fact]
    public void CaseConversionCommands()
    {
        using MonacEditor editor = CreateEditor("Hello World");
        editor.SetSelections(new[] { new MonacSelection { Anchor = new MonacPos(0, 0), Active = new MonacPos(0, 0) } });
        TextCommands.ConvertCase(editor, TextCommands.CaseStyle.Upper);
        Assert.Equal("HELLO WORLD", editor.GetText());
        TextCommands.ConvertCase(editor, TextCommands.CaseStyle.Lower);
        Assert.Equal("hello world", editor.GetText());
        TextCommands.ConvertCase(editor, TextCommands.CaseStyle.Title);
        Assert.Equal("Hello World", editor.GetText());
    }

    [Fact]
    public void RemoveBlankAndMergeBlankLines()
    {
        using MonacEditor editor = CreateEditor("a\n\n\nb\n\nc");
        TextCommands.MergeBlankLines(editor);
        Assert.Equal("a\n\nb\n\nc", editor.GetText());
        TextCommands.RemoveBlankLines(editor);
        Assert.Equal("a\nb\nc", editor.GetText());
    }

    [Fact]
    public void GoToLineAndInsertTextAtCaret()
    {
        using MonacEditor editor = CreateEditor("line1\nline2\nline3");
        TextCommands.GoToLine(editor, 2, 3);
        TextCommands.InsertAtCaret(editor, "X");
        Assert.Equal("line1\nliXne2\nline3", editor.GetText());
    }

    [Fact]
    public void InsertDateTimeVariants()
    {
        using MonacEditor editor = CreateEditor("");
        TextCommands.InsertDateTime(editor, TextCommands.DateTimeKind.ShortDate);
        string text = editor.GetText();
        Assert.Equal(10, text.Length);
        Assert.Equal('-', text[4]);
        Assert.Equal('-', text[7]);
    }

    [Fact]
    public void SelectionAwareCaseConversion()
    {
        using MonacEditor editor = CreateEditor("hello world\nsecond line");
        editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(0, 0), Active = new MonacPos(0, 5) },
        });
        TextCommands.ConvertCase(editor, TextCommands.CaseStyle.Upper);
        Assert.Equal("HELLO world\nsecond line", editor.GetText());
        MonacSelection[] sels = editor.GetSelections();
        Assert.Equal(new MonacPos(0, 0), sels[0].Anchor);
        Assert.Equal(new MonacPos(0, 5), sels[0].Active);
    }

    [Fact]
    public void SelectionAwareSortAndTrim()
    {
        using MonacEditor editor = CreateEditor("z\ny\nx  ");
        editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(0, 0), Active = new MonacPos(2, 3) },
        });
        TextCommands.SortLines(editor, descending: false, ignoreCase: true);
        Assert.Equal("x  \ny\nz", editor.GetText());
        TextCommands.TrimTrailingBlanks(editor);
        Assert.Equal("x\ny\nz", editor.GetText());
    }

    [Fact]
    public void DocumentWideCleanupWithoutSelection()
    {
        using MonacEditor editor = CreateEditor("b  \n\na\t\nc");
        TextCommands.TrimTrailingBlanks(editor);
        Assert.Equal("b\n\na\nc", editor.GetText());
        TextCommands.RemoveBlankLines(editor);
        Assert.Equal("b\na\nc", editor.GetText());
    }

    [Fact]
    public void SelectionAwareDuplicateAndDeleteLines()
    {
        using MonacEditor editor = CreateEditor("a\nb\nc\nd");
        editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(1, 0), Active = new MonacPos(2, 0) },
        });
        TextCommands.DuplicateLine(editor);
        Assert.Equal("a\nb\nb\nc\nd", editor.GetText());

        editor.SetText("a\nb\nc\nd");
        editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(1, 0), Active = new MonacPos(2, 0) },
        });
        TextCommands.DeleteLine(editor);
        Assert.Equal("a\nc\nd", editor.GetText());

        editor.SetText("a\nb\nc\nd");
        editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(1, 0), Active = new MonacPos(2, 2) },
        });
        TextCommands.DuplicateLine(editor);
        Assert.Equal("a\nb\nc\nb\nc\nd", editor.GetText());
    }

    [Fact]
    public void InsertReplacesSelection()
    {
        using MonacEditor editor = CreateEditor("abcDEFghi");
        editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(0, 3), Active = new MonacPos(0, 6) },
        });
        TextCommands.InsertAtCaret(editor, "X");
        Assert.Equal("abcXghi", editor.GetText());
    }
}
