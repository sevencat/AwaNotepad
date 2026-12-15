using System;
using System.Collections.Generic;
using System.Linq;
using AwAUI;
using AwAUI.Css;
using AwAUI.Headless;
using AwAUI.Platform;
using AwAUI.Render;
using AwAUI.Text;
using AwAUI.UI;
using AwaNotepad.Services;

namespace AwaNotepad.Tests;

/// <summary>
/// Drives the AwAUI application through the deterministic headless platform:
/// windows are memory bitmaps, time advances only on RunFrame, no OS window is created.
/// </summary>
internal sealed class HeadlessUiHarness : IDisposable
{
    public HeadlessPlatform Platform { get; }
    public UIHost Host { get; }
    public HeadlessWindow Window { get; }

    public HeadlessUiHarness(Node root, Size size, Action<WindowOptions>? configure = null)
    {
        Platform = new HeadlessPlatform { DefaultScale = 1.0 };
        var options = new WindowOptions
        {
            Title = "AwaNotepad Test",
            Size = size,
        };
        configure?.Invoke(options);
        var fonts = SystemFonts.CreateCollection();
        var textEngine = new DefaultTextEngine(fonts, null, null, 4096);
        Host = AwApp.CreateHost(Platform, options, new SoftwareRenderBackend(), textEngine, root, Array.Empty<StyleSheet>());
        Window = Platform.Windows[0];
        Pump(4);
    }

    public void Pump(int frames = 1)
    {
        for (int i = 0; i < frames; i++)
        {
            Platform.RunFrame();
        }
    }

    public string RootText => Host.Root.RootElement.TextContent;

    public static Element? FindByClass(Element root, string className)
    {
        var stack = new Stack<Element>();
        stack.Push(root);
        while (stack.Count > 0)
        {
            Element current = stack.Pop();
            if (current.ClassName.Split(' ', StringSplitOptions.RemoveEmptyEntries).Contains(className))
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

    public void Dispose()
    {
        Host.Dispose();
        foreach (HeadlessWindow window in Platform.Windows.ToArray())
        {
            if (!window.IsClosed)
            {
                window.Close();
            }
        }
        Platform.RunFrame();
    }
}

internal static class TestAppHost
{
    private static string? _tempDir;

    public static EditorPreferences InitializeWithTempSettings(Action<EditorPreferences>? configure = null)
    {
        _tempDir = System.IO.Path.Combine(System.IO.Path.GetTempPath(), "AwaNotepadTests", Guid.NewGuid().ToString("N"));
        System.IO.Directory.CreateDirectory(_tempDir);
        EditorPreferences.OverrideDirectory = _tempDir;
        var prefs = new EditorPreferences();
        configure?.Invoke(prefs);
        AppServices.Initialize(Array.Empty<string>(), prefs);
        return prefs;
    }

    public static void Cleanup()
    {
        AppServices.ResetForTests();
        EditorPreferences.OverrideDirectory = null;
        if (_tempDir != null)
        {
            try
            {
                System.IO.Directory.Delete(_tempDir, recursive: true);
            }
            catch
            {
            }
            _tempDir = null;
        }
    }
}
