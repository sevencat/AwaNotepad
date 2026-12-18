using System;
using AwA.Arc;
using AwA.Arc.Editor;
using AwAUI.UI;
using AwaNotepad.Services;

namespace AwaNotepad.Controls;

/// <summary>
/// Hosts the single Arc <see cref="CodeEditor"/> surface shared by all tabs. Each render passes fresh props
/// (from the active session and global preferences) to a new CodeEditor instance; AwAUI adopts them onto the
/// mounted editor, so language/tokenization/style changes apply live while the editor state is preserved.
/// </summary>
public sealed class EditorHost : Component
{
    private static EditorHost? _instance;
    private CodeEditor? _mounted;
    private bool _subscribed;

    public static EditorHost? Instance => _instance;

    public static CodeEditor? CurrentEditor => _instance?._mounted;

    protected override void OnMount()
    {
        base.OnMount();
        _instance = this;
        DocumentManager docs = AppServices.Documents;
        if (docs != null)
        {
            docs.ActiveDocumentChanged += OnActiveDocumentChanged;
        }
        if (AppServices.Theme != null)
        {
            AppServices.Theme.Changed += OnThemeChanged;
        }
    }

    protected override void OnUnmount()
    {
        DocumentManager docs = AppServices.Documents;
        if (docs != null)
        {
            docs.ActiveDocumentChanged -= OnActiveDocumentChanged;
        }
        if (AppServices.Theme != null)
        {
            AppServices.Theme.Changed -= OnThemeChanged;
        }
        if (ReferenceEquals(_instance, this))
        {
            _instance = null;
        }
        base.OnUnmount();
    }

    protected override Node Build()
    {
        DocumentSession? session = AppServices.Documents?.Active;
        EditorPreferences prefs = AppServices.Preferences;
        string text = session?.TextLf ?? string.Empty;
        string languageId = ToEditorLanguageId(session?.Language ?? LanguageMap.PlainText);
        var editor = new CodeEditor
        {
            Borderless = true,
            ShowMinimap = false,
            UseVsCodeDarkModernPalette = AppServices.Theme.IsDark.Value,
            FontFamily = new[] { prefs.FontFamily },
            FontSize = prefs.FontSize,
            TabSize = Math.Clamp(prefs.TabSize, 1, 16),
            InsertSpaces = prefs.InsertSpaces,
            WordWrap = session?.WrapMode ?? prefs.WordWrap,
            ShowLineNumbers = session?.ShowLineNumbers ?? prefs.ShowLineNumbers,
            ShowIndentGuides = session?.ShowIndentGuides ?? prefs.ShowIndentGuides,
            LanguageId = languageId,
            Text = text,
            InlineStyle = "flex:1 1 auto;min-width:0;min-height:0;height:100%;",
        };
        if (_mounted == null)
        {
            _mounted = editor;
            Subscribe(editor);
        }
        return editor;
    }

    private void Subscribe(CodeEditor editor)
    {
        if (_subscribed)
        {
            return;
        }
        _subscribed = true;
        editor.TextChanged += OnEditorTextChanged;
        editor.CursorPositionChanged += OnCursorPositionChanged;
    }

    private void OnActiveDocumentChanged(DocumentSession? session)
    {
        // Force a rebuild so the fresh props (text/language/options) are adopted by the mounted editor.
        Invalidate();
    }

    private void OnThemeChanged()
    {
        Invalidate();
    }

    /// <summary>Re-applies per-session view options and global editor preferences to the mounted editor.</summary>
    public void RefreshOptions()
    {
        Invalidate();
    }

    public static void FocusEditor()
    {
        Instance?._mounted?.FocusEditor();
    }

    private void OnEditorTextChanged(object? sender, EventArgs e)
    {
        CodeEditor? editor = _mounted;
        DocumentManager? docs = AppServices.Documents;
        DocumentSession? s = docs?.Active;
        if (editor == null || s == null || docs == null)
        {
            return;
        }
        if (s.UpdateText(editor.Text ?? string.Empty))
        {
            docs.NotifyDocumentEdited(s);
        }
    }

    private void OnCursorPositionChanged(object? sender, CodeEditorCursorPositionChangedEventArgs e)
    {
        if (e == null)
        {
            return;
        }
        DocumentManager? docs = AppServices.Documents;
        DocumentSession? s = docs?.Active;
        if (s == null || docs == null)
        {
            return;
        }
        TextPosition pos = e.Position;
        // TextPosition is 1-based; DocumentSession stores 0-based line/column.
        docs.UpdateCursor(s, Math.Max(0, pos.LineNumber - 1), Math.Max(0, pos.Column - 1));
    }

    /// <summary>Maps the language list to the built-in Arc/Monarch grammar ids.</summary>
    private static string ToEditorLanguageId(LanguageInfo language)
    {
        if (!language.HasLexer)
        {
            return "plaintext";
        }
        return language.Id switch
        {
            "c" => "cpp",
            "json" or "jsonc" => "json",
            "batch" or "powershell" => "plaintext",
            _ => language.Id,
        };
    }
}
