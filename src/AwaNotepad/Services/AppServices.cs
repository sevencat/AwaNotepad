using System;
using System.Collections.Generic;
using System.IO;
using System.Threading.Tasks;
using AwAUI.Platform;
using AwAUI.Threading;
using AwAUI.UI;

namespace AwaNotepad.Services;

/// <summary>Application-wide composition root services.</summary>
public static class AppServices
{
    public static EditorPreferences Preferences { get; private set; } = null!;
    public static AppTheme Theme { get; private set; } = null!;
    public static DocumentManager Documents { get; private set; } = null!;
    public static StorageProvider? Storage { get; private set; }
    public static Window? MainWindow { get; private set; }
    public static IDispatcher? Dispatcher { get; private set; }
    public static IReadOnlyList<string> StartupFiles { get; private set; } = Array.Empty<string>();
    public static IReadOnlyList<string> StartupFolders { get; private set; } = Array.Empty<string>();
    public static bool StartDark { get; private set; }
    public static bool StartSoftware { get; private set; }
    public static State<bool> ToolbarVisible { get; } = new(true);
    public static State<bool> SidebarVisible { get; } = new(true);
    public static State<bool> MarkdownPreviewVisible { get; } = new(false);
    /// <summary>Editor pane's share of the workspace width when the Markdown preview is visible (0.15–0.85).</summary>
    public static State<double> EditorPaneRatio { get; } = new(0.55);
    public static State<string> SidebarRoot { get; } = new(string.Empty);
    public static State<string> UiFont { get; } = new("Segoe UI");

    public static Action<IReadOnlyList<string>>? CurrentDropHandler { get; set; }
    public static Action<string[]>? CurrentOpenFilesHandler { get; set; }
    public static Action? CurrentOpenFolderHandler { get; set; }
    public static Action<DocumentSession>? CurrentCloseTabHandler { get; set; }
    public static Action? CurrentNewTabHandler { get; set; }

    public static void Initialize(string[] args, EditorPreferences? preferencesOverride = null)
    {
        if (Documents != null)
        {
            Documents.Dispose();
            Documents = null!;
        }

        var files = new List<string>();
        var folders = new List<string>();
        bool dark = false;
        bool software = false;
        bool explicitTheme = false;

        foreach (string arg in args)
        {
            if (string.Equals(arg, "--dark", StringComparison.OrdinalIgnoreCase))
            {
                dark = true;
                explicitTheme = true;
            }
            else if (string.Equals(arg, "--light", StringComparison.OrdinalIgnoreCase))
            {
                dark = false;
                explicitTheme = true;
            }
            else if (string.Equals(arg, "--software", StringComparison.OrdinalIgnoreCase))
            {
                software = true;
            }
            else if (string.Equals(arg, "--devtools", StringComparison.OrdinalIgnoreCase))
            {
                // consumed by the AwAUI host
            }
            else if (!arg.StartsWith("-", StringComparison.Ordinal) && Directory.Exists(arg))
            {
                try
                {
                    folders.Add(Path.GetFullPath(arg));
                }
                catch
                {
                    // Ignore malformed path arguments.
                }
            }
            else if (!arg.StartsWith("-", StringComparison.Ordinal) && File.Exists(arg))
            {
                files.Add(arg);
            }
        }

        Preferences = preferencesOverride ?? EditorPreferences.Load();
        Localization.SetLanguage(Preferences.Language);
        UiFont.Value = string.IsNullOrWhiteSpace(Preferences.UiFontFamily) ? "Segoe UI" : Preferences.UiFontFamily;
        Theme = new AppTheme();
        Theme.SetDark(explicitTheme ? dark : Preferences.DarkTheme);
        Documents = new DocumentManager(Preferences, Theme);
        Documents.CreateInitialDocument();
        ToolbarVisible.Value = Preferences.ShowToolbar;
        SidebarVisible.Value = Preferences.ShowSidebar;
        MarkdownPreviewVisible.Value = Preferences.MarkdownPreview;
        EditorPaneRatio.Value = Preferences.EditorPaneRatio;

        string root = folders.Count > 0 ? folders[0] : Preferences.SidebarRoot;
        if (folders.Count == 0 && files.Count > 0)
        {
            try
            {
                string? dir = Path.GetDirectoryName(Path.GetFullPath(files[0]));
                if (!string.IsNullOrEmpty(dir) && Directory.Exists(dir))
                {
                    root = dir;
                }
            }
            catch
            {
                // Keep the saved root when the file path cannot be resolved.
            }
        }
        if (!string.IsNullOrWhiteSpace(root) && Directory.Exists(root))
        {
            try
            {
                SidebarRoot.Value = Path.GetFullPath(root);
            }
            catch
            {
                SidebarRoot.Value = string.Empty;
            }
        }
        else
        {
            SidebarRoot.Value = string.Empty;
        }

        StartupFiles = files;
        StartupFolders = folders;
        StartDark = explicitTheme ? dark : Preferences.DarkTheme;
        StartSoftware = software;
    }

