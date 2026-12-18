using System;
using System.IO;

namespace AwaNotepad.Services;

/// <summary>
/// One open document: file metadata, encoding/EOL, and the cached LF text shown by the shared editor control.
/// The Arc code editor surface is a single self-drawn component in the shell; each tab keeps its own text,
/// cursor and view options here and the shell swaps them into the editor when the tab changes.
/// </summary>
public sealed class DocumentSession
{
    public int Id { get; }
    public string? FilePath { get; private set; }
    public int UntitledNumber { get; }

    public string DisplayName => string.IsNullOrEmpty(FilePath)
        ? Localization.Format("tab.untitled", UntitledNumber)
        : Path.GetFileName(FilePath);

    public TextEncodingKind Encoding { get; set; }
    public LineEnding LineEnding { get; set; }
    public bool IsModified { get; private set; }
    public bool IsReadOnly { get; set; }
    public bool IsLargeFile { get; set; }

    public bool WrapMode { get; set; }
    public bool ShowLineNumbers { get; set; }
    public bool ShowIndentGuides { get; set; }
    public LanguageInfo Language { get; set; }

    public int CursorLine { get; private set; }
    public int CursorColumn { get; private set; }

    /// <summary>Document text normalized to LF; kept in sync with editor edits.</summary>
    public string TextLf { get; private set; } = string.Empty;

    public DocumentSession(int id, int untitledNumber, EditorPreferences prefs)
    {
        Id = id;
        UntitledNumber = untitledNumber;
        Encoding = TextEncodingKind.Utf8;
        LineEnding = LineEnding.CrLf;
        WrapMode = prefs.WordWrap;
        ShowLineNumbers = prefs.ShowLineNumbers;
        ShowIndentGuides = prefs.ShowIndentGuides;
        Language = LanguageMap.PlainText;
    }

    public void LoadText(string textLf, TextEncodingKind encoding, LineEnding lineEnding, LanguageInfo language)
    {
        Encoding = encoding;
        LineEnding = lineEnding;
        Language = language;
        TextLf = TextFileService.NormalizeToLf(textLf);
        CursorLine = 0;
        CursorColumn = 0;
        IsModified = false;
    }

    public void MarkSaved(string path, TextEncodingKind encoding, LineEnding lineEnding, LanguageInfo language)
    {
        FilePath = path;
        Encoding = encoding;
        LineEnding = lineEnding;
        Language = language;
        IsModified = false;
    }

    public void SetFilePath(string path) => FilePath = path;

    public bool UpdateText(string textLf)
    {
        string normalized = TextFileService.NormalizeToLf(textLf);
        if (string.Equals(normalized, TextLf, StringComparison.Ordinal))
        {
            return false;
        }
        TextLf = normalized;
        IsModified = true;
        return true;
    }

    public void SetCursor(int line, int column)
    {
        CursorLine = Math.Max(0, line);
        CursorColumn = Math.Max(0, column);
    }

    public void ClearModified() => IsModified = false;
}
