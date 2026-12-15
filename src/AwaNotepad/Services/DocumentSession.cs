using System;
using System.IO;
using Monac.Interop;

namespace AwaNotepad.Services;

/// <summary>One open document: file metadata, encoding/EOL, and its native monac editor instance.</summary>
public sealed class DocumentSession : IDisposable
{
    private bool _loading;
    private bool _disposed;

    public int Id { get; }
    public MonacEditor Editor { get; }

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

    public MonacWrapMode WrapMode { get; set; }
    public bool ShowLineNumbers { get; set; }
    public bool ShowIndentGuides { get; set; }
    public LanguageInfo Language { get; set; }

    public int CursorLine { get; private set; }
    public int CursorColumn { get; private set; }

    public event Action<DocumentSession>? TextChanged;
    public event Action<DocumentSession>? ModifiedChanged;
    public event Action<DocumentSession>? CursorChanged;
    public event Action<DocumentSession>? MetadataChanged;

    public DocumentSession(int id, MonacEditor editor, int untitledNumber, EditorPreferences prefs)
    {
        Id = id;
        Editor = editor;
        UntitledNumber = untitledNumber;
        Encoding = TextEncodingKind.Utf8;
        LineEnding = LineEnding.CrLf;
        WrapMode = prefs.WordWrap ? MonacWrapMode.Word : MonacWrapMode.Off;
        ShowLineNumbers = prefs.ShowLineNumbers;
        ShowIndentGuides = prefs.ShowIndentGuides;
        Language = LanguageMap.PlainText;

        Editor.TextChanged += OnTextChanged;
        Editor.CursorChanged += OnCursorChanged;
    }

    public nint Hwnd => Editor.Hwnd;

    public void LoadText(string textLf, TextEncodingKind encoding, LineEnding lineEnding, LanguageInfo language)
    {
        Encoding = encoding;
        LineEnding = lineEnding;
        Language = language;
        _loading = true;
        try
        {
            Editor.SetText(TextFileService.NormalizeToLf(textLf));
        }
        finally
        {
            _loading = false;
        }
        CursorLine = 0;
        CursorColumn = 0;
        IsModified = false;
        ModifiedChanged?.Invoke(this);
        MetadataChanged?.Invoke(this);
    }

    public string GetTextLf()
    {
        return TextFileService.NormalizeToLf(Editor.GetText());
    }

    public void MarkSaved(string path, TextEncodingKind encoding, LineEnding lineEnding, LanguageInfo language)
    {
        FilePath = path;
        Encoding = encoding;
        LineEnding = lineEnding;
        Language = language;
        IsModified = false;
        ModifiedChanged?.Invoke(this);
        MetadataChanged?.Invoke(this);
    }

    public void SetFilePath(string path)
    {
        FilePath = path;
        MetadataChanged?.Invoke(this);
    }

    public void ClearModified()
    {
        if (IsModified)
        {
            IsModified = false;
            ModifiedChanged?.Invoke(this);
        }
    }

    public void NotifyViewChanged()
    {
        ModifiedChanged?.Invoke(this);
    }

    private void OnTextChanged(MonacEditor editor, ulong versionId)
    {
        if (_loading)
        {
            return;
        }
        if (!IsModified)
        {
            IsModified = true;
            ModifiedChanged?.Invoke(this);
        }
        TextChanged?.Invoke(this);
    }

    private void OnCursorChanged(MonacEditor editor, MonacPos pos)
    {
        if (CursorLine == (int)pos.Line && CursorColumn == (int)pos.Col)
        {
            return;
        }
        CursorLine = (int)pos.Line;
        CursorColumn = (int)pos.Col;
        CursorChanged?.Invoke(this);
    }

    public void Dispose()
    {
        if (_disposed)
        {
            return;
        }
        _disposed = true;
        Editor.TextChanged -= OnTextChanged;
        Editor.CursorChanged -= OnCursorChanged;
        nint hwnd = Editor.Hwnd;
        if (hwnd != IntPtr.Zero)
        {
            Interop.EditorWindowHook.Detach(hwnd);
        }
        Editor.Dispose();
    }
}
