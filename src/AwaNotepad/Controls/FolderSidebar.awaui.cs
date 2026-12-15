using System;
using System.Collections.Generic;
using System.IO;
using AwAUI.UI;
using AwaNotepad.Services;

namespace AwaNotepad.Controls;

public sealed class SidebarRow
{
    public string Path { get; }
    public string Name { get; }
    public bool IsDirectory { get; }
    public int Depth { get; }
    public bool Expanded { get; }

    public SidebarRow(string path, string name, bool isDirectory, int depth, bool expanded)
    {
        Path = path;
        Name = name;
        IsDirectory = isDirectory;
        Depth = depth;
        Expanded = expanded;
    }
}

public partial class FolderSidebar
{
    private const int MaxDepth = 12;

    private readonly State<int> _revision = new(0);
    private readonly HashSet<string> _expanded = new(StringComparer.OrdinalIgnoreCase);
    private readonly Dictionary<string, List<DirEntry>> _cache = new(StringComparer.OrdinalIgnoreCase);
    private string _root = string.Empty;

    private sealed class DirEntry
    {
        public string Path { get; }
        public string Name { get; }
        public bool IsDirectory { get; }

        public DirEntry(string path, string name, bool isDirectory)
        {
            Path = path;
            Name = name;
            IsDirectory = isDirectory;
        }
    }

    private static string T(string key) => Localization.T(key);

    private string SidebarClass() => "sidebar " + (AppServices.Theme.IsDark.Value ? "theme-dark" : "theme-light");

    private string SidebarStyle() => AppServices.UiFontCss();

    private static string Icon(string name) => name switch
    {
        "openFolder" => "\uE838",
        "refresh" => "\uE72C",
        _ => "\uE8B7",
    };

    private void SyncRoot()
    {
        string root = AppServices.SidebarRoot.Value ?? string.Empty;
        if (!string.Equals(root, _root, StringComparison.OrdinalIgnoreCase))
        {
            _root = root;
            _expanded.Clear();
            _cache.Clear();
        }
    }

    private bool HasRoot()
    {
        SyncRoot();
        return _root.Length > 0 && Directory.Exists(_root);
    }

    private string RootTitle()
    {
        SyncRoot();
        if (_root.Length == 0)
        {
            return string.Empty;
        }
        string trimmed = _root.TrimEnd(Path.DirectorySeparatorChar, Path.AltDirectorySeparatorChar);
        string name = Path.GetFileName(trimmed);
        return string.IsNullOrEmpty(name) ? _root : name;
    }

    private IReadOnlyList<SidebarRow> Rows()
    {
        SyncRoot();
        _ = _revision.Value;
        _ = AppServices.Documents.TabsRevision.Value;
        var rows = new List<SidebarRow>();
        if (_root.Length == 0 || !Directory.Exists(_root))
        {
            return rows;
        }
        Collect(_root, 0, rows);
        return rows;
    }

    private void Collect(string directory, int depth, List<SidebarRow> rows)
    {
        if (depth > MaxDepth)
        {
            return;
        }
        foreach (DirEntry entry in GetChildren(directory))
        {
            bool expanded = entry.IsDirectory && _expanded.Contains(entry.Path);
            rows.Add(new SidebarRow(entry.Path, entry.Name, entry.IsDirectory, depth, expanded));
            if (expanded)
            {
                Collect(entry.Path, depth + 1, rows);
            }
        }
    }

    private List<DirEntry> GetChildren(string directory)
    {
        if (_cache.TryGetValue(directory, out List<DirEntry>? cached))
        {
            return cached;
        }
        var entries = new List<DirEntry>();
        try
        {
            foreach (string dir in Directory.GetDirectories(directory))
            {
                entries.Add(new DirEntry(dir, Path.GetFileName(dir), true));
            }
        }
        catch
        {
            // Skip unreadable subdirectories.
        }
        try
        {
            foreach (string file in Directory.GetFiles(directory))
            {
                entries.Add(new DirEntry(file, Path.GetFileName(file), false));
            }
        }
        catch
        {
            // Skip unreadable file entries.
        }
        entries.Sort((a, b) =>
        {
            if (a.IsDirectory != b.IsDirectory)
            {
                return a.IsDirectory ? -1 : 1;
            }
            return StringComparer.OrdinalIgnoreCase.Compare(a.Name, b.Name);
        });
        _cache[directory] = entries;
        return entries;
    }

    private string RowClass(SidebarRow row)
    {
        string? activePath = AppServices.Documents.Active?.FilePath;
        bool active = !row.IsDirectory && !string.IsNullOrEmpty(activePath) &&
                      string.Equals(row.Path, activePath, StringComparison.OrdinalIgnoreCase);
        return active ? "sidebar-row sidebar-row-active" : "sidebar-row";
    }

    private static string RowStyle(SidebarRow row) => "padding-left:" + (row.Depth * 14 + 6) + "px;";

    private static string Chevron(SidebarRow row) => row.IsDirectory ? (row.Expanded ? "▾" : "▸") : string.Empty;

    private static string RowIcon(SidebarRow row) => row.IsDirectory ? (row.Expanded ? "\uE838" : "\uE8B7") : "\uE7C3";

    private void OpenFolderClick() => AppServices.CurrentOpenFolderHandler?.Invoke();

    private void Refresh()
    {
        _cache.Clear();
        _revision.Value++;
    }

    private void OnRowClick(SidebarRow row)
    {
        if (row.IsDirectory)
        {
            if (!_expanded.Remove(row.Path))
            {
                _expanded.Add(row.Path);
            }
            _revision.Value++;
            return;
        }
        AppServices.CurrentOpenFilesHandler?.Invoke(new[] { row.Path });
    }
}
