using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using AwA.Arc;
using AwA.Arc.Editor;
using AwAUI;
using AwAUI.Platform;
using AwAUI.UI;
using AwAUI.Win32;
using AwaNotepad.Controls;
using AwaNotepad.Interop;
using AwaNotepad.Services;
using AwaNotepad.Views;

namespace AwaNotepad;

public partial class MainPage
{
    private NativeMenu? _menu;
    private bool _tabPromptActive;

    protected override void OnMount()
    {
        base.OnMount();
        DocumentManager docs = AppServices.Documents;
        Window? window = HostWindow;
        StorageProvider? storage = Root?.StorageProvider ?? window?.StorageProvider;
        AppServices.AttachWindow(window, storage, Root?.Host?.Dispatcher);

        AppServices.CurrentDropHandler = paths => _ = OpenFilesFromDropAsync(paths);
        AppServices.CurrentOpenFilesHandler = paths => OpenFiles(paths);
        AppServices.CurrentOpenFolderHandler = OpenFolderClick;
        AppServices.CurrentCloseTabHandler = session => RequestCloseTab(session);
        AppServices.CurrentNewTabHandler = NewTab;
        AppServices.Theme.Changed += OnThemeChanged;
        Localization.Changed += OnLanguageChanged;
        docs.TitleChanged += OnTitleChanged;
        docs.ActiveDocumentChanged += OnActiveDocumentChanged;

        // Arc theme tokens drive the CodeEditor's syntax colours; attach them to this UI root.
        if (Root != null)
        {
            ArcTheme.Attach(Root);
            ArcTheme.SetDark(Root, AppServices.Theme.IsDark.Value);
        }

        if (window != null)
        {
            window.Title = docs.Status.Value.Title;
        }

        BuildMenu();

        Root?.RequestAfterLayout(() =>
        {
            BuildMenu();
            if (AppServices.StartupFiles.Count > 0)
            {
                OpenFiles(AppServices.StartupFiles);
            }
            FocusEditorSoon();
        });
    }

    protected override void OnUnmount()
    {
        base.OnUnmount();
        DocumentManager docs = AppServices.Documents;
        AppServices.Theme.Changed -= OnThemeChanged;
        Localization.Changed -= OnLanguageChanged;
        if (docs != null)
        {
            docs.TitleChanged -= OnTitleChanged;
            docs.ActiveDocumentChanged -= OnActiveDocumentChanged;
        }
        AppServices.CurrentDropHandler = null;
        AppServices.CurrentOpenFilesHandler = null;
        AppServices.CurrentOpenFolderHandler = null;
        AppServices.CurrentCloseTabHandler = null;
        AppServices.CurrentNewTabHandler = null;
        if (AppServices.Preferences != null)
        {
            AppServices.Preferences.Save();
        }
    }

    private nint OwnerHwnd =>
        HostWindow?.Host?.Window is Win32Window win32 ? win32.Handle : IntPtr.Zero;

    // ---------- Reactive helpers used by MainPage.awaui ----------

    private string RootClass()
    {
        _ = Localization.Current.Value;
        return "app-root " + (AppServices.Theme.IsDark.Value ? "theme-dark" : "theme-light");
    }

    private string RootStyle() => AppServices.UiFontCss();

    private static string T(string key) => Localization.T(key);

    private void OnLanguageChanged()
    {
        RefreshMenu();
        if (HostWindow != null)
        {
            HostWindow.Title = AppServices.Documents.Status.Value.Title;
        }
    }

    private IReadOnlyList<DocumentSession> Tabs()
    {
        _ = AppServices.Documents.TabsRevision.Value;
        return AppServices.Documents.Sessions;
    }

    private string TabClass(DocumentSession session)
    {
        string cls = AppServices.Documents.Active?.Id == session.Id ? "tab tab-active" : "tab";
        return cls + " " + (AppServices.Theme.IsDark.Value ? "theme-dark" : "theme-light");
    }

    private static string Icon(string name) => name switch
    {
        "new" => "\uE710",
        "open" => "\uE8E5",
        "folder" => "\uE838",
        "sidebar" => "\uE700",
        "save" => "\uE74E",
        "undo" => "\uE7A7",
        "redo" => "\uE7A6",
        "find" => "\uE721",
        "replace" => "\uE8AB",
        "wrap" => "\uE8A9",
        "goto" => "\uE8B7",
        "settings" => "\uE713",
        _ => "\uE783",
    };

