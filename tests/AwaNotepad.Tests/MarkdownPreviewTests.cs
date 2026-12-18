using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using AwAUI;
using AwAUI.Css;
using AwAUI.Headless;
using AwAUI.Platform;
using AwAUI.Render;
using AwAUI.Text;
using AwAUI.UI;
using AwaNotepad.Services;
using Xunit;

namespace AwaNotepad.Tests;

public class MarkdownPreviewTests
{
    private static IEnumerable<Element> Walk(Element root)
    {
        var stack = new Stack<Element>();
        stack.Push(root);
        while (stack.Count > 0)
        {
            Element cur = stack.Pop();
            yield return cur;
            foreach (Element c in cur.Children) stack.Push(c);
        }
    }

    [Fact]
    public void PreviewPaneTogglesReactively()
    {
        AwA.Arc.ArcControls.Register();
        AwA.Arc.ArcEditorControls.Register();
        AwA.Arc.ArcTheme.Register();
        string dir = Path.Combine(Path.GetTempPath(), "AwaNotepadTests", Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(dir);
        EditorPreferences.OverrideDirectory = dir;
        try
        {
            var prefs = new EditorPreferences { MarkdownPreview = false };
            AppServices.Initialize(Array.Empty<string>(), prefs);
            AppServices.Documents.Active!.LoadText(
                "# Hello\n\n**bold** and *italic*\n\n- one\n- two\n",
                TextEncodingKind.Utf8, LineEnding.Lf, LanguageMap.FromLanguageId("markdown"));

            var platform = new HeadlessPlatform { DefaultScale = 1.0 };
            var options = new WindowOptions { Title = "markdown preview test", Size = new Size(1100, 720) };
            var textEngine = new DefaultTextEngine(SystemFonts.CreateCollection(), null, null, 4096);
            var page = new MainPage();
            using var host = AwApp.CreateHost(platform, options, new SoftwareRenderBackend(), textEngine, page, Array.Empty<StyleSheet>());
            for (int i = 0; i < 6; i++) platform.RunFrame();

            bool HasPane() => Walk(host.Root.RootElement).Any(e => e.ClassName.Contains("preview-pane"));
            bool HasSplitter() => Walk(host.Root.RootElement).Any(e => e.ClassName.Contains("workspace-splitter"));
            bool HasScroll() => Walk(host.Root.RootElement).Any(e => e.ClassName.Contains("preview-scroll"));
            bool PreviewHidden() => Walk(host.Root.RootElement).Any(e => e.ClassName.Contains("workspace-preview-hidden"));

            Assert.False(HasPane());         // preview hidden by default
            Assert.False(HasSplitter());
            Assert.True(PreviewHidden());
            Assert.False(AppServices.MarkdownPreviewVisible.Value);

            AppServices.MarkdownPreviewVisible.Value = true;
            for (int i = 0; i < 4; i++) platform.RunFrame();
            Assert.True(HasPane());
            Assert.True(HasSplitter());
            Assert.True(HasScroll());
            Assert.False(PreviewHidden());

            AppServices.MarkdownPreviewVisible.Value = false;
            for (int i = 0; i < 4; i++) platform.RunFrame();
            Assert.False(HasPane());
            Assert.False(HasSplitter());
            Assert.True(PreviewHidden());
        }
        finally
        {
            AppServices.ResetForTests();
            EditorPreferences.OverrideDirectory = null;
            try { Directory.Delete(dir, true); } catch { }
        }
    }

    [Fact]
    public void MarkdownPreviewPreferencePersists()
    {
        string dir = Path.Combine(Path.GetTempPath(), "AwaNotepadTests", Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(dir);
        EditorPreferences.OverrideDirectory = dir;
        try
        {
            var prefs = new EditorPreferences { MarkdownPreview = true };
            prefs.Save();
            EditorPreferences loaded = EditorPreferences.Load();
            Assert.True(loaded.MarkdownPreview);
        }
        finally
        {
            EditorPreferences.OverrideDirectory = null;
            try { Directory.Delete(dir, true); } catch { }
        }
    }
}
