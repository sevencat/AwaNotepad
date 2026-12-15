using System;
using System.Collections.Generic;
using System.IO;
using AwAUI.UI;
using Monac.Interop;

namespace AwaNotepad.Services;

public sealed record StatusSnapshot(
    string Position,
    string Encoding,
    string Eol,
    string Language,
    string Mode,
    string DocumentInfo,
    string Title);

/// <summary>Owns all open tabs and implements document-level operations.</summary>
public sealed class DocumentManager : IDisposable
{
    private readonly List<DocumentSession> _sessions = new();
    private readonly EditorPreferences _prefs;
    private readonly AppTheme _theme;
    private int _activeIndex = -1;
    private int _nextId = 1;
    private int _untitledCounter;
    private string _lastTitle = "AwaNotepad";

    public State<int> TabsRevision { get; } = new(0);
    public State<StatusSnapshot> Status { get; } = new(new StatusSnapshot(
        Localization.Format("status.position", 1, 1), "UTF-8", "CRLF", Localization.T("lang.plainText"), "", "", "AwaNotepad"));

    public event Action<DocumentSession?>? ActiveDocumentChanged;
    public event Action? DocumentsChanged;
    public event Action<string>? TitleChanged;

    public DocumentManager(EditorPreferences prefs, AppTheme theme)
    {
        _prefs = prefs;
        _theme = theme;
        _theme.Changed += ApplyThemeToAll;
        Localization.Changed += OnLanguageChanged;
    }

    public void Dispose()
    {
        _theme.Changed -= ApplyThemeToAll;
        Localization.Changed -= OnLanguageChanged;
        foreach (DocumentSession session in _sessions)
        {
            session.Dispose();
        }
        _sessions.Clear();
    }

    private void OnLanguageChanged()
    {
        BumpTabs();
        UpdateStatus();
    }

    public IReadOnlyList<DocumentSession> Sessions => _sessions;

    public DocumentSession? Active =>
        _activeIndex >= 0 && _activeIndex < _sessions.Count ? _sessions[_activeIndex] : null;

    public int ActiveIndex => _activeIndex;

    public DocumentSession CreateInitialDocument()
    {
        if (_sessions.Count == 0)
        {
            var session = CreateNewSession(null, string.Empty, TextEncodingKind.Utf8, LineEnding.CrLf, LanguageMap.PlainText);
            AddSession(session, activate: true);
            return session;
        }
        return _sessions[0];
    }

    public DocumentSession NewDocument()
    {
        var session = CreateNewSession(null, string.Empty, TextEncodingKind.Utf8, LineEnding.CrLf, LanguageMap.PlainText);
        AddSession(session, activate: true);
        return session;
    }

    private DocumentSession CreateNewSession(
        string? path,
        string textLf,
        TextEncodingKind encoding,
        LineEnding lineEnding,
        LanguageInfo language)
    {
        int untitledNumber = ++_untitledCounter;

        var options = BuildOptions(wrapMode: null, eol: lineEnding, showLineNumbers: null, showIndentGuides: null);
        MonacEditor editor = MonacEditor.Create(options);
        var session = new DocumentSession(_nextId++, editor, untitledNumber, _prefs)
        {
            Encoding = encoding,
            LineEnding = lineEnding,
            Language = language,
        };

        session.ModifiedChanged += _ => OnSessionChanged(session, metadata: true);
        session.CursorChanged += _ => OnCursorChanged(session);
        session.MetadataChanged += _ => OnSessionChanged(session, metadata: true);
        session.TextChanged += _ => OnSessionChanged(session, metadata: false);

        if (path != null)
        {
            session.SetFilePath(path);
        }

        ApplySessionOptions(session);
        session.LoadText(textLf, encoding, lineEnding, language);
        ApplyLanguage(session);
        AppTheme.ApplyTokenStyles(editor, _theme.IsDark.Value);
        return session;
    }

    private void AddSession(DocumentSession session, bool activate)
    {
        _sessions.Add(session);
        if (activate)
        {
            _activeIndex = _sessions.Count - 1;
            ActiveDocumentChanged?.Invoke(session);
        }
        BumpTabs();
        DocumentsChanged?.Invoke();
        UpdateStatus();
    }

    public MonacEditorOptions BuildOptions(
        MonacWrapMode? wrapMode,
        LineEnding eol,
        bool? showLineNumbers,
        bool? showIndentGuides)
    {
        return new MonacEditorOptions
        {
            FontFamily = _prefs.FontFamily,
            FontSize = _prefs.FontSize,
            TabSize = (uint)Math.Clamp(_prefs.TabSize, 1, 16),
            InsertSpaces = _prefs.InsertSpaces,
            WrapMode = wrapMode ?? (_prefs.WordWrap ? MonacWrapMode.Word : MonacWrapMode.Off),
            EolMode = ToNativeEol(eol),
            ShowLineNumbers = showLineNumbers ?? _prefs.ShowLineNumbers,
            ShowIndentGuides = showIndentGuides ?? _prefs.ShowIndentGuides,
            Theme = _theme.CurrentNativeTheme,
        };
    }