    private string ThemeIcon() => AppServices.Theme.IsDark.Value ? "\uE706" : "\uE708";

    // ---------- Toolbar / tab click handlers ----------

    private void NewTab()
    {
        AppServices.Documents.NewDocument();
        FocusEditorSoon();
    }

    private void SelectTab(DocumentSession session)
    {
        AppServices.Documents.Activate(session);
        FocusEditorSoon();
    }

    private void RequestCloseTabClick(DocumentSession session, PointerEvent e)
    {
        e.StopPropagation();
        RequestCloseTab(session);
    }

    private void OpenFileClick() => _ = OpenFileAsync();

    private void OpenFolderClick() => _ = OpenFolderAsync();

    private void ToggleSidebarClick() => ToggleSidebar();

    private void SaveClick(bool saveAs) => _ = SaveActiveAsync(saveAs);

    private void UndoClick()
    {
        EditorHost.CurrentEditor?.Undo();
        FocusEditorSoon();
    }

    private void RedoClick()
    {
        EditorHost.CurrentEditor?.Redo();
        FocusEditorSoon();
    }

    private void FindClick(bool replace)
    {
        CodeEditor? editor = EditorHost.CurrentEditor;
        if (editor == null)
        {
            return;
        }
        if (replace)
        {
            editor.ShowFindReplace();
        }
        else
        {
            editor.ShowFind();
        }
        FocusEditorSoon();
    }

    private void ToggleWrapClick()
    {
        DocumentSession? s = ActiveSession;
        if (s == null)
        {
            return;
        }
        s.WrapMode = !s.WrapMode;
        AppServices.Preferences.WordWrap = s.WrapMode;
        EditorHost.Instance?.RefreshOptions();
        AppServices.Documents.NotifyViewChanged(s);
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
    }

    private void GoToLineClick()
    {
        _ = ShowGoToLineDialogAsync();
    }

    private string PreviewButtonClass()
    {
        return AppServices.MarkdownPreviewVisible.Value ? "tb-btn tb-btn-active" : "tb-btn";
    }

    private string PreviewLabelClass()
    {
        return AppServices.MarkdownPreviewVisible.Value ? "tb-label tb-label-active" : "tb-label";
    }

    private void ToggleMarkdownPreviewClick()
    {
        AppServices.SetMarkdownPreview(!AppServices.MarkdownPreviewVisible.Value);
        FocusEditorSoon();
    }

    private void ToggleThemeClick()
    {
        AppServices.Theme.Toggle();
    }

    private void SettingsClick()
    {
        _ = ShowSettingsDialogAsync();
    }

    // ---------- Document commands ----------

    private DocumentSession? ActiveSession => AppServices.Documents.Active;

    private void ShowError(string message)
    {
        if (string.IsNullOrEmpty(message)) return;
        Win32Native.MessageBoxW(OwnerHwnd, message, T("error.title"), Win32Native.MbOk | Win32Native.MbIconError);
    }

    private void ShowInfo(string message)
    {
        if (string.IsNullOrEmpty(message)) return;
        Win32Native.MessageBoxW(OwnerHwnd, message, T("error.title"), Win32Native.MbOk | Win32Native.MbIconInformation);
    }

    private void OnTitleChanged(string title)
    {
        if (HostWindow != null)
        {
            HostWindow.Title = title;
        }
    }

    private void OnActiveDocumentChanged(DocumentSession? session)
    {
        RefreshMenu();
    }

    private void OnThemeChanged()
    {
        AppServices.Preferences.DarkTheme = AppServices.Theme.IsDark.Value;
        if (Root != null)
        {
            ArcTheme.SetDark(Root, AppServices.Theme.IsDark.Value);
        }
        AppServices.Preferences.Save();
        RefreshMenu();
    }

    private void RefreshMenu()
    {
        if (HostWindow?.MenuBar == null)
        {
            return;
        }
        BuildMenu();
    }

    private void FocusEditorSoon()
    {
        UIRoot? root = Root;
        if (root == null)
        {
            EditorHost.FocusEditor();
            return;
        }
        root.RequestAfterLayout(() => root.RequestAfterLayout(EditorHost.FocusEditor));
    }

    // ---------- Async file operations ----------

