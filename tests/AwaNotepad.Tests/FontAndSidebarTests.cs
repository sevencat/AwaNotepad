using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using AwAUI;
using AwAUI.UI;
using AwaNotepad.Controls;
using AwaNotepad.Services;
using Xunit;

namespace AwaNotepad.Tests;

public class FontAndSidebarTests
{
    [Fact]
    public void ParsesCombinedRegistryEntriesAndStripsStyles()
    {
        string[] parts = FontCatalog.ParseRegistryName("Microsoft YaHei Light & Microsoft YaHei UI Light (TrueType)").ToArray();
        Assert.Contains("Microsoft YaHei", parts);
        Assert.Contains("Microsoft YaHei UI", parts);

        Assert.Contains("SimSun", FontCatalog.ParseRegistryName("SimSun & NSimSun (TrueType)"));
        Assert.Contains("NSimSun", FontCatalog.ParseRegistryName("SimSun & NSimSun (TrueType)"));
    }

    [Fact]
    public void ChineseFontsAreShownWithLocalizedNames()
    {
        try
        {
            Localization.SetLanguage(Localization.ZhCnCode);
            Assert.Equal("宋体", FontCatalog.GetDisplayName("SimSun"));
            Assert.Equal("新宋体", FontCatalog.GetDisplayName("NSimSun"));
            Assert.Equal("微软雅黑", FontCatalog.GetDisplayName("Microsoft YaHei"));
            Assert.Equal("幼圆", FontCatalog.GetDisplayName("YouYuan"));
            Assert.Equal("SimSun", FontCatalog.ResolveFamily("宋体"));

            IReadOnlyList<FontItem> entries = FontCatalog.GetEntries();
            Assert.Contains(entries, e => e.Family == "SimSun" && e.DisplayName == "宋体");
            Assert.Contains(entries, e => e.Family == "Microsoft YaHei" && e.DisplayName == "微软雅黑");
            Assert.Contains(entries, e => e.Family == "NSimSun" && e.DisplayName == "新宋体");
            Assert.Contains(entries, e => e.Family == "YouYuan" && e.DisplayName == "幼圆");

            Assert.Contains("SimSun", FontCatalog.Filter("宋体"));
            Assert.Contains("Microsoft YaHei", FontCatalog.Filter("微软雅黑"));

            Localization.SetLanguage(Localization.EnUsCode);
            Assert.Equal("SimSun", FontCatalog.GetDisplayName("SimSun"));
            Assert.Equal("Microsoft YaHei", FontCatalog.GetDisplayName("Microsoft YaHei"));
        }
        finally
        {
            Localization.SetLanguage(Localization.ZhCnCode);
        }
    }

    [Fact]
    public void SettingsDialogDropdownFindsChineseNamedFonts()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            Localization.SetLanguage(Localization.ZhCnCode);
            var dialog = new Views.SettingsDialog();
            using var ui = new HeadlessUiHarness(dialog, new Size(540, 700));
            Element root = ui.Host.Root.RootElement;
            Element? combo = HeadlessUiHarness.FindByClass(root, "combo");
            Assert.NotNull(combo);
            ui.Host.Root.Input.Click(combo!);
            ui.Pump(3);

            Element? list = HeadlessUiHarness.FindByClass(root, "font-list");
            Assert.NotNull(list);
            string listText = list!.TextContent;
            Assert.Contains("宋体", listText);
            Assert.Contains("微软雅黑", listText);
            Assert.Contains("新宋体", listText);
            Assert.Contains("幼圆", listText);
        }
        finally
        {
            TestAppHost.Cleanup();
            Localization.SetLanguage(Localization.ZhCnCode);
        }
    }

    [Fact]
    public void SidebarListsFolderTreeAndInvokesOpenFile()
    {
        TestAppHost.InitializeWithTempSettings();
        string rootDir = Path.Combine(Path.GetTempPath(), "AwaNotepadTests", "sidebar-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(Path.Combine(rootDir, "sub"));
        File.WriteAllText(Path.Combine(rootDir, "a.txt"), "hello");
        File.WriteAllText(Path.Combine(rootDir, "sub", "b.txt"), "world");
        try
        {
            AppServices.SidebarRoot.Value = rootDir;
            string? opened = null;
            AppServices.CurrentOpenFilesHandler = paths => opened = paths.FirstOrDefault();

            var sidebar = new FolderSidebar();
            using var ui = new HeadlessUiHarness(sidebar, new Size(320, 600));

            Element root = ui.Host.Root.RootElement;
            string text = root.TextContent;
            Assert.Contains("sub", text);
            Assert.Contains("a.txt", text);
            Assert.DoesNotContain("b.txt", text);

            // Expand the "sub" directory.
            Element? subRow = FindRow(root, "sidebar-row", "sub");
            Assert.NotNull(subRow);
            ui.Host.Root.Input.Click(subRow!);
            ui.Pump(3);
            Assert.Contains("b.txt", root.TextContent);

            // Click a file to open it.
            Element? fileRow = FindRow(root, "sidebar-row", "b.txt");
            Assert.NotNull(fileRow);
            ui.Host.Root.Input.Click(fileRow!);
            Assert.Equal(Path.Combine(rootDir, "sub", "b.txt"), opened);
        }
        finally
        {
            TestAppHost.Cleanup();
            try { Directory.Delete(rootDir, true); } catch { }
        }
    }

    [Fact]
    public void MainPageShowsAndHidesSidebar()
    {
        TestAppHost.InitializeWithTempSettings();
        try
        {
            var page = new MainPage();
            using var ui = new HeadlessUiHarness(page, new Size(1100, 760));
            Assert.NotNull(HeadlessUiHarness.FindByClass(ui.Host.Root.RootElement, "sidebar"));

            AppServices.SidebarVisible.Value = false;
            ui.Pump(3);
            Assert.Null(HeadlessUiHarness.FindByClass(ui.Host.Root.RootElement, "sidebar"));
        }
        finally
        {
            TestAppHost.Cleanup();
        }
    }

    [Fact]
    public void ShellIntegrationBuildsQuotedCommandsAndLabels()
    {
        try
        {
            Localization.SetLanguage(Localization.ZhCnCode);
            Assert.Equal("\"C:\\Apps\\AwaNotepad.exe\" \"%1\"",
                ShellIntegration.BuildCommandValue("C:\\Apps\\AwaNotepad.exe", "%1"));
            Assert.Equal("\"C:\\Apps\\AwaNotepad.exe\",0",
                ShellIntegration.BuildIconValue("C:\\Apps\\AwaNotepad.exe"));
            Assert.Contains("AwaNotepad", ShellIntegration.MenuLabel("file"));
            Assert.Contains("文件夹", ShellIntegration.MenuLabel("folder"));

            Localization.SetLanguage(Localization.EnUsCode);
            Assert.Contains("Open with AwaNotepad", ShellIntegration.MenuLabel("file"));
            Assert.Contains("Folder", ShellIntegration.MenuLabel("folder"));
        }
        finally
        {
            Localization.SetLanguage(Localization.ZhCnCode);
        }
    }

    private static Element? FindRow(Element root, string className, string textContent)
    {
        var stack = new Stack<Element>();
        stack.Push(root);
        while (stack.Count > 0)
        {
            Element current = stack.Pop();
            if (current.HasClass(className) && current.TextContent.Contains(textContent, StringComparison.Ordinal))
            {
                return current;
            }
            foreach (Element child in current.Children)
            {
                stack.Push(child);
            }
        }
        return null;
    }
}