    private static MonacEolMode ToNativeEol(LineEnding eol) =>
        eol == LineEnding.CrLf ? MonacEolMode.CrLf : MonacEolMode.Lf;

    public MonacEditorOptions BuildOptions(DocumentSession session) =>
        BuildOptions(session.WrapMode, session.LineEnding, session.ShowLineNumbers, session.ShowIndentGuides);

    public void ApplySessionOptions(DocumentSession session)
    {
        if (session.Editor.IsDisposed)
        {
            return;
        }
        session.Editor.ApplyOptions(BuildOptions(session));
        AppTheme.ApplyTokenStyles(session.Editor, _theme.IsDark.Value);
    }

    public void ApplyLanguage(DocumentSession session)
    {
        if (session.Editor.IsDisposed)
        {
            return;
        }
        if (!session.Language.HasLexer)
        {
            session.Editor.SetLanguage(null);
            return;
        }
        if (session.Language.BuiltIn)
        {
            session.Editor.SetLanguage(session.Language.Id);
            return;
        }
        if (CodeLexer.TryGetLexer(session.Language.Id, out MonacLexerVtable vtable, out nint userdata))
        {
            session.Editor.SetCustomLexer(vtable, userdata);
        }
        else
        {
            session.Editor.SetLanguage(null);
        }
    }

    public void ApplyOptionsToAll()
    {
        foreach (DocumentSession session in _sessions)
        {
            ApplySessionOptions(session);
        }
    }

    private void ApplyThemeToAll()
    {
        foreach (DocumentSession session in _sessions)
        {
            if (!session.Editor.IsDisposed)
            {
                session.Editor.ApplyOptions(BuildOptions(session));
                AppTheme.ApplyTokenStyles(session.Editor, _theme.IsDark.Value);
            }
        }
    }

    public void ApplySettingsChanged()
    {
        foreach (DocumentSession session in _sessions)
        {
            session.WrapMode = _prefs.WordWrap ? MonacWrapMode.Word : MonacWrapMode.Off;
            session.ShowLineNumbers = _prefs.ShowLineNumbers;
            session.ShowIndentGuides = _prefs.ShowIndentGuides;
            ApplySessionOptions(session);
        }
        UpdateStatus();
    }

    public void Activate(DocumentSession session)
    {
        int index = _sessions.IndexOf(session);
        if (index < 0 || index == _activeIndex)
        {
            return;
        }
        _activeIndex = index;
        ActiveDocumentChanged?.Invoke(session);
        BumpTabs();
        UpdateStatus();
    }

    public void ActivateIndex(int index)
    {
        if (index < 0 || index >= _sessions.Count || index == _activeIndex)
        {
            return;
        }
        _activeIndex = index;
        ActiveDocumentChanged?.Invoke(_sessions[index]);
        BumpTabs();
        UpdateStatus();
    }

    public void CycleActive(int delta)
    {
        if (_sessions.Count <= 1)
        {
            return;
        }
        int next = (_activeIndex + delta) % _sessions.Count;
        if (next < 0)
        {
            next += _sessions.Count;
        }
        ActivateIndex(next);
    }

    public List<string> OpenFiles(IReadOnlyList<string> paths)
    {
        var errors = new List<string>();
        DocumentSession? lastNew = null;
        foreach (string rawPath in paths)
        {
            if (string.IsNullOrWhiteSpace(rawPath))
            {
                continue;
            }
            string path;
            try
            {
                path = Path.GetFullPath(rawPath);
            }
            catch (Exception ex)
            {
                errors.Add($"{rawPath}: {ex.Message}");
                continue;
            }

            DocumentSession? existing = FindByPath(path);
            if (existing != null)
            {
                Activate(existing);
                lastNew = null;
                continue;
            }

            try
            {
                LoadedText loaded = TextFileService.LoadFile(path);
                LanguageInfo language = LanguageMap.FromPath(path);
                DocumentSession session = CreateNewSession(path, loaded.Text, loaded.Encoding, loaded.LineEnding, language);
                AddSession(session, activate: true);
                lastNew = session;
                _prefs.AddRecentFile(path);
            }
            catch (Exception ex)
            {
                errors.Add($"{path}: {ex.Message}");
            }
        }

        if (errors.Count == 0 && _prefs.RecentFiles.Count > 0)
        {
            _prefs.Save();
        }
        return errors;
    }

    public DocumentSession? FindByPath(string path)
    {
        foreach (DocumentSession session in _sessions)
        {
            if (!string.IsNullOrEmpty(session.FilePath) &&
                string.Equals(session.FilePath, path, StringComparison.OrdinalIgnoreCase))
            {
                return session;
            }
        }
        return null;
    }