    public static void SetMarkdownPreview(bool visible)
    {
        MarkdownPreviewVisible.Value = visible;
        if (Preferences != null)
        {
            Preferences.MarkdownPreview = visible;
            Preferences.Save();
        }
    }

    public static void AttachWindow(Window? window, StorageProvider? storage, IDispatcher? dispatcher)
    {
        MainWindow = window;
        Storage = storage;
        Dispatcher = dispatcher;
        if (dispatcher != null)
        {
            Reactive.DefaultDispatcher = dispatcher;
        }
    }

    public static string UiFontCss() => "font-family:'" + EscapeFont(UiFont.Value) + "';";

    private static string EscapeFont(string font)
    {
        return font.Replace("'", string.Empty).Replace("\"", string.Empty).Replace(";", string.Empty);
    }

    public static void ResetForTests()
    {
        if (Documents != null)
        {
            Documents.Dispose();
        }
        Documents = null!;
        Preferences = null!;
        Theme = null!;
        Storage = null;
        MainWindow = null;
        Dispatcher = null;
        StartupFiles = Array.Empty<string>();
        StartupFolders = Array.Empty<string>();
        CurrentDropHandler = null;
        CurrentOpenFilesHandler = null;
        CurrentOpenFolderHandler = null;
        CurrentCloseTabHandler = null;
        CurrentNewTabHandler = null;
        ToolbarVisible.Value = true;
        SidebarVisible.Value = true;
        MarkdownPreviewVisible.Value = false;
        EditorPaneRatio.Value = 0.55;
        SidebarRoot.Value = string.Empty;
        UiFont.Value = "Segoe UI";
        Localization.SetLanguage(Localization.ZhCnCode);
        Reactive.DefaultDispatcher = null;
    }

    public static void Post(Action action)
    {
        if (action == null)
        {
            return;
        }
        IDispatcher? dispatcher = Dispatcher;
        if (dispatcher == null || dispatcher.CheckAccess())
        {
            action();
        }
        else
        {
            dispatcher.Post(action);
        }
    }

    public static Task<T> InvokeAsync<T>(Func<T> func)
    {
        IDispatcher? dispatcher = Dispatcher;
        if (dispatcher == null || dispatcher.CheckAccess())
        {
            try
            {
                return Task.FromResult(func());
            }
            catch (Exception ex)
            {
                return Task.FromException<T>(ex);
            }
        }
        var tcs = new TaskCompletionSource<T>(TaskCreationOptions.RunContinuationsAsynchronously);
        dispatcher.Post(() =>
        {
            try
            {
                tcs.TrySetResult(func());
            }
            catch (Exception ex)
            {
                tcs.TrySetException(ex);
            }
        });
        return tcs.Task;
    }

    public static async Task InvokeAsync(Action action)
    {
        await InvokeAsync(() =>
        {
            action();
            return true;
        }).ConfigureAwait(false);
    }
}
