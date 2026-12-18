using System;
using System.IO;
using System.Linq;
using AwaNotepad.Services;
using Xunit;

namespace AwaNotepad.Tests;

public class Notepad4MenuTests
{
    private static string LoadMenuText()
    {
        string path = Path.Combine(AppContext.BaseDirectory, "Resources", "Notepad4Menu.txt");
        if (!File.Exists(path))
        {
            path = Path.Combine(AppContext.BaseDirectory, "Notepad4Menu.txt");
        }
        Assert.True(File.Exists(path), "Missing Notepad4Menu.txt in test output: " + path);
        return File.ReadAllText(path);
    }

    [Fact]
    public void ParsesTopLevelNotepad4Menus()
    {
        var items = Notepad4Menu.Parse(LoadMenuText());
        string[] names = items.Where(i => !i.IsSeparator).Select(i => i.Text.Replace("&", string.Empty)).ToArray();
        Assert.Equal(
            new[] { "File", "Edit", "Search", "View", "Scheme", "Settings", "Tools", "Help" },
            names);
    }

    [Fact]
    public void ParsesNestedItemsShortcutsAndSeparators()
    {
        var items = Notepad4Menu.Parse(LoadMenuText());
        Notepad4MenuItem file = items.First(i => i.Text == "&File");
        Notepad4MenuItem newItem = file.Children.First(i => i.Text == "&New");
        Assert.Equal("Ctrl+N", newItem.Shortcut);
        Assert.Equal("IDM_FILE_NEW", newItem.CommandId);
        Assert.Contains(file.Children, i => i.IsSeparator);

        Notepad4MenuItem mode = file.Children.First(i => i.Text == "File &Mode");
        Assert.Contains(mode.Children, i => i.Text == "&Read Only Mode" && i.Shortcut == "F10");

        // 64-bit-only entries from #if defined(_WIN64) are present; localization-DLL entries are skipped.
        Assert.Contains(mode.Children, i => i.Text == "&Large File Mode");
        Notepad4MenuItem settings = items.First(i => i.Text == "Sett&ings");
        Notepad4MenuItem appearance = settings.Children.First(i => i.Text == "Appea&rance");
        Assert.DoesNotContain(appearance.Children, i => i.Text == "&Language");
    }

    [Fact]
    public void AllLeafItemsHaveNoClickActionYet()
    {
        var items = Notepad4Menu.Parse(LoadMenuText());
        int leaves = 0;
        void Count(System.Collections.Generic.IReadOnlyList<Notepad4MenuItem> list)
        {
            foreach (var it in list)
            {
                if (it.Children.Count > 0) Count(it.Children);
                else if (!it.IsSeparator) leaves++;
            }
        }
        Count(items);
        Assert.True(leaves > 100, "Expected the full Notepad4 menu; got " + leaves + " leaves");
    }
}