    public bool SaveSession(DocumentSession session, string path)
    {
        string textLf = session.GetTextLf();
        TextFileService.SaveFile(path, textLf, session.Encoding, session.LineEnding);
        LanguageInfo language = LanguageMap.FromPath(path);
        bool languageChanged = language.Id != session.Language.Id;
        session.MarkSaved(path, session.Encoding, session.LineEnding, language);
        _prefs.AddRecentFile(path);
        _prefs.Save();

        if (languageChanged)
        {
            ApplyLanguage(session);
        }
        ApplySessionOptions(session);
        OnSessionChanged(session, metadata: true);
        return true;
    }

    public bool ReloadSession(DocumentSession session)
    {
        if (string.IsNullOrEmpty(session.FilePath))
        {
            return false;
        }
        LoadedText loaded = TextFileService.LoadFile(session.FilePath);
        LanguageInfo language = LanguageMap.FromPath(session.FilePath);
        session.LoadText(loaded.Text, loaded.Encoding, loaded.LineEnding, language);
        ApplySessionOptions(session);
        ApplyLanguage(session);
        OnSessionChanged(session, metadata: true);
        return true;
    }

    /// <summary>Closes a session without confirmation; caller handles unsaved prompts.</summary>
    public void CloseSession(DocumentSession session)
    {
        int index = _sessions.IndexOf(session);
        if (index < 0)
        {
            return;
        }

        bool wasActive = index == _activeIndex;
        _sessions.RemoveAt(index);
        if (_sessions.Count == 0)
        {
            _activeIndex = -1;
            DocumentSession replacement = CreateNewSession(null, string.Empty, TextEncodingKind.Utf8, LineEnding.CrLf, LanguageMap.PlainText);
            _sessions.Add(replacement);
            _activeIndex = 0;
            ActiveDocumentChanged?.Invoke(replacement);
            session.Dispose();
            BumpTabs();
            DocumentsChanged?.Invoke();
            UpdateStatus();
            return;
        }

        if (wasActive)
        {
            _activeIndex = Math.Min(index, _sessions.Count - 1);
            ActiveDocumentChanged?.Invoke(_sessions[_activeIndex]);
        }
        else if (index < _activeIndex)
        {
            _activeIndex--;
        }

        session.Dispose();
        BumpTabs();
        DocumentsChanged?.Invoke();
        UpdateStatus();
    }

    public void SetEncoding(DocumentSession session, TextEncodingKind encoding)
    {
        session.Encoding = encoding;
        OnSessionChanged(session, metadata: true);
    }

    public void SetLineEnding(DocumentSession session, LineEnding eol)
    {
        session.LineEnding = eol;
        ApplySessionOptions(session);
        OnSessionChanged(session, metadata: true);
    }

    public void NotifyViewChanged(DocumentSession session)
    {
        session.NotifyViewChanged();
    }

    private void OnSessionChanged(DocumentSession session, bool metadata)
    {
        BumpTabs();
        UpdateStatus();
    }

    private void OnCursorChanged(DocumentSession session)
    {
        if (!ReferenceEquals(session, Active))
        {
            return;
        }
        UpdateStatus();
    }

    private void BumpTabs()
    {
        TabsRevision.Value++;
    }

    public void UpdateStatus()
    {
        DocumentSession? s = Active;
        if (s == null)
        {
            Status.Value = new StatusSnapshot(Localization.Format("status.position", 1, 1), "", "", "", "", "", "AwaNotepad");
            return;
        }

        int line = s.CursorLine + 1;
        int col = s.CursorColumn + 1;
        string position = Localization.Format("status.position", line, col);
        string encoding = TextFileService.EncodingLabel(s.Encoding);
        string eol = TextFileService.EolLabel(s.LineEnding);
        string language = Localization.LanguageDisplayName(s.Language);
        string mode = BuildMode(s);
        string docInfo = s.IsLargeFile ? Localization.T("status.largeFile") : "";
        string title = BuildTitle(s);

        Status.Value = new StatusSnapshot(position, encoding, eol, language, mode, docInfo, title);
        if (!string.Equals(title, _lastTitle, StringComparison.Ordinal))
        {
            _lastTitle = title;
            TitleChanged?.Invoke(title);
        }
    }

    private static string BuildMode(DocumentSession s)
    {
        string wrap = s.WrapMode == MonacWrapMode.Word ? Localization.T("status.wrap") : Localization.T("status.noWrap");
        return s.IsReadOnly ? Localization.Format("status.mode", Localization.T("status.readOnly"), wrap) : wrap;
    }

    private static string BuildTitle(DocumentSession s)
    {
        string name = s.DisplayName + (s.IsModified ? "*" : "");
        return $"{name} - {Localization.T("app.name")}";
    }

    public void SavePreferences()
    {
        _prefs.Save();
    }

    public void ReloadPreferences()
    {
        // preferences object is shared; callers mutate then call ApplySettingsChanged.
    }
}
