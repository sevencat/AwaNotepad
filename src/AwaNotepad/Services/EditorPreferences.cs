using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;

namespace AwaNotepad.Services;

/// <summary>Persistent user preferences (font, theme, indentation, recent files).</summary>
public sealed class EditorPreferences
{
    private const int MaxRecentFiles = 10;
    private readonly List<string> _recentFiles = new();

    public string FontFamily { get; set; } = "Consolas";
    public string UiFontFamily { get; set; } = "Segoe UI";
    public string Language { get; set; } = Localization.ZhCnCode;
    public float FontSize { get; set; } = 14f;
    public int TabSize { get; set; } = 4;
    public bool InsertSpaces { get; set; } = true;
    public bool DarkTheme { get; set; }
    public bool WordWrap { get; set; }
    public bool ShowLineNumbers { get; set; } = true;
    public bool ShowIndentGuides { get; set; } = true;
    public bool ShowToolbar { get; set; } = true;
    public bool ShowSidebar { get; set; } = true;
    public bool MarkdownPreview { get; set; }
    /// <summary>Fraction of the workspace width taken by the editor pane when the Markdown preview is shown (0.15–0.85).</summary>
    public double EditorPaneRatio { get; set; } = 0.55;
    public string SidebarRoot { get; set; } = string.Empty;
    public IReadOnlyList<string> RecentFiles => _recentFiles;

    /// <summary>Optional override used by tests so they never touch the real user profile.</summary>
    public static string? OverrideDirectory { get; set; }

    public static string SettingsDirectory =>
        OverrideDirectory ?? Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData), "AwaNotepad");

    public static string SettingsPath => Path.Combine(SettingsDirectory, "AwaNotepad.ini");

    public static EditorPreferences Load()
    {
        var prefs = new EditorPreferences();
        try
        {
            if (File.Exists(SettingsPath))
            {
                foreach (string raw in File.ReadLines(SettingsPath))
                {
                    string line = raw.Trim();
                    if (line.Length == 0 || line.StartsWith(';') || line.StartsWith('#') || line.StartsWith('['))
                    {
                        continue;
                    }
                    int eq = line.IndexOf('=');
                    if (eq <= 0)
                    {
                        continue;
                    }
                    string key = line[..eq].Trim();
                    string value = line[(eq + 1)..].Trim();
                    prefs.Apply(key, value);
                }
            }
        }
        catch
        {
            // Corrupt or unreadable settings fall back to defaults.
        }
        return prefs;
    }

    private void Apply(string key, string value)
    {
        switch (key.ToLowerInvariant())
        {
            case "fontfamily":
                if (!string.IsNullOrWhiteSpace(value)) FontFamily = value;
                break;
            case "uifontfamily":
                if (!string.IsNullOrWhiteSpace(value)) UiFontFamily = value;
                break;
            case "language":
                if (!string.IsNullOrWhiteSpace(value)) Language = Localization.NormalizeCode(value);
                break;
            case "fontsize":
                if (float.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out float size) && size >= 6f && size <= 72f)
                    FontSize = size;
                break;
            case "tabsize":
                if (int.TryParse(value, out int tab) && tab >= 1 && tab <= 16) TabSize = tab;
                break;
            case "insertspaces":
                InsertSpaces = ParseBool(value, InsertSpaces);
                break;
            case "darktheme":
                DarkTheme = ParseBool(value, DarkTheme);
                break;
            case "wordwrap":
                WordWrap = ParseBool(value, WordWrap);
                break;
            case "showlinenumbers":
                ShowLineNumbers = ParseBool(value, ShowLineNumbers);
                break;
            case "showindentguides":
                ShowIndentGuides = ParseBool(value, ShowIndentGuides);
                break;
            case "showtoolbar":
                ShowToolbar = ParseBool(value, ShowToolbar);
                break;
            case "showsidebar":
                ShowSidebar = ParseBool(value, ShowSidebar);
                break;
            case "markdownpreview":
                MarkdownPreview = ParseBool(value, MarkdownPreview);
                break;
            case "editorpaneratio":
                if (double.TryParse(value, NumberStyles.Float, CultureInfo.InvariantCulture, out double ratio) && ratio >= 0.15 && ratio <= 0.85)
                    EditorPaneRatio = ratio;
                break;
            case "sidebarroot":
                SidebarRoot = value;
                break;
            case "recent":
                _recentFiles.Clear();
                foreach (string item in value.Split('|', StringSplitOptions.RemoveEmptyEntries))
                {
                    if (!string.IsNullOrWhiteSpace(item) && !_recentFiles.Contains(item, StringComparer.OrdinalIgnoreCase))
                    {
                        _recentFiles.Add(item);
                    }
                }
                break;
        }
    }

    public void AddRecentFile(string path)
    {
        if (string.IsNullOrWhiteSpace(path))
        {
            return;
        }
        _recentFiles.RemoveAll(p => string.Equals(p, path, StringComparison.OrdinalIgnoreCase));
        _recentFiles.Insert(0, path);
        if (_recentFiles.Count > MaxRecentFiles)
        {
            _recentFiles.RemoveRange(MaxRecentFiles, _recentFiles.Count - MaxRecentFiles);
        }
    }

    public void ClearRecentFiles() => _recentFiles.Clear();

    public void Save()
    {
        try
        {
            Directory.CreateDirectory(SettingsDirectory);
            var sb = new StringBuilder();
            sb.AppendLine("; AwaNotepad settings (Notepad4.ini style)");
            sb.AppendLine("FontFamily=" + FontFamily);
            sb.AppendLine("UiFontFamily=" + UiFontFamily);
            sb.AppendLine("Language=" + Localization.NormalizeCode(Language));
            sb.AppendLine("FontSize=" + FontSize.ToString(CultureInfo.InvariantCulture));
            sb.AppendLine("TabSize=" + TabSize.ToString(CultureInfo.InvariantCulture));
            sb.AppendLine("InsertSpaces=" + (InsertSpaces ? "1" : "0"));
            sb.AppendLine("DarkTheme=" + (DarkTheme ? "1" : "0"));
            sb.AppendLine("WordWrap=" + (WordWrap ? "1" : "0"));
            sb.AppendLine("ShowLineNumbers=" + (ShowLineNumbers ? "1" : "0"));
            sb.AppendLine("ShowIndentGuides=" + (ShowIndentGuides ? "1" : "0"));
            sb.AppendLine("ShowToolbar=" + (ShowToolbar ? "1" : "0"));
            sb.AppendLine("ShowSidebar=" + (ShowSidebar ? "1" : "0"));
            sb.AppendLine("MarkdownPreview=" + (MarkdownPreview ? "1" : "0"));
            sb.AppendLine("EditorPaneRatio=" + EditorPaneRatio.ToString("0.####", CultureInfo.InvariantCulture));
            sb.AppendLine("SidebarRoot=" + SidebarRoot);
            sb.AppendLine("Recent=" + string.Join("|", _recentFiles));
            File.WriteAllText(SettingsPath, sb.ToString(), new UTF8Encoding(false));
        }
        catch
        {
            // Settings persistence must never crash the editor.
        }
    }

    private static bool ParseBool(string value, bool fallback)
    {
        if (value == "1" || value.Equals("true", StringComparison.OrdinalIgnoreCase) || value.Equals("yes", StringComparison.OrdinalIgnoreCase))
        {
            return true;
        }
        if (value == "0" || value.Equals("false", StringComparison.OrdinalIgnoreCase) || value.Equals("no", StringComparison.OrdinalIgnoreCase))
        {
            return false;
        }
        return fallback;
    }
}
