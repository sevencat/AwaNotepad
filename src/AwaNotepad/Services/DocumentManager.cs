using System;
using System.Collections.Generic;
using System.IO;
using AwAUI.UI;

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
        Localization.Changed += OnLanguageChanged;
    }

    public void Dispose()
    {
        Localization.Changed -= OnLanguageChanged;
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
            DocumentSession session = CreateNewSession(null, string.Empty, TextEncodingKind.Utf8, LineEnding.CrLf, LanguageMap.PlainText);
            AddSession(session, activate: true);
            return session;
        }
        return _sessions[0];
    }

    public DocumentSession NewDocument()
    {
        DocumentSession session = CreateNewSession(null, string.Empty, TextEncodingKind.Utf8, LineEnding.CrLf, LanguageMap.PlainText);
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
        var session = new DocumentSession(_nextId++, untitledNumber, _prefs)
        {
            WrapMode = _prefs.WordWrap,
            ShowLineNumbers = _prefs.ShowLineNumbers,
            ShowIndentGuides = _prefs.ShowIndentGuides,
        };
        if (path != null)
        {
            session.SetFilePath(path);
        }
        session.LoadText(textLf, encoding, lineEnding, language);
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

    public void ApplySettingsChanged()
    {
        foreach (DocumentSession session in _sessions)
        {
            session.WrapMode = _prefs.WordWrap;
            session.ShowLineNumbers = _prefs.ShowLineNumbers;
            session.ShowIndentGuides = _prefs.ShowIndentGuides;
        }
        UpdateStatus();
        BumpTabs();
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
                continue;
            }

            try
            {
                LoadedText loaded = TextFileService.LoadFile(path);
                LanguageInfo language = LanguageMap.FromPath(path);
                DocumentSession session = CreateNewSession(path, loaded.Text, loaded.Encoding, loaded.LineEnding, language);
                session.IsLargeFile = loaded.ByteCount >= 10 * 1024 * 1024;
                AddSession(session, activate: true);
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
        TextFileService.SaveFile(path, session.TextLf, session.Encoding, session.LineEnding);
        LanguageInfo language = LanguageMap.FromPath(path);
        bool languageChanged = language.Id != session.Language.Id;
        session.MarkSaved(path, session.Encoding, session.LineEnding, language);
        _prefs.AddRecentFile(path);
        _prefs.Save();
        if (languageChanged)
        {
            ActiveDocumentChanged?.Invoke(Active);
        }
        BumpTabs();
        UpdateStatus();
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
        if (ReferenceEquals(session, Active))
        {
            ActiveDocumentChanged?.Invoke(session);
        }
        BumpTabs();
        UpdateStatus();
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

        BumpTabs();
        DocumentsChanged?.Invoke();
        UpdateStatus();
    }

    /// <summary>Called by the shell after the editor control produced new text for the active session.</summary>
    public void NotifyDocumentEdited(DocumentSession session)
    {
        if (!ReferenceEquals(session, Active))
        {
            return;
        }
        BumpTabs();
        UpdateStatus();
    }

    public void UpdateCursor(DocumentSession session, int line, int column)
    {
        if (!ReferenceEquals(session, Active))
        {
            return;
        }
        session.SetCursor(line, column);
        UpdateStatus();
    }

    public void SetEncoding(DocumentSession session, TextEncodingKind encoding)
    {
        session.Encoding = encoding;
        BumpTabs();
        UpdateStatus();
    }

    public void SetLineEnding(DocumentSession session, LineEnding eol)
    {
        session.LineEnding = eol;
        BumpTabs();
        UpdateStatus();
    }

    public void NotifyViewChanged(DocumentSession session)
    {
        BumpTabs();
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
        string wrap = s.WrapMode ? Localization.T("status.wrap") : Localization.T("status.noWrap");
        return s.IsReadOnly ? Localization.Format("status.mode", Localization.T("status.readOnly"), wrap) : wrap;
    }

    private static string BuildTitle(DocumentSession s)
    {
        string name = s.DisplayName + (s.IsModified ? "*" : "");
        return $"{name} - {Localization.T("app.name")}";
    }

    public void SavePreferences() => _prefs.Save();

    public void ReloadPreferences()
    {
        // preferences object is shared; callers mutate then call ApplySettingsChanged.
    }
}