    private static void AddFileFilters(FilePickerOptions options)
    {
        var textFiles = new FilePickerFileType("Text and code files");
        textFiles.Patterns.Add("*.txt");
        textFiles.Patterns.Add("*.log");
        textFiles.Patterns.Add("*.md");
        textFiles.Patterns.Add("*.json");
        textFiles.Patterns.Add("*.jsonc");
        textFiles.Patterns.Add("*.ini");
        textFiles.Patterns.Add("*.xml");
        textFiles.Patterns.Add("*.yml");
        textFiles.Patterns.Add("*.yaml");
        textFiles.Patterns.Add("*.cs");
        textFiles.Patterns.Add("*.c");
        textFiles.Patterns.Add("*.h");
        textFiles.Patterns.Add("*.cpp");
        textFiles.Patterns.Add("*.hpp");
        textFiles.Patterns.Add("*.sql");
        textFiles.Patterns.Add("*.bat");
        textFiles.Patterns.Add("*.ps1");
        options.FileTypes.Add(textFiles);

        var allFiles = new FilePickerFileType("All files");
        allFiles.Patterns.Add("*.*");
        options.FileTypes.Add(allFiles);
    }

    private async Task OpenFileAsync()
    {
        try
        {
            StorageProvider? storage = AppServices.Storage;
            if (storage == null)
            {
                AppServices.Post(() => ShowError(T("message.fileDialogUnavailable")));
                return;
            }
            var options = new FilePickerOptions
            {
                Title = Localization.T("menu.file.open").Replace("&", string.Empty).Replace("...", string.Empty).Split('\t')[0],
                AllowMultiple = true,
            };
            AddFileFilters(options);
            IReadOnlyList<StorageFile> files = await storage.OpenFilesAsync(options).ConfigureAwait(false);
            if (files == null || files.Count == 0)
            {
                return;
            }
            var paths = new List<string>(files.Count);
            foreach (StorageFile file in files)
            {
                paths.Add(file.Path);
            }
            await AppServices.InvokeAsync(() => OpenFiles(paths));
        }
        catch (Exception ex)
        {
            await AppServices.InvokeAsync(() => ShowError(ex.Message));
        }
    }

    private async Task OpenFolderAsync()
    {
        try
        {
            StorageProvider? storage = AppServices.Storage;
            if (storage == null)
            {
                AppServices.Post(() => ShowError(T("message.fileDialogUnavailable")));
                return;
            }
            string title = Localization.T("menu.file.openFolder").Split('\t')[0].Replace("&", string.Empty).Replace("...", string.Empty);
            var options = new FilePickerOptions { Title = title };
            StorageFolder? folder = await storage.OpenFolderAsync(options).ConfigureAwait(false);
            if (folder == null || string.IsNullOrWhiteSpace(folder.Path))
            {
                return;
            }
            string path = folder.Path;
            await AppServices.InvokeAsync(() => SetSidebarRoot(path, persist: true));
        }
        catch (Exception ex)
        {
            await AppServices.InvokeAsync(() => ShowError(ex.Message));
        }
    }

    private void SetSidebarRoot(string path, bool persist)
    {
        string full;
        try
        {
            full = Path.GetFullPath(path);
        }
        catch
        {
            full = path;
        }
        if (!Directory.Exists(full))
        {
            return;
        }
        AppServices.SidebarRoot.Value = full;
        if (!AppServices.SidebarVisible.Value)
        {
            AppServices.SidebarVisible.Value = true;
            AppServices.Preferences.ShowSidebar = true;
        }
        if (persist)
        {
            AppServices.Preferences.SidebarRoot = full;
            AppServices.Preferences.ShowSidebar = AppServices.SidebarVisible.Value;
            AppServices.Preferences.Save();
        }
        RefreshMenu();
        FocusEditorSoon();
    }

    private void ToggleSidebar()
    {
        AppServices.SidebarVisible.Value = !AppServices.SidebarVisible.Value;
        AppServices.Preferences.ShowSidebar = AppServices.SidebarVisible.Value;
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
    }

    private async Task OpenFilesFromDropAsync(IReadOnlyList<string> paths)
    {
        try
        {
            await AppServices.InvokeAsync(() => OpenFiles(paths));
        }
        catch (Exception ex)
        {
            await AppServices.InvokeAsync(() => ShowError(ex.Message));
        }
    }

