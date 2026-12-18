using System;
using System.Collections.Generic;
using System.IO;
using AwAUI.Platform;

namespace AwaNotepad.Services;

/// <summary>One node of the Notepad4 main menu (ported from notepad4-main/src/Notepad4.rc, IDR_MAINWND).</summary>
public sealed class Notepad4MenuItem
{
    public string Text { get; init; } = string.Empty;
    public string? Shortcut { get; init; }
    public string? CommandId { get; init; }
    public bool IsSeparator { get; init; }
    public IReadOnlyList<Notepad4MenuItem> Children { get; init; } = Array.Empty<Notepad4MenuItem>();
}

/// <summary>
/// Loads the Notepad4 main menu definition (Resources/Notepad4Menu.txt, the IDR_MAINWND block copied from Notepad4.rc)
/// and materializes it as a native menu bar. Commands are display-only in this shell: leaf items are enabled but
/// have no click handlers yet.
/// </summary>
public static class Notepad4Menu
{
    private static IReadOnlyList<Notepad4MenuItem>? _items;

    public static IReadOnlyList<Notepad4MenuItem> Items => _items ??= Load();

    public static NativeMenu BuildNativeMenu() => Build(Items);

    private static NativeMenu Build(IReadOnlyList<Notepad4MenuItem> items)
    {
        var menu = new NativeMenu();
        foreach (Notepad4MenuItem item in items)
        {
            if (item.IsSeparator)
            {
                menu.Items.Add(NativeMenuItem.Separator());
                continue;
            }
            if (item.Children.Count > 0)
            {
                menu.Items.Add(new NativeMenuItem(item.Text)
                {
                    IsEnabled = true,
                    Submenu = Build(item.Children),
                });
            }
            else
            {
                var entry = new NativeMenuItem(item.Text) { IsEnabled = true };
                if (!string.IsNullOrEmpty(item.Shortcut))
                {
                    entry.Gesture = item.Shortcut;
                }
                menu.Items.Add(entry);
            }
        }
        return menu;
    }

    private static IReadOnlyList<Notepad4MenuItem> Load()
    {
        foreach (string candidate in CandidatePaths())
        {
            try
            {
                if (File.Exists(candidate))
                {
                    return Parse(File.ReadAllText(candidate));
                }
            }
            catch
            {
                // Try the next candidate location.
            }
        }
        return Array.Empty<Notepad4MenuItem>();
    }

    private static IEnumerable<string> CandidatePaths()
    {
        string baseDir = AppContext.BaseDirectory;
        yield return Path.Combine(baseDir, "Resources", "Notepad4Menu.txt");
        yield return Path.Combine(baseDir, "Notepad4Menu.txt");
    }

    /// <summary>Parses a Win32 .rc MENU block (the IDR_MAINWND fragment).</summary>
    internal static IReadOnlyList<Notepad4MenuItem> Parse(string rcText)
    {
        var root = new List<Notepad4MenuItem>();
        var stack = new Stack<List<Notepad4MenuItem>>();
        var pendingPopupChildren = new Stack<List<Notepad4MenuItem>>();
        var conditions = new Stack<(bool parentActive, bool value)>();
        bool started = false;
        bool rootPushed = false;

        foreach (string rawLine in rcText.Split('\n'))
        {
            string line = rawLine.Trim();
            if (line.Length == 0)
            {
                continue;
            }
            bool active = conditions.Count == 0 || (conditions.Peek().parentActive && conditions.Peek().value);
            if (line[0] == '#')
            {
                HandleDirective(line, conditions);
                continue;
            }
            if (!active || line.StartsWith("//", StringComparison.Ordinal))
            {
                continue;
            }
            if (!started)
            {
                if (line.StartsWith("IDR_MAINWND", StringComparison.OrdinalIgnoreCase) &&
                    line.EndsWith("MENU", StringComparison.OrdinalIgnoreCase))
                {
                    started = true;
                }
                continue;
            }
            if (line.Equals("BEGIN", StringComparison.OrdinalIgnoreCase))
            {
                if (!rootPushed)
                {
                    rootPushed = true;
                    stack.Push(root);
                }
                else if (pendingPopupChildren.Count > 0)
                {
                    stack.Push(pendingPopupChildren.Pop());
                }
                continue;
            }
            if (line.Equals("END", StringComparison.OrdinalIgnoreCase))
            {
                if (stack.Count > 0)
                {
                    stack.Pop();
                }
                if (stack.Count == 0)
                {
                    break;
                }
                continue;
            }
            if (stack.Count == 0)
            {
                continue;
            }
            List<Notepad4MenuItem> current = stack.Peek();
            if (line.StartsWith("POPUP", StringComparison.OrdinalIgnoreCase))
            {
                string raw = ExtractQuoted(line);
                SplitTextAndShortcut(UnescapeRc(raw), out string caption, out string? shortcut);
                var children = new List<Notepad4MenuItem>();
                current.Add(new Notepad4MenuItem
                {
                    Text = caption,
                    Shortcut = shortcut,
                    Children = children,
                });
                pendingPopupChildren.Push(children);
            }
            else if (line.StartsWith("MENUITEM", StringComparison.OrdinalIgnoreCase))
            {
                string rest = line.Substring("MENUITEM".Length).Trim();
                if (rest.StartsWith("SEPARATOR", StringComparison.OrdinalIgnoreCase))
                {
                    current.Add(new Notepad4MenuItem { IsSeparator = true });
                    continue;
                }
                string raw = ExtractQuoted(rest);
                string? commandId = ExtractCommandId(rest);
                SplitTextAndShortcut(UnescapeRc(raw), out string caption, out string? shortcut);
                current.Add(new Notepad4MenuItem
                {
                    Text = caption,
                    Shortcut = shortcut,
                    CommandId = commandId,
                });
            }
        }

        return root;
    }

