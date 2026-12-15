using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Threading.Tasks;
using AwAUI;
using AwAUI.Platform;
using AwAUI.UI;
using AwAUI.Win32;
using AwaNotepad.Controls;
using AwaNotepad.Interop;
using AwaNotepad.Services;
using AwaNotepad.Views;
using Monac.Interop;

namespace AwaNotepad;

public partial class MainPage
{
    private EditorWindowHook? _mainHook;
    private NativeMenu? _menu;
    private bool _allowWindowClose;
    private bool _exitPromptActive;
    private bool _tabPromptActive;

    protected override void OnMount()
    {
        base.OnMount();
        DocumentManager docs = AppServices.Documents;
        Window? window = HostWindow;
        StorageProvider? storage = Root?.StorageProvider ?? window?.StorageProvider;
        AppServices.AttachWindow(window, storage, Root?.Host?.Dispatcher);

        AppServices.CurrentShortcutHandler = HandleShortcut;
        AppServices.CurrentZoomHandler = HandleZoom;
        AppServices.CurrentDropHandler = paths => _ = OpenFilesFromDropAsync(paths);
        AppServices.CurrentOpenFilesHandler = paths => _ = OpenFilesFromDropAsync(paths);
        AppServices.CurrentOpenFolderHandler = OpenFolderClick;
        AppServices.CurrentCloseTabHandler = session => RequestCloseTab(session);
        AppServices.CurrentNewTabHandler = NewTab;
        AppServices.Theme.Changed += OnThemeChanged;
        Localization.Changed += OnLanguageChanged;
        docs.TitleChanged += OnTitleChanged;
        docs.ActiveDocumentChanged += OnActiveDocumentChanged;

        if (window != null)
        {
            window.Title = docs.Status.Value.Title;
            window.ClosingRequested += OnWindowClosingRequested;
        }

        AttachMainWindowHook();
        BuildMenu();

        Root?.RequestAfterLayout(() =>
        {
            AttachMainWindowHook();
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
        docs.TitleChanged -= OnTitleChanged;
        docs.ActiveDocumentChanged -= OnActiveDocumentChanged;
        if (ReferenceEquals(AppServices.CurrentShortcutHandler, (Func<uint, bool, bool, bool, bool>)HandleShortcut))
        {
            AppServices.CurrentShortcutHandler = null;
        }
        AppServices.CurrentZoomHandler = null;
        AppServices.CurrentDropHandler = null;
        AppServices.CurrentOpenFilesHandler = null;
        AppServices.CurrentOpenFolderHandler = null;
        AppServices.CurrentCloseTabHandler = null;
        AppServices.CurrentNewTabHandler = null;
        if (_mainHook != null)
        {
            _mainHook.Dispose();
            _mainHook = null;
        }
        if (HostWindow != null)
        {
            HostWindow.ClosingRequested -= OnWindowClosingRequested;
        }
        AppServices.Preferences.Save();
    }

    private void AttachMainWindowHook()
    {
        if (_mainHook != null)
        {
            return;
        }
        // NativeViewHost reparents the active monac HWND into an internal clip container.
        if (HostWindow?.Host?.Window is Win32Window win32 && win32.Handle != IntPtr.Zero)
        {
            _mainHook = EditorWindowHook.Attach(win32.Handle);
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
        "cut" => "\uE8C6",
        "copy" => "\uE8C8",
        "paste" => "\uE77F",
        "find" => "\uE721",
        "replace" => "\uE8AB",
        "wrap" => "\uE8A9",
        "goto" => "\uE8B7",
        "settings" => "\uE713",
        _ => "\uE783",
    };

    private string ThemeIcon() => AppServices.Theme.IsDark.Value ? "\uE706" : "\uE708";

    // ---------- Toolbar / Tab click handlers ----------

    private void NewTab()
    {
        AppServices.Documents.NewDocument();
        RefreshMenu();
        FocusEditorSoon();
    }

    private void SelectTab(DocumentSession session)
    {
        AppServices.Documents.Activate(session);
        RefreshMenu();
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
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        s.Editor.Undo();
        MonacEditorHost.FocusActiveEditor();
    }

    private void RedoClick()
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        s.Editor.Redo();
        MonacEditorHost.FocusActiveEditor();
    }

    private void CutClick() => SendEditorMessage(Win32Native.WmCut);
    private void CopyClick() => SendEditorMessage(Win32Native.WmCopy);
    private void PasteClick() => SendEditorMessage(Win32Native.WmPaste);

    private void FindClick(bool replace)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        s.Editor.FindBarOpen(replace);
        MonacEditorHost.FocusActiveEditor();
    }

    private void ToggleWrapClick()
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        s.WrapMode = s.WrapMode == MonacWrapMode.Word ? MonacWrapMode.Off : MonacWrapMode.Word;
        AppServices.Preferences.WordWrap = s.WrapMode == MonacWrapMode.Word;
        AppServices.Documents.ApplySessionOptions(s);
        AppServices.Documents.UpdateStatus();
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
    }