    private void OpenFiles(IReadOnlyList<string> paths)
    {
        string? folderToOpen = null;
        var filePaths = new List<string>();
        foreach (string path in paths)
        {
            if (string.IsNullOrWhiteSpace(path))
            {
                continue;
            }
            if (Directory.Exists(path))
            {
                folderToOpen ??= path;
            }
            else
            {
                filePaths.Add(path);
            }
        }
        if (folderToOpen != null)
        {
            SetSidebarRoot(folderToOpen, persist: true);
        }

        List<string> errors = filePaths.Count > 0
            ? AppServices.Documents.OpenFiles(filePaths)
            : new List<string>();

        if (string.IsNullOrEmpty(AppServices.SidebarRoot.Value))
        {
            string? candidate = filePaths.Count > 0 ? filePaths[0] : AppServices.Documents.Active?.FilePath;
            if (!string.IsNullOrEmpty(candidate))
            {
                try
                {
                    string? dir = Path.GetDirectoryName(Path.GetFullPath(candidate));
                    if (!string.IsNullOrEmpty(dir) && Directory.Exists(dir))
                    {
                        AppServices.SidebarRoot.Value = dir;
                    }
                }
                catch
                {
                    // Ignore invalid paths; the sidebar simply stays empty.
                }
            }
        }

        RefreshMenu();
        FocusEditorSoon();
        if (errors.Count > 0)
        {
            ShowError(string.Join("\n", errors));
        }
    }

    private async Task<string?> PickSavePathAsync(DocumentSession session)
    {
        StorageProvider? storage = AppServices.Storage;
        if (storage == null)
        {
            ShowError(T("message.fileDialogUnavailable"));
            return null;
        }
        var options = new FilePickerOptions
        {
            Title = Localization.T("menu.file.saveAs").Replace("&", string.Empty).Replace("...", string.Empty).Split('\t')[0],
            SuggestedFileName = session.FilePath != null ? Path.GetFileName(session.FilePath) : session.DisplayName + ".txt",
            DefaultExtension = "txt",
        };
        AddFileFilters(options);
        StorageFile? file = await storage.SaveFileAsync(options).ConfigureAwait(false);
        return file?.Path;
    }

    private async Task<bool> SaveSessionAsync(DocumentSession session, bool saveAs)
    {
        string? path = session.FilePath;
        if (saveAs || string.IsNullOrEmpty(path))
        {
            path = await PickSavePathAsync(session).ConfigureAwait(false);
            if (string.IsNullOrEmpty(path))
            {
                return false;
            }
        }

        try
        {
            bool ok = await AppServices.InvokeAsync(() =>
            {
                try
                {
                    bool result = AppServices.Documents.SaveSession(session, path!);
                    RefreshMenu();
                    return result;
                }
                catch (Exception ex)
                {
                    ShowError(ex.Message);
                    return false;
                }
            }).ConfigureAwait(false);
            if (ok)
            {
                await AppServices.InvokeAsync(FocusEditorSoon);
            }
            return ok;
        }
        catch (Exception ex)
        {
            await AppServices.InvokeAsync(() => ShowError(ex.Message));
            return false;
        }
    }

    private async Task<bool> SaveActiveAsync(bool saveAs)
    {
        DocumentSession? session = ActiveSession;
        if (session == null)
        {
            return false;
        }
        return await SaveSessionAsync(session, saveAs).ConfigureAwait(false);
    }