    private static void HandleDirective(string line, Stack<(bool parentActive, bool value)> conditions)
    {
        string directive = line.TrimStart('#').Trim();
        if (directive.StartsWith("if", StringComparison.OrdinalIgnoreCase))
        {
            bool parentActive = conditions.Count == 0 || (conditions.Peek().parentActive && conditions.Peek().value);
            // The project targets 64-bit Windows: _WIN64 blocks are active, Notepad4 feature switches are not.
            bool value = directive.Contains("_WIN64", StringComparison.Ordinal);
            conditions.Push((parentActive, value));
        }
        else if (directive.StartsWith("else", StringComparison.OrdinalIgnoreCase))
        {
            if (conditions.Count > 0)
            {
                var top = conditions.Pop();
                conditions.Push((top.parentActive, !top.value));
            }
        }
        else if (directive.StartsWith("endif", StringComparison.OrdinalIgnoreCase))
        {
            if (conditions.Count > 0)
            {
                conditions.Pop();
            }
        }
    }

    private static string ExtractQuoted(string line)
    {
        int start = line.IndexOf('"');
        if (start < 0)
        {
            return string.Empty;
        }
        int i = start + 1;
        while (i < line.Length)
        {
            char c = line[i];
            if (c == '\\' && i + 1 < line.Length)
            {
                i += 2;
                continue;
            }
            if (c == '"')
            {
                return line.Substring(start + 1, i - start - 1);
            }
            i++;
        }
        return line.Substring(start + 1);
    }

    private static string? ExtractCommandId(string rest)
    {
        int start = rest.IndexOf('"');
        if (start < 0)
        {
            return null;
        }
        int i = start + 1;
        while (i < rest.Length)
        {
            char c = rest[i];
            if (c == '\\' && i + 1 < rest.Length)
            {
                i += 2;
                continue;
            }
            if (c == '"')
            {
                break;
            }
            i++;
        }
        if (i >= rest.Length)
        {
            return null;
        }
        string tail = rest.Substring(i + 1).TrimStart(' ', '\t', ',');
        int end = 0;
        while (end < tail.Length && !char.IsWhiteSpace(tail[end]) && tail[end] != '/' && tail[end] != ',')
        {
            end++;
        }
        return end > 0 ? tail.Substring(0, end) : null;
    }

    private static string UnescapeRc(string text)
    {
        if (text.IndexOf('\\') < 0)
        {
            return text;
        }
        var sb = new System.Text.StringBuilder(text.Length);
        for (int i = 0; i < text.Length; i++)
        {
            char c = text[i];
            if (c == '\\' && i + 1 < text.Length)
            {
                char next = text[i + 1];
                switch (next)
                {
                    case 't': sb.Append('\t'); i++; continue;
                    case 'n': sb.Append('\n'); i++; continue;
                    case 'r': sb.Append('\r'); i++; continue;
                    case '"': sb.Append('"'); i++; continue;
                    case '\\': sb.Append('\\'); i++; continue;
                }
            }
            sb.Append(c);
        }
        return sb.ToString();
    }

    private static void SplitTextAndShortcut(string text, out string caption, out string? shortcut)
    {
        int tab = text.IndexOf('\t');
        if (tab < 0)
        {
            caption = text;
            shortcut = null;
            return;
        }
        caption = text.Substring(0, tab);
        string rest = text.Substring(tab + 1).Trim();
        shortcut = rest.Length > 0 ? rest : null;
    }
}
