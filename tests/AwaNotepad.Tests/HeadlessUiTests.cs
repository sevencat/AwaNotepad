using System;
using AwAUI;
using AwAUI.UI;
using AwaNotepad.Services;
using AwaNotepad.Views;
using Xunit;

namespace AwaNotepad.Tests;

public class HeadlessUiTests
{
    [Fact]
    public void MainPageRendersInChineseByDefault()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var page = new MainPage();
            using var ui = new HeadlessUiHarness(page, new Size(1100, 720));
            string text = ui.RootText;

            Assert.Contains("无标题-1", text);
            Assert.Contains("行 1，列 1", text);
            Assert.Contains("纯文本", text);
            Assert.Contains("不换行", text);
            Assert.Contains("UTF-8", text);

            Element? root = HeadlessUiHarness.FindByClass(ui.Host.Root.RootElement, "app-root");
            Assert.NotNull(root);
            Assert.Contains("Segoe UI", root!.InlineStyle ?? string.Empty);
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    [Fact]
    public void SwitchingLanguageAndFontsRebuildsHeadlessUi()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var page = new MainPage();
            using var ui = new HeadlessUiHarness(page, new Size(1100, 720));

            page.ApplySettings(new SettingsResult(
                UiFontFamily: "Microsoft YaHei",
                EditorFontFamily: "Cascadia Mono",
                FontSize: 16f,
                TabSize: 2,
                Language: "en-US",
                InsertSpaces: true,
                WordWrap: true,
                ShowLineNumbers: true,
                ShowIndentGuides: false,
                ShowToolbar: true,
                DarkTheme: false));

            ui.Pump(4);
            string text = ui.RootText;

            Assert.Contains("Untitled-1", text);
            Assert.Contains("Ln 1, Col 1", text);
            Assert.Contains("Plain Text", text);
            Assert.Contains("Wrap", text);

            Assert.Equal("en-US", Localization.Current.Value);
            Assert.Equal("Microsoft YaHei", AppServices.Preferences.UiFontFamily);
            Assert.Equal("Cascadia Mono", AppServices.Preferences.FontFamily);
            Assert.Equal(16f, AppServices.Preferences.FontSize);
            Assert.Equal("Microsoft YaHei", AppServices.UiFont.Value);

            Element? root = HeadlessUiHarness.FindByClass(ui.Host.Root.RootElement, "app-root");
            Assert.NotNull(root);
            Assert.Contains("Microsoft YaHei", root!.InlineStyle ?? string.Empty);

            DocumentSession? active = AppServices.Documents.Active;
            Assert.NotNull(active);
            Monac.Interop.MonacEditorOptions options = AppServices.Documents.BuildOptions(active!);
            Assert.Equal("Cascadia Mono", options.FontFamily);
            Assert.Equal(16f, options.FontSize);
            Assert.Equal(2u, options.TabSize);
            Assert.Equal(Monac.Interop.MonacWrapMode.Word, options.WrapMode);
            Assert.False(active!.ShowIndentGuides);
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    [Fact]
    public void SettingsDialogIsLocalizedAndSwitchesLive()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var dialog = new SettingsDialog();
            using var ui = new HeadlessUiHarness(dialog, new Size(520, 480));
            string zh = ui.RootText;
            Assert.Contains("设置", zh);
            Assert.Contains("界面字体", zh);
            Assert.Contains("编辑器字体", zh);
            Assert.Contains("界面语言", zh);
            Assert.Contains("中文", zh);
            Assert.Contains("English", zh);
            Assert.Contains("资源管理器右键菜单", zh);
            Assert.Contains("添加到文件右键菜单", zh);
            Assert.Contains("添加到文件夹右键菜单", zh);

            Localization.SetLanguage(Localization.EnUsCode);
            ui.Pump(3);
            string en = ui.RootText;
            Assert.Contains("Settings", en);
            Assert.Contains("UI font", en);
            Assert.Contains("Editor font", en);
            Assert.Contains("Language", en);
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    [Fact]
    public void GoToLineDialogIsLocalized()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var dialog = new GoToLineDialog { MaxLine = 12 };
            using var ui = new HeadlessUiHarness(dialog, new Size(380, 240));
            string zh = ui.RootText;
            Assert.Contains("转到行", zh);
            Assert.Contains("行号（1 - 12）", zh);
            Assert.Contains("列号", zh);

            Localization.SetLanguage(Localization.EnUsCode);
            ui.Pump(3);
            string en = ui.RootText;
            Assert.Contains("Go To Line", en);
            Assert.Contains("Line (1 - 12)", en);
            Assert.Contains("Column", en);
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    [Fact]
    public void SettingsDialogFontDropdownListsAndSelectsFonts()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var dialog = new SettingsDialog();
            using var ui = new HeadlessUiHarness(dialog, new Size(520, 520));
            Element root = ui.Host.Root.RootElement;
            Element? combo = HeadlessUiHarness.FindByClass(root, "combo");
            Assert.NotNull(combo);

            // Open the UI font dropdown.
            ui.Host.Root.Input.Click(combo!);
            ui.Pump(3);
            Element? list = HeadlessUiHarness.FindByClass(root, "font-list");
            Assert.NotNull(list);
            string listText = list!.TextContent;
            Assert.Contains("Consolas", listText);
            Assert.Contains("Segoe UI", listText);

            // Filter and pick the first matching font.
            Element? panel = HeadlessUiHarness.FindByClass(root, "font-panel");
            Assert.NotNull(panel);
            Element? filter = null;
            foreach (Element child in panel!.Children)
            {
                if (child.Tag == "input")
                {
                    filter = child;
                    break;
                }
            }
            Assert.NotNull(filter);
            ui.Host.Root.Input.Click(filter!);
            ui.Host.Root.Input.DispatchTextInput("Consolas");
            ui.Pump(3);
            Element? listAfterFilter = HeadlessUiHarness.FindByClass(root, "font-list");
            Assert.NotNull(listAfterFilter);
            Assert.Equal("Consolas", listAfterFilter!.TextContent.Trim());
            Element? item = HeadlessUiHarness.FindByClass(root, "font-item");
            Assert.NotNull(item);
            Assert.Contains("Consolas", item!.TextContent);
            ui.Host.Root.Input.Click(item);
            ui.Pump(2);
            Assert.Null(HeadlessUiHarness.FindByClass(root, "font-list"));
            Assert.Contains("Consolas", root.TextContent);
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    [Fact]
    public void AboutDialogIsLocalized()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var dialog = new AboutDialog();
            using var ui = new HeadlessUiHarness(dialog, new Size(460, 300));
            string zh = ui.RootText;
            Assert.Contains("关于 AwaNotepad", zh);
            Assert.Contains("monac", zh);

            Localization.SetLanguage(Localization.EnUsCode);
            ui.Pump(3);
            string en = ui.RootText;
            Assert.Contains("About AwaNotepad", en);
            Assert.Contains("monac", en);
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }
}