    private void GoToLineClick()
    {
        _ = ShowGoToLineDialogAsync();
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

    private void SendEditorMessage(uint msg)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        nint hwnd = s.Hwnd;
        if (hwnd != IntPtr.Zero)
        {
            Win32Native.SendMessageW(hwnd, msg, 0, 0);
            Win32Native.SetFocus(hwnd);
        }
    }

    private void ShowError(string message)
    {
        if (string.IsNullOrEmpty(message)) return;
        Win32Native.MessageBoxW(OwnerHwnd, message, T("error.title"), Win32Native.MbOk | Win32Native.MbIconError);
    }

    private void ShowInfo(string message)
    {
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
            MonacEditorHost.FocusActiveEditor();
            return;
        }
        root.RequestAfterLayout(() => root.RequestAfterLayout(MonacEditorHost.FocusActiveEditor));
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
            var options = new FilePickerOptions { Title = Localization.T("menu.file.open").Replace("&", string.Empty).Replace("...", string.Empty).Split('\t')[0], AllowMultiple = true };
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

    private async Task<bool> ConfirmCloseAsync(DocumentSession session)
    {
        if (!session.IsModified)
        {
            return true;
        }
        int choice = await AppServices.InvokeAsync(() => Win32Native.MessageBoxW(
            OwnerHwnd,
            Localization.Format("message.saveChanges", session.DisplayName),
            Localization.T("error.title"),
            Win32Native.MbYesNoCancel | Win32Native.MbIconQuestion)).ConfigureAwait(false);
        if (choice == Win32Native.IdCancel || choice == 0)
        {
            return false;
        }
        if (choice == Win32Native.IdNo)
        {
            return true;
        }
        if (choice == Win32Native.IdYes)
        {
            return await SaveSessionAsync(session, false).ConfigureAwait(false);
        }
        return false;
    }

    private async void RequestCloseTab(DocumentSession session)
    {
        if (_tabPromptActive)
        {
            return;
        }
        _tabPromptActive = true;
        try
        {
            bool canClose = await ConfirmCloseAsync(session).ConfigureAwait(false);
            if (!canClose)
            {
                return;
            }
            await AppServices.InvokeAsync(() =>
            {
                if (!AppServices.Documents.Sessions.Contains(session))
                {
                    return;
                }
                AppServices.Documents.CloseSession(session);
                RefreshMenu();
                FocusEditorSoon();
            }).ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            await AppServices.InvokeAsync(() => ShowError(ex.Message));
        }
        finally
        {
            _tabPromptActive = false;
        }
    }

    private void RequestCloseActiveTab()
    {
        if (ActiveSession is { } s)
        {
            RequestCloseTab(s);
        }
    }