    private void RequestCloseTab(DocumentSession session)
    {
        if (_tabPromptActive)
        {
            return;
        }
        _tabPromptActive = true;
        try
        {
            if (session.IsModified)
            {
                int choice = Win32Native.MessageBoxW(
                    OwnerHwnd,
                    Localization.Format("message.saveChanges", session.DisplayName),
                    Localization.T("error.title"),
                    Win32Native.MbYesNoCancel | Win32Native.MbIconQuestion);
                if (choice == Win32Native.IdCancel || choice == 0)
                {
                    return;
                }
                if (choice == Win32Native.IdYes)
                {
                    if (!SaveActiveSync(session))
                    {
                        return;
                    }
                }
            }
            if (!AppServices.Documents.Sessions.Contains(session))
            {
                return;
            }
            AppServices.Documents.CloseSession(session);
            RefreshMenu();
            FocusEditorSoon();
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
        finally
        {
            _tabPromptActive = false;
        }
    }

    private bool SaveActiveSync(DocumentSession session)
    {
        string? path = session.FilePath;
        if (string.IsNullOrEmpty(path))
        {
            path = PickSavePathAsync(session).GetAwaiter().GetResult();
            if (string.IsNullOrEmpty(path))
            {
                return false;
            }
        }
        try
        {
            AppServices.Documents.SaveSession(session, path!);
            return true;
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
            return false;
        }
    }

    // ---------- Dialogs ----------

    private Window? CreateDialogWindow(string title, double width, double height)
    {
        var options = new WindowOptions
        {
            Title = title,
            Size = new Size((float)width, (float)height),
            Resizable = false,
            ShowInTaskbar = true,
            MinWidth = width,
            MinHeight = height,
            Icon = AppIcon.Load(),
        };
        return new Window(options);
    }

    private void ShowDialog(Window dialog)
    {
        Window? owner = HostWindow;
        if (owner != null && !owner.IsClosed)
        {
            dialog.Show(owner);
            try
            {
                dialog.CenterOnOwner();
            }
            catch
            {
            }
        }
        else
        {
            dialog.Show();
        }
    }

    private void ShowAbout()
    {
        Window? win = CreateDialogWindow(Localization.T("about.title"), 480, 310);
        if (win == null) return;
        win.Content = new Views.AboutDialog
        {
            OnAccept = win.Close,
        };
        ShowDialog(win);
    }

    private Task ShowSettingsDialogAsync()
    {
        Window? win = CreateDialogWindow(Localization.T("settings.title"), 560, 680);
        if (win == null) return Task.CompletedTask;
        win.Content = new Views.SettingsDialog
        {
            OnCancel = win.Close,
            OnApply = result =>
            {
                ApplySettings(result);
                win.Close();
            },
        };
        ShowDialog(win);
        return Task.CompletedTask;
    }

    internal void ApplySettings(SettingsResult result)
    {
        EditorPreferences prefs = AppServices.Preferences;
        prefs.UiFontFamily = result.UiFontFamily;
        prefs.FontFamily = result.EditorFontFamily;
        prefs.FontSize = result.FontSize;
        prefs.TabSize = result.TabSize;
        prefs.InsertSpaces = result.InsertSpaces;
        prefs.WordWrap = result.WordWrap;
        prefs.ShowLineNumbers = result.ShowLineNumbers;
        prefs.ShowIndentGuides = result.ShowIndentGuides;
        prefs.ShowToolbar = result.ShowToolbar;
        prefs.DarkTheme = result.DarkTheme;
        prefs.Language = Localization.NormalizeCode(result.Language);

        AppServices.UiFont.Value = result.UiFontFamily;
        AppServices.ToolbarVisible.Value = result.ShowToolbar;
        Localization.SetLanguage(result.Language);
        AppServices.Theme.SetDark(result.DarkTheme);
        AppServices.Documents.ApplySettingsChanged();
        EditorHost.Instance?.RefreshOptions();
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
    }

    private Task ShowGoToLineDialogAsync()
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return Task.CompletedTask;
        Window? win = CreateDialogWindow(Localization.T("goto.title"), 380, 240);
        if (win == null) return Task.CompletedTask;
        win.Content = new Views.GoToLineDialog
        {
            MaxLine = Math.Max(1, CountLines(s.TextLf)),
            CurrentLine = s.CursorLine + 1,
            CurrentColumn = s.CursorColumn + 1,
            OnCancel = win.Close,
            OnGo = (line, col) =>
            {
                win.Close();
                GoToLine(line, col);
            },
        };
        ShowDialog(win);
        return Task.CompletedTask;
    }

    private static int CountLines(string textLf)
    {
        if (string.IsNullOrEmpty(textLf))
        {
            return 1;
        }
        int lines = 1;
        foreach (char c in textLf)
        {
            if (c == '\n') lines++;
        }
        return lines;
    }

    private void GoToLine(int line, int col)
    {
        CodeEditor? editor = EditorHost.CurrentEditor;
        if (editor == null)
        {
            return;
        }
        var position = new TextPosition(Math.Max(1, line), Math.Max(1, col));
        editor.SetPosition(position, "api");
        editor.RevealPositionInCenter(position);
        FocusEditorSoon();
    }

    // ---------- Menu building (Notepad4.rc menu, display-only in the shell) ----------

    private void BuildMenu()
    {
        NativeMenu main = Notepad4Menu.BuildNativeMenu();
        _menu = main;
        NativeMenuBar? bar = HostWindow?.MenuBar;
        if (bar != null)
        {
            bar.Menu = main;
        }
    }

    internal NativeMenu? MenuForTests => _menu;
}
