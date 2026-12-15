using System;
using System.Linq;
using AwAUI;
using AwAUI.Headless;
using AwAUI.Platform;
using AwaNotepad.Services;
using Monac.Interop;
using Xunit;

namespace AwaNotepad.Tests;

public class EditMenuTests
{
    private static string Strip(string text)
    {
        return text.Replace("&", string.Empty);
    }

    private static NativeMenuItem? FindItem(NativeMenu? menu, string menuKey, string itemKey)
    {
        if (menu == null) return null;
        string menuName = Strip(Localization.T(menuKey));
        string itemName = Strip(Localization.T(itemKey).Split('\t')[0]);
        NativeMenu? target = null;
        foreach (NativeMenuItem top in menu.Items)
        {
            if (top.Submenu != null && Strip(top.Text) == menuName)
            {
                target = top.Submenu;
                break;
            }
        }
        if (target == null) return null;
        foreach (NativeMenuItem item in target.Items)
        {
            if (!item.IsSeparator && Strip(item.Text) == itemName) return item;
        }
        return null;
    }

    [Fact]
    public void EditMenuCommandsAllApply()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var page = new MainPage();
            using var ui = new HeadlessUiHarness(page, new Size(1100, 720));
            DocumentSession active = AppServices.Documents.Active!;
            NativeMenu menu = page.MenuForTests!;
            Assert.NotNull(menu);

            active.Editor.SetText("alpha\nbeta\ngamma");
            ui.Pump(2);
            Invoke(menu, "menu.edit", "menu.edit.duplicateLine");
            Assert.Equal("alpha\nalpha\nbeta\ngamma", active.Editor.GetText());

            active.Editor.SetText("alpha\nbeta\ngamma");
            SetCaret(active, 1, 0);
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.deleteLine");
            Assert.Equal("alpha\ngamma", active.Editor.GetText());

            active.Editor.SetText("alpha\nbeta\ngamma");
            SetCaret(active, 1, 0);
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.moveLineUp");
            Assert.Equal("beta\nalpha\ngamma", active.Editor.GetText());

            active.Editor.SetText("alpha\nbeta\ngamma");
            SetCaret(active, 0, 0);
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.joinLines");
            Assert.Equal("alphabeta\ngamma", active.Editor.GetText());

            active.Editor.SetText("alpha\nbeta\ngamma");
            SetCaret(active, 1, 0);
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.transposeLines");
            Assert.Equal("beta\nalpha\ngamma", active.Editor.GetText());

            active.Editor.SetText("a  \nb\t\nc");
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.trimTrailing");
            Assert.Equal("a\nb\nc", active.Editor.GetText());

            active.Editor.SetText("a\n\n\nb\n\nc");
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.mergeBlankLines");
            Assert.Equal("a\n\nb\n\nc", active.Editor.GetText());
            Invoke(menu, "menu.edit", "menu.edit.removeBlankLines");
            Assert.Equal("a\nb\nc", active.Editor.GetText());

            active.Editor.SetText("b\na\nc");
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.sortAsc");
            Assert.Equal("a\nb\nc", active.Editor.GetText());
            Invoke(menu, "menu.edit", "menu.edit.sortDesc");
            Assert.Equal("c\nb\na", active.Editor.GetText());

            active.Editor.SetText("Hello World");
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.upperCase");
            Assert.Equal("HELLO WORLD", active.Editor.GetText());
            Invoke(menu, "menu.edit", "menu.edit.lowerCase");
            Assert.Equal("hello world", active.Editor.GetText());
            Invoke(menu, "menu.edit", "menu.edit.titleCase");
            Assert.Equal("Hello World", active.Editor.GetText());
            Invoke(menu, "menu.edit", "menu.edit.invertCase");
            Assert.Equal("hELLO wORLD", active.Editor.GetText());
            Invoke(menu, "menu.edit", "menu.edit.sentenceCase");
            Assert.Equal("Hello world", active.Editor.GetText());

            active.Editor.SetText("");
            ui.Pump(1);
            Invoke(menu, "menu.edit", "menu.edit.insertGuid");
            Assert.Matches("^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$", active.Editor.GetText());

            active.Editor.SetText("abc");
            ui.Pump(1);
            SetCaret(active, 0, 3);
            Invoke(menu, "menu.edit", "menu.edit.insertShortDate");
            Assert.Matches(@"^abc\d{4}-\d{2}-\d{2}$", active.Editor.GetText());
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    [Fact]
    public void EditUndoRedoSelectAllViaMenu()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var page = new MainPage();
            using var ui = new HeadlessUiHarness(page, new Size(1100, 720));
            DocumentSession active = AppServices.Documents.Active!;
            NativeMenu menu = page.MenuForTests!;

            active.Editor.SetText("hello");
            ui.Pump(2);
            SetCaret(active, 0, 5);
            active.Editor.InsertTextAtCursors(" world");
            ui.Pump(2);
            Assert.Equal("hello world", active.Editor.GetText());

            Invoke(menu, "menu.edit", "menu.edit.undo");
            ui.Pump(1);
            Assert.Equal("hello", active.Editor.GetText());

            Invoke(menu, "menu.edit", "menu.edit.redo");
            ui.Pump(1);
            Assert.Equal("hello world", active.Editor.GetText());

            Invoke(menu, "menu.edit", "menu.edit.selectAll");
            ui.Pump(1);
            MonacSelection[] selections = active.Editor.GetSelections();
            Assert.Single(selections);
            Assert.Equal(new MonacPos(0, 0), selections[0].Anchor);
            Assert.Equal(new MonacPos(0, 11), selections[0].Active);
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    private static void Invoke(NativeMenu menu, string menuKey, string itemKey)
    {
        NativeMenuItem? item = FindItem(menu, menuKey, itemKey);
        Assert.True(item != null, $"Menu item not found: {menuKey}/{itemKey}");
        item!.RaiseClick();
    }

    private static void SetCaret(DocumentSession session, uint line, uint col)
    {
        session.Editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(line, col), Active = new MonacPos(line, col) },
        });
    }
}