    private void RevertActive()
    {
        DocumentSession? s = ActiveSession;
        if (s == null || string.IsNullOrEmpty(s.FilePath)) return;
        if (s.IsModified)
        {
            int r = Win32Native.MessageBoxW(OwnerHwnd,
                Localization.Format("message.revert", s.DisplayName),
                Localization.T("error.title"), Win32Native.MbYesNo | Win32Native.MbIconQuestion);
            if (r != Win32Native.IdYes) return;
        }
        try
        {
            AppServices.Documents.ReloadSession(s);
            RefreshMenu();
            FocusEditorSoon();
        }
        catch (Exception ex)
        {
            ShowError(ex.Message);
        }
    }

    private void RequestExit()
    {
        HostWindow?.Close();
    }

    private void OnWindowClosingRequested(WindowClosingEventArgs e)
    {
        if (_allowWindowClose)
        {
            return;
        }
        bool anyModified = false;
        foreach (DocumentSession s in AppServices.Documents.Sessions)
        {
            if (s.IsModified)
            {
                anyModified = true;
                break;
            }
        }
        if (!anyModified)
        {
            AppServices.Preferences.Save();
            return;
        }
        e.Cancel = true;
        if (_exitPromptActive)
        {
            return;
        }
        _ = PromptExitAsync();
    }

    private async Task PromptExitAsync()
    {
        if (_exitPromptActive)
        {
            return;
        }
        _exitPromptActive = true;
        try
        {
            var snapshot = new List<DocumentSession>(AppServices.Documents.Sessions);
            foreach (DocumentSession s in snapshot)
            {
                if (!AppServices.Documents.Sessions.Contains(s) || !s.IsModified)
                {
                    continue;
                }
                int choice = await AppServices.InvokeAsync(() => Win32Native.MessageBoxW(
                    OwnerHwnd,
                    Localization.Format("message.saveChanges", s.DisplayName),
                    Localization.T("error.title"),
                    Win32Native.MbYesNoCancel | Win32Native.MbIconQuestion)).ConfigureAwait(false);
                if (choice == Win32Native.IdCancel || choice == 0)
                {
                    return;
                }
                if (choice == Win32Native.IdYes)
                {
                    bool saved = await SaveSessionAsync(s, false).ConfigureAwait(false);
                    if (!saved)
                    {
                        return;
                    }
                }
            }
            await AppServices.InvokeAsync(() =>
            {
                _allowWindowClose = true;
                AppServices.Preferences.Save();
                HostWindow?.Close();
            }).ConfigureAwait(false);
        }
        catch (Exception ex)
        {
            await AppServices.InvokeAsync(() => ShowError(ex.Message));
        }
        finally
        {
            _exitPromptActive = false;
        }
    }

    // ---------- View / Encoding / EOL / Language commands ----------

    private bool ToggleWrap()
    {
        ToggleWrapClick();
        return true;
    }

