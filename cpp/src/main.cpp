#include "common.h"
#include "App.h"
#include "Localization.h"
#include "MainFrame.h"
#include "Preferences.h"
#include "Resource.h"
#include "ShellIntegration.h"
#include "SingleInstance.h"
#include "Theme.h"
#include "Util.h"

CAppModule _Module;
extern HANDLE g_hDefaultHeap;
extern UINT g_uSystemDPI;

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, PWSTR, int)
{
    ::SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    HRESULT hrCom = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);

    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_WIN95_CLASSES | ICC_STANDARD_CLASSES | ICC_BAR_CLASSES | ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES;
    ::InitCommonControlsEx(&icc);

    _Module.Init(nullptr, hInst);
    g_hDefaultHeap = ::GetProcessHeap();
#if defined(_WIN32_WINNT_WIN10) && (_WIN32_WINNT >= _WIN32_WINNT_WIN10)
    g_uSystemDPI = ::GetDpiForSystem();
#else
    Scintilla_LoadDpiForWindow();
#endif
    Scintilla_RegisterClasses(hInst);

    int argc = 0;
    LPWSTR* argv = ::CommandLineToArgvW(::GetCommandLineW(), &argc);
    AppState& app = App();
    app.instance = hInst;

    bool shellInstall = false;
    bool shellUninstall = false;
    bool explicitTheme = false;
    bool argDark = false;
    bool forceNewInstance = false;
    bool hasDocumentArg = false;
    if (argv != nullptr)
    {
        for (int i = 1; i < argc; ++i)
        {
            const wchar_t* arg = argv[i];
            if (util::IEquals(arg, L"--dark"))
            {
                argDark = true;
                explicitTheme = true;
            }
            else if (util::IEquals(arg, L"--light"))
            {
                argDark = false;
                explicitTheme = true;
            }
            else if (util::IEquals(arg, L"--software"))
            {
                app.startSoftware = true;
            }
            else if (util::IEquals(arg, L"--devtools"))
            {
                // ignored
            }
            else if (util::IEquals(arg, L"--install-shell"))
            {
                shellInstall = true;
            }
            else if (util::IEquals(arg, L"--uninstall-shell"))
            {
                shellUninstall = true;
            }
            else if (util::IEquals(arg, L"--new-instance"))
            {
                forceNewInstance = true;
            }
            else if (arg[0] != L'-' && util::DirectoryExists(arg))
            {
                app.startupFolders.push_back(util::FullPath(arg));
                hasDocumentArg = true;
            }
            else if (arg[0] != L'-' && util::FileExists(arg))
            {
                app.startupFiles.push_back(util::FullPath(arg));
                hasDocumentArg = true;
            }
        }
        ::LocalFree(argv);
    }

    if (shellInstall)
    {
        try
        {
            shell::SetFileMenu(true);
            shell::SetFolderMenu(true);
        }
        catch (...)
        {
        }
    }
    if (shellUninstall)
    {
        try
        {
            shell::SetFileMenu(false);
            shell::SetFolderMenu(false);
        }
        catch (...)
        {
        }
    }
    if ((shellInstall || shellUninstall) && !hasDocumentArg)
    {
        _Module.Term();
        if (SUCCEEDED(hrCom)) ::CoUninitialize();
        return 0;
    }

    app.prefs = EditorPreferences::Load();

    // Single-instance handling: the first instance becomes the primary target;
    // later launches that open files forward their paths to it when enabled.
    const bool primaryInstance = singleinstance::AcquirePrimaryRole();
    const bool hasOpenRequest = !app.startupFolders.empty() || !app.startupFiles.empty();
    if (!primaryInstance && hasOpenRequest && app.prefs.singleInstance && !forceNewInstance)
    {
        std::vector<std::wstring> paths;
        paths.reserve(app.startupFolders.size() + app.startupFiles.size());
        paths.insert(paths.end(), app.startupFolders.begin(), app.startupFolders.end());
        paths.insert(paths.end(), app.startupFiles.begin(), app.startupFiles.end());
        if (singleinstance::ForwardToExisting(paths))
        {
            Scintilla_ReleaseResources();
            _Module.Term();
            if (SUCCEEDED(hrCom)) ::CoUninitialize();
            return 0;
        }
    }

    loc::SetLanguage(app.prefs.language);
    app.darkTheme = explicitTheme ? argDark : app.prefs.darkTheme;
    theme::SetDark(app.darkTheme);
    app.toolbarVisible = app.prefs.showToolbar;
    app.sidebarVisible = app.prefs.showSidebar;

    std::wstring root;
    if (!app.startupFolders.empty()) root = app.startupFolders[0];
    else if (!app.startupFiles.empty()) root = util::DirName(app.startupFiles[0]);
    else root = app.prefs.sidebarRoot;
    if (!root.empty())
    {
        root = util::FullPath(root);
        if (!util::DirectoryExists(root)) root.clear();
    }
    app.sidebarRoot = root;

    UINT sysDpi = 96;
    HDC screenDc = ::GetDC(nullptr);
    if (screenDc)
    {
        sysDpi = (UINT)::GetDeviceCaps(screenDc, LOGPIXELSX);
        ::ReleaseDC(nullptr, screenDc);
    }
    if (sysDpi < 48 || sysDpi > 960) sysDpi = 96;
    RECT rc{ 0, 0, theme::Scale(1120, sysDpi), theme::Scale(760, sysDpi) };
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    ::AdjustWindowRectEx(&rc, style, TRUE, 0);

    CMainFrame frame;
    if (!frame.Create(nullptr, &rc, L"NotepadCpp", style, 0))
    {
        if (primaryInstance) singleinstance::UnpublishPrimaryWindow();
        _Module.Term();
        if (SUCCEEDED(hrCom)) ::CoUninitialize();
        return 1;
    }
    if (primaryInstance) singleinstance::PublishPrimaryWindow(frame.m_hWnd);
    frame.CenterWindow();
    frame.ShowWindow(SW_SHOW);
    frame.UpdateWindow();

    CMessageLoop loop;
    _Module.AddMessageLoop(&loop);
    loop.AddMessageFilter(&frame);
    int code = loop.Run();
    _Module.RemoveMessageLoop();
    if (primaryInstance) singleinstance::UnpublishPrimaryWindow();
    Scintilla_ReleaseResources();
    _Module.Term();
    if (SUCCEEDED(hrCom)) ::CoUninitialize();
    return code;
}
