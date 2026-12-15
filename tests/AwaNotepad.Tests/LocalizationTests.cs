using System.IO;
using AwaNotepad.Services;
using Xunit;

namespace AwaNotepad.Tests;

public class LocalizationTests
{
    [Fact]
    public void DefaultLanguageIsSimplifiedChinese()
    {
        var prefs = new EditorPreferences();
        Assert.Equal("zh-CN", prefs.Language);
        Assert.Equal("zh-CN", Localization.NormalizeCode(null));
        Assert.Equal("zh-CN", Localization.NormalizeCode("unknown"));
    }

    [Fact]
    public void NormalizesSupportedLanguageCodes()
    {
        Assert.Equal("en-US", Localization.NormalizeCode("en"));
        Assert.Equal("en-US", Localization.NormalizeCode("en-US"));
        Assert.Equal("en-US", Localization.NormalizeCode("EN-gb"));
        Assert.Equal("zh-CN", Localization.NormalizeCode("zh"));
        Assert.Equal("zh-CN", Localization.NormalizeCode("zh-CN"));
    }

    [Fact]
    public void SwitchesBetweenChineseAndEnglishStrings()
    {
        try
        {
            Localization.SetLanguage(Localization.ZhCnCode);
            Assert.Equal("文件(&F)", Localization.T("menu.file"));
            Assert.Contains("无标题", Localization.Format("tab.untitled", 3));
            Assert.Contains("行", Localization.Format("status.position", 2, 5));

            bool raised = false;
            Localization.Changed += OnChanged;
            Localization.SetLanguage(Localization.EnUsCode);
            Assert.True(raised);
            Assert.Equal("&File", Localization.T("menu.file"));
            Assert.Equal("Untitled-3", Localization.Format("tab.untitled", 3));
            Assert.Equal("Ln 2, Col 5", Localization.Format("status.position", 2, 5));

            Localization.SetLanguage(Localization.ZhCnCode);
            Assert.Equal("文件(&F)", Localization.T("menu.file"));

            void OnChanged() => raised = true;
        }
        finally
        {
            Localization.SetLanguage(Localization.ZhCnCode);
        }
    }

    [Fact]
    public void PreferencesRoundTripLanguageAndFonts()
    {
        string dir = Path.Combine(Path.GetTempPath(), "AwaNotepadTests", "prefs-" + System.Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(dir);
        string? previous = EditorPreferences.OverrideDirectory;
        try
        {
            EditorPreferences.OverrideDirectory = dir;
            var prefs = new EditorPreferences
            {
                UiFontFamily = "Microsoft YaHei",
                FontFamily = "Cascadia Mono",
                FontSize = 16f,
                Language = "en-US",
                TabSize = 2,
            };
            prefs.Save();

            EditorPreferences loaded = EditorPreferences.Load();
            Assert.Equal("Microsoft YaHei", loaded.UiFontFamily);
            Assert.Equal("Cascadia Mono", loaded.FontFamily);
            Assert.Equal(16f, loaded.FontSize);
            Assert.Equal("en-US", loaded.Language);
            Assert.Equal(2, loaded.TabSize);
        }
        finally
        {
            EditorPreferences.OverrideDirectory = previous;
            try { Directory.Delete(dir, true); } catch { }
        }
    }

    [Fact]
    public void DefaultsUseChineseAndSegoeUiForUi()
    {
        Localization.SetLanguage(Localization.ZhCnCode);
        var prefs = new EditorPreferences();
        Assert.Equal("Segoe UI", prefs.UiFontFamily);
        Assert.Equal("Consolas", prefs.FontFamily);
        Assert.Equal("zh-CN", Localization.NormalizeCode(prefs.Language));
    }
}