    private bool ToggleLineNumbers()
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return false;
        s.ShowLineNumbers = !s.ShowLineNumbers;
        AppServices.Preferences.ShowLineNumbers = s.ShowLineNumbers;
        AppServices.Documents.ApplySessionOptions(s);
        AppServices.Documents.UpdateStatus();
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
        return true;
    }

    private bool ToggleIndentGuides()
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return false;
        s.ShowIndentGuides = !s.ShowIndentGuides;
        AppServices.Preferences.ShowIndentGuides = s.ShowIndentGuides;
        AppServices.Documents.ApplySessionOptions(s);
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
        return true;
    }

    private bool HandleZoom(int delta)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return false;
        float newSize = Math.Clamp(AppServices.Preferences.FontSize + delta, 6f, 72f);
        if (Math.Abs(newSize - AppServices.Preferences.FontSize) < 0.01f)
        {
            return true;
        }
        AppServices.Preferences.FontSize = newSize;
        AppServices.Documents.ApplyOptionsToAll();
        AppServices.Documents.UpdateStatus();
        AppServices.Preferences.Save();
        FocusEditorSoon();
        return true;
    }

    private void ResetZoom()
    {
        AppServices.Preferences.FontSize = 14f;
        AppServices.Documents.ApplyOptionsToAll();
        AppServices.Documents.UpdateStatus();
        AppServices.Preferences.Save();
        FocusEditorSoon();
    }

    private void SetEncoding(TextEncodingKind encoding)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        AppServices.Documents.SetEncoding(s, encoding);
        RefreshMenu();
        FocusEditorSoon();
    }

    private void SetLineEnding(LineEnding eol)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        AppServices.Documents.SetLineEnding(s, eol);
        RefreshMenu();
        FocusEditorSoon();
    }

    private void SetLanguage(LanguageInfo language)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        s.Language = language;
        AppServices.Documents.ApplyLanguage(s);
        AppServices.Documents.NotifyViewChanged(s);
        RefreshMenu();
        FocusEditorSoon();
    }

    private void ToggleToolbar()
    {
        AppServices.ToolbarVisible.Value = !AppServices.ToolbarVisible.Value;
        AppServices.Preferences.ShowToolbar = AppServices.ToolbarVisible.Value;
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
    }

    // ---------- Keyboard shortcuts ----------

    private bool HandleShortcut(uint vk, bool ctrl, bool shift, bool alt)
    {
        if (alt && !ctrl && vk == 0x73) // Alt+F4
        {
            RequestExit();
            return true;
        }
        if (ctrl && !alt)
        {
            switch (vk)
            {
                case 'N':
                    NewTab();
                    return true;
                case 'T':
                    NewTab();
                    return true;
                case 'W':
                    if (shift) return ToggleWrap();
                    RequestCloseActiveTab();
                    return true;
                case 'O':
                    if (shift)
                    {
                        OpenFolderClick();
                    }
                    else
                    {
                        OpenFileClick();
                    }
                    return true;
                case 'S':
                    SaveClick(shift);
                    return true;
                case 'G':
                    if (shift) return ToggleIndentGuides();
                    GoToLineClick();
                    return true;
                case 'A':
                    return false; // handled by monac
                case 'F':
                case 'H':
                    return false; // monac built-in find/replace bar
                case 'D':
                    if (shift)
                    {
                        EditCommand(TextCommands.DeleteLine);
                    }
                    else
                    {
                        EditCommand(TextCommands.DuplicateLine);
                    }
                    return true;
                case 'U':
                    CaseCommand(shift ? TextCommands.CaseStyle.Upper : TextCommands.CaseStyle.Lower);
                    return true;
                case 'J':
                    EditCommand(TextCommands.JoinLines);
                    return true;
                case 0x74: // Ctrl+F5
                    EditCommand(e => TextCommands.InsertDateTime(e, TextCommands.DateTimeKind.LongDate));
                    return true;
                case 0x09: // Tab
                    AppServices.Documents.CycleActive(shift ? -1 : 1);
                    RefreshMenu();
                    FocusEditorSoon();
                    return true;
                case 0x21: // PageUp
                    AppServices.Documents.CycleActive(-1);
                    RefreshMenu();
                    FocusEditorSoon();
                    return true;
                case 0x22: // PageDown
                    AppServices.Documents.CycleActive(1);
                    RefreshMenu();
                    FocusEditorSoon();
                    return true;
                case 0x6B: // VK_ADD
                case 0xBB: // VK_OEM_PLUS
                    return HandleZoom(1);
                case 0x6D: // VK_SUBTRACT
                case 0xBD: // VK_OEM_MINUS
                    return HandleZoom(-1);
                case 0x30: // Ctrl+0
                    ResetZoom();
                    return true;
                case 0x7A: // Ctrl+F11
                    ToggleToolbar();
                    return true;
                case 0x7B: // Ctrl+F12
                    SettingsClick();
                    return true;
                case 'M':
                    return true;
                case 'P':
                    return true;
            }
            if (shift)
            {
                switch (vk)
                {
                    case 'N':
                        return ToggleLineNumbers();
                    case 'G':
                        return ToggleIndentGuides();
                    case 'W':
                        return ToggleWrap();
                    case 'B':
                        ToggleSidebar();
                        return true;
                }
            }
        }
        if (ctrl && alt && !shift)
        {
            switch (vk)
            {
                case 'U':
                    CaseCommand(TextCommands.CaseStyle.Invert);
                    return true;
            }
        }
        if (!ctrl && alt)
        {
            switch (vk)
            {
                case 0x26: // Alt+Up
                    MoveLineCommand(-1);
                    return true;
                case 0x28: // Alt+Down
                    MoveLineCommand(1);
                    return true;
                case 'T':
                    EditCommand(TextCommands.TrimTrailingBlanks);
                    return true;
                case 'R':
                    EditCommand(TextCommands.RemoveBlankLines);
                    return true;
                case 'B':
                    EditCommand(TextCommands.MergeBlankLines);
                    return true;
                case 'O':
                    SortLinesCommand(false);
                    return true;
                case 'S':
                    EditCommand(TextCommands.TransposeLines);
                    return true;
            }
        }
        if (!ctrl && !alt)
        {
            switch (vk)
            {
                case 0x74: // F5
                    RevertActive();
                    return true;
                case 0x75: // F6
                    SaveClick(true);
                    return true;
            }
        }
        return false;
    }

    // ---------- Menu building ----------

    private static NativeMenuItem Item(string text, Action? click = null, string? gesture = null)
    {
        var item = new NativeMenuItem(text ?? string.Empty) { IsEnabled = click != null };
        if (click != null)
        {
            item.Click += click;
        }
        if (!string.IsNullOrEmpty(gesture))
        {
            item.Gesture = gesture;
        }
        return item;
    }

    private static NativeMenuItem LocItem(string key, Action? click = null)
    {
        string raw = Localization.T(key);
        string text = raw;
        string? gesture = null;
        int tab = raw.IndexOf('\t');
        if (tab >= 0)
        {
            text = raw[..tab];
            gesture = raw[(tab + 1)..];
        }
        return Item(text, click, gesture);
    }

    private static NativeMenuItem LocCheckItem(string key, Action click, bool isChecked)
    {
        NativeMenuItem item = LocItem(key, click);
        item.IsChecked = isChecked;
        return item;
    }

    private static NativeMenuItem CheckItem(string text, Action click, bool isChecked)
    {
        NativeMenuItem item = Item(text, click);
        item.IsChecked = isChecked;
        return item;
    }

    private static NativeMenu MakeMenu(params NativeMenuItem[] items)
    {
        var menu = new NativeMenu();
        foreach (NativeMenuItem item in items)
        {
            menu.Items.Add(item);
        }
        return menu;
    }

    private NativeMenu? BuildMenuModel()
    {
        DocumentSession? active = ActiveSession;
        EditorPreferences prefs = AppServices.Preferences;

        // File
        var recentItems = new List<NativeMenuItem>();
        if (prefs.RecentFiles.Count == 0)
        {
            recentItems.Add(LocItem("menu.file.recentEmpty"));
        }
        else
        {
            foreach (string path in prefs.RecentFiles)
            {
                string captured = path;
                recentItems.Add(Item(captured, () => OpenFiles(new[] { captured })));
            }
        }
        NativeMenu recentMenu = MakeMenu(recentItems.ToArray());

        NativeMenu fileMenu = MakeMenu(
            LocItem("menu.file.newTab", NewTab),
            LocItem("menu.file.open", OpenFileClick),
            LocItem("menu.file.openFolder", OpenFolderClick),
            LocItem("menu.file.save", () => SaveClick(false)),
            LocItem("menu.file.saveAs", () => SaveClick(true)),
            LocItem("menu.file.revert", RevertActive),
            NativeMenuItem.Separator(),
            new NativeMenuItem(Localization.T("menu.file.recent")) { Submenu = recentMenu },
            NativeMenuItem.Separator(),
            LocItem("menu.file.closeTab", RequestCloseActiveTab),
            LocItem("menu.file.exit", RequestExit));

        // Edit
        NativeMenu editMenu = MakeMenu(
            LocItem("menu.edit.undo", UndoClick),
            LocItem("menu.edit.redo", RedoClick),
            NativeMenuItem.Separator(),
            LocItem("menu.edit.cut", CutClick),
            LocItem("menu.edit.copy", CopyClick),
            LocItem("menu.edit.paste", PasteClick),
            LocItem("menu.edit.selectAll", SendSelectAll),
            NativeMenuItem.Separator(),
            LocItem("menu.edit.duplicateLine", () => EditCommand(TextCommands.DuplicateLine)),
            LocItem("menu.edit.deleteLine", () => EditCommand(TextCommands.DeleteLine)),
            LocItem("menu.edit.moveLineUp", () => MoveLineCommand(-1)),
            LocItem("menu.edit.moveLineDown", () => MoveLineCommand(1)),
            LocItem("menu.edit.joinLines", () => EditCommand(TextCommands.JoinLines)),
            LocItem("menu.edit.transposeLines", () => EditCommand(TextCommands.TransposeLines)),
            NativeMenuItem.Separator(),
            LocItem("menu.edit.trimTrailing", () => EditCommand(TextCommands.TrimTrailingBlanks)),
            LocItem("menu.edit.removeBlankLines", () => EditCommand(TextCommands.RemoveBlankLines)),
            LocItem("menu.edit.mergeBlankLines", () => EditCommand(TextCommands.MergeBlankLines)),
            LocItem("menu.edit.sortAsc", () => SortLinesCommand(false)),
            LocItem("menu.edit.sortDesc", () => SortLinesCommand(true)),
            NativeMenuItem.Separator(),
            LocItem("menu.edit.upperCase", () => CaseCommand(TextCommands.CaseStyle.Upper)),
            LocItem("menu.edit.lowerCase", () => CaseCommand(TextCommands.CaseStyle.Lower)),
            LocItem("menu.edit.invertCase", () => CaseCommand(TextCommands.CaseStyle.Invert)),
            LocItem("menu.edit.titleCase", () => CaseCommand(TextCommands.CaseStyle.Title)),
            LocItem("menu.edit.sentenceCase", () => CaseCommand(TextCommands.CaseStyle.Sentence)),
            NativeMenuItem.Separator(),
            LocItem("menu.edit.insertDateTime", () => EditCommand(e => TextCommands.InsertDateTime(e, TextCommands.DateTimeKind.LongDate))),
            LocItem("menu.edit.insertShortDate", () => EditCommand(e => TextCommands.InsertDateTime(e, TextCommands.DateTimeKind.ShortDate))),
            LocItem("menu.edit.insertUtcDateTime", () => EditCommand(e => TextCommands.InsertDateTime(e, TextCommands.DateTimeKind.UtcDateTime))),
            LocItem("menu.edit.insertUnixTimestamp", () => EditCommand(e => TextCommands.InsertDateTime(e, TextCommands.DateTimeKind.UnixTimestamp))),
            LocItem("menu.edit.insertGuid", () => EditCommand(e => TextCommands.InsertAtCaret(e, Guid.NewGuid().ToString("D")))));

        // Search
        NativeMenu searchMenu = MakeMenu(
            LocItem("menu.search.find", () => FindClick(false)),
            LocItem("menu.search.replace", () => FindClick(true)),
            LocItem("menu.search.goToLine", GoToLineClick));

        // View
        NativeMenu uiLanguageMenu = MakeMenu(
            LocCheckItem("menu.view.languageZh", () => SetUiLanguage(Localization.ZhCnCode), Localization.CurrentLanguage == UiLanguage.ZhCn),
            LocCheckItem("menu.view.languageEn", () => SetUiLanguage(Localization.EnUsCode), Localization.CurrentLanguage == UiLanguage.EnUs));

        NativeMenu viewMenu = MakeMenu(
            LocCheckItem("menu.view.wordWrap", () => ToggleWrap(), active?.WrapMode == MonacWrapMode.Word),
            LocCheckItem("menu.view.lineNumbers", () => ToggleLineNumbers(), active?.ShowLineNumbers ?? true),
            LocCheckItem("menu.view.indentGuides", () => ToggleIndentGuides(), active?.ShowIndentGuides ?? true),
            LocCheckItem("menu.view.showToolbar", ToggleToolbar, AppServices.ToolbarVisible.Value),
            LocCheckItem("menu.view.showSidebar", ToggleSidebar, AppServices.SidebarVisible.Value),
            NativeMenuItem.Separator(),
            LocItem("menu.view.zoomIn", () => HandleZoom(1)),
            LocItem("menu.view.zoomOut", () => HandleZoom(-1)),
            LocItem("menu.view.resetZoom", ResetZoom),
            NativeMenuItem.Separator(),
            LocCheckItem("menu.view.darkMode", ToggleThemeClick, AppServices.Theme.IsDark.Value),
            NativeMenuItem.Separator(),
            LocItem("menu.view.settings", SettingsClick),
            new NativeMenuItem(Localization.T("menu.view.uiLanguage")) { Submenu = uiLanguageMenu });

        // Encoding
        NativeMenu encodingMenu = MakeMenu(
            LocCheckItem("menu.encoding.ansi", () => SetEncoding(TextEncodingKind.Ansi), active?.Encoding == TextEncodingKind.Ansi),
            LocCheckItem("menu.encoding.utf8", () => SetEncoding(TextEncodingKind.Utf8), active?.Encoding == TextEncodingKind.Utf8),
            LocCheckItem("menu.encoding.utf8Bom", () => SetEncoding(TextEncodingKind.Utf8Bom), active?.Encoding == TextEncodingKind.Utf8Bom),
            LocCheckItem("menu.encoding.utf16Le", () => SetEncoding(TextEncodingKind.Utf16Le), active?.Encoding == TextEncodingKind.Utf16Le),
            LocCheckItem("menu.encoding.utf16Be", () => SetEncoding(TextEncodingKind.Utf16Be), active?.Encoding == TextEncodingKind.Utf16Be),
            LocCheckItem("menu.encoding.oem", () => SetEncoding(TextEncodingKind.Oem), active?.Encoding == TextEncodingKind.Oem));

        // Line endings
        NativeMenu eolMenu = MakeMenu(
            LocCheckItem("menu.eol.crlf", () => SetLineEnding(LineEnding.CrLf), active?.LineEnding == LineEnding.CrLf),
            LocCheckItem("menu.eol.lf", () => SetLineEnding(LineEnding.Lf), active?.LineEnding == LineEnding.Lf),
            LocCheckItem("menu.eol.cr", () => SetLineEnding(LineEnding.Cr), active?.LineEnding == LineEnding.Cr));

        // Syntax
        var langItems = new List<NativeMenuItem>
        {
            CheckItem(Localization.LanguageDisplayName(LanguageMap.PlainText), () => SetLanguage(LanguageMap.PlainText), active?.Language.Id == LanguageMap.PlainTextId),
        };
        foreach (LanguageInfo lang in LanguageMap.All)
        {
            LanguageInfo captured = lang;
            langItems.Add(CheckItem(Localization.LanguageDisplayName(captured), () => SetLanguage(captured),
                string.Equals(active?.Language.Id, captured.Id, StringComparison.OrdinalIgnoreCase)));
        }
        NativeMenu languageMenu = MakeMenu(langItems.ToArray());

        // Help
        NativeMenu helpMenu = MakeMenu(
            LocItem("menu.help.about", ShowAbout));

        var main = new NativeMenu();
        main.Items.Add(new NativeMenuItem(Localization.T("menu.file")) { Submenu = fileMenu });
        main.Items.Add(new NativeMenuItem(Localization.T("menu.edit")) { Submenu = editMenu });
        main.Items.Add(new NativeMenuItem(Localization.T("menu.search")) { Submenu = searchMenu });
        main.Items.Add(new NativeMenuItem(Localization.T("menu.view")) { Submenu = viewMenu });
        main.Items.Add(new NativeMenuItem(Localization.T("menu.encoding")) { Submenu = encodingMenu });
        main.Items.Add(new NativeMenuItem(Localization.T("menu.lineEndings")) { Submenu = eolMenu });
        main.Items.Add(new NativeMenuItem(Localization.T("menu.syntax")) { Submenu = languageMenu });
        main.Items.Add(new NativeMenuItem(Localization.T("menu.help")) { Submenu = helpMenu });
        return main;
    }

    private void BuildMenu()
    {
        NativeMenu? main = BuildMenuModel();
        _menu = main;
        NativeMenuBar? bar = HostWindow?.MenuBar;
        if (bar != null)
        {
            bar.Menu = main;
        }
    }

    internal NativeMenu? MenuForTests => _menu;

    private void SetUiLanguage(string code)
    {
        Localization.SetLanguage(code);
        AppServices.Preferences.Language = Localization.NormalizeCode(code);
        AppServices.Preferences.Save();
        RefreshMenu();
    }

    private void SendSelectAll()
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        int lines = s.Editor.LineCount;
        if (lines <= 0) return;
        uint lastLine = (uint)(lines - 1);
        uint lastCol = (uint)s.Editor.GetLine(lastLine).Length;
        s.Editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(0, 0), Active = new MonacPos(lastLine, lastCol) },
        });
        MonacEditorHost.FocusActiveEditor();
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
        AppServices.Preferences.Save();
        RefreshMenu();
        FocusEditorSoon();
    }

    private Task ShowGoToLineDialogAsync()
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return Task.CompletedTask;
        int maxLine = Math.Max(1, s.Editor.LineCount);
        MonacPos caret = TextCommands.PrimaryCaret(s.Editor);
        Window? win = CreateDialogWindow(Localization.T("goto.title"), 380, 240);
        if (win == null) return Task.CompletedTask;
        win.Content = new Views.GoToLineDialog
        {
            MaxLine = maxLine,
            CurrentLine = (int)caret.Line + 1,
            CurrentColumn = (int)caret.Col + 1,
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

    private Window? CreateDialogWindow(string title, double width, double height)
    {
        var options = new WindowOptions
        {
            Title = title,
            Size = new Size((float)width, (float)height),
            Resizable = false,
            // Owned windows are not shown in the taskbar automatically; leaving ShowInTaskbar=true
            // avoids WS_EX_TOOLWINDOW which makes the title bar icon disappear on Windows 11.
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

    private void GoToLine(int line, int col)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        TextCommands.GoToLine(s.Editor, line, col);
        s.Editor.FindBarClose();
        FocusEditorSoon();
    }

    private void EditCommand(Action<MonacEditor> action)
    {
        DocumentSession? s = ActiveSession;
        if (s == null) return;
        action(s.Editor);
        AppServices.Documents.UpdateStatus();
        RefreshMenu();
        FocusEditorSoon();
    }

    private void MoveLineCommand(int delta) => EditCommand(e => TextCommands.MoveLine(e, delta));
    private void CaseCommand(TextCommands.CaseStyle style) => EditCommand(e => TextCommands.ConvertCase(e, style));
    private void SortLinesCommand(bool descending) => EditCommand(e => TextCommands.SortLines(e, descending, ignoreCase: true));
}
