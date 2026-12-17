#include "common.h"
#include "MainFrame.h"
#include "App.h"
#include "Dialogs.h"
#include "Localization.h"
#include "Resource.h"
#include "ShellIntegration.h"
#include "SingleInstance.h"
#include "TextCommands.h"
#include "TextEncoding.h"
#include "Theme.h"
#include "UiUtil.h"
#include "Util.h"

#include <shobjidl.h>

static std::wstring CleanMenuTitle(const std::wstring& raw)
{
    std::wstring t = raw;
    size_t tab = t.find(L'\t');
    if (tab != std::wstring::npos) t = t.substr(0, tab);
    t = util::ReplaceAll(t, L"&", L"");
    t = util::ReplaceAll(t, L"...", L"");
    return util::Trim(t);
}

static std::vector<std::wstring> PickFiles(HWND owner, const std::wstring& title, bool multiple)
{
    std::vector<std::wstring> result;
    CComPtr<IFileOpenDialog> dlg;
    if (FAILED(::CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))) || !dlg)
    {
        return result;
    }
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    opts |= FOS_FORCEFILESYSTEM | FOS_FILEMUSTEXIST;
    if (multiple) opts |= FOS_ALLOWMULTISELECT;
    else opts &= ~FOS_ALLOWMULTISELECT;
    dlg->SetOptions(opts);
    dlg->SetTitle(title.c_str());
    COMDLG_FILTERSPEC types[] = {
        { L"Text and code files", L"*.txt;*.log;*.md;*.json;*.jsonc;*.ini;*.xml;*.yml;*.yaml;*.cs;*.c;*.h;*.cpp;*.hpp;*.sql;*.bat;*.ps1" },
        { L"All files", L"*.*" },
    };
    dlg->SetFileTypes(2, types);
    if (SUCCEEDED(dlg->Show(owner)))
    {
        if (multiple)
        {
            CComPtr<IShellItemArray> items;
            if (SUCCEEDED(dlg->GetResults(&items)) && items)
            {
                DWORD count = 0;
                items->GetCount(&count);
                for (DWORD i = 0; i < count; ++i)
                {
                    CComPtr<IShellItem> item;
                    if (SUCCEEDED(items->GetItemAt(i, &item)) && item)
                    {
                        PWSTR path = nullptr;
                        if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
                        {
                            result.push_back(path);
                            ::CoTaskMemFree(path);
                        }
                    }
                }
            }
        }
        else
        {
            CComPtr<IShellItem> item;
            if (SUCCEEDED(dlg->GetResult(&item)) && item)
            {
                PWSTR path = nullptr;
                if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
                {
                    result.push_back(path);
                    ::CoTaskMemFree(path);
                }
            }
        }
    }
    return result;
}

static std::wstring PickSaveFile(HWND owner, const std::wstring& title, const std::wstring& suggestedName)
{
    std::wstring result;
    CComPtr<IFileSaveDialog> dlg;
    if (FAILED(::CoCreateInstance(CLSID_FileSaveDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))) || !dlg)
    {
        return result;
    }
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_FORCEFILESYSTEM | FOS_OVERWRITEPROMPT);
    dlg->SetTitle(title.c_str());
    if (!suggestedName.empty()) dlg->SetFileName(suggestedName.c_str());
    dlg->SetDefaultExtension(L"txt");
    COMDLG_FILTERSPEC types[] = {
        { L"Text and code files", L"*.txt;*.log;*.md;*.json;*.jsonc;*.ini;*.xml;*.yml;*.yaml;*.cs;*.c;*.h;*.cpp;*.hpp;*.sql;*.bat;*.ps1" },
        { L"All files", L"*.*" },
    };
    dlg->SetFileTypes(2, types);
    if (SUCCEEDED(dlg->Show(owner)))
    {
        CComPtr<IShellItem> item;
        if (SUCCEEDED(dlg->GetResult(&item)) && item)
        {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
            {
                result = path;
                ::CoTaskMemFree(path);
            }
        }
    }
    return result;
}

static std::wstring PickFolder(HWND owner, const std::wstring& title)
{
    std::wstring result;
    CComPtr<IFileOpenDialog> dlg;
    if (FAILED(::CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg))) || !dlg)
    {
        return result;
    }
    DWORD opts = 0;
    dlg->GetOptions(&opts);
    dlg->SetOptions(opts | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST);
    dlg->SetTitle(title.c_str());
    if (SUCCEEDED(dlg->Show(owner)))
    {
        CComPtr<IShellItem> item;
        if (SUCCEEDED(dlg->GetResult(&item)) && item)
        {
            PWSTR path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) && path)
            {
                result = path;
                ::CoTaskMemFree(path);
            }
        }
    }
    return result;
}

// ---------------------------------------------------------------------------

CMainFrame::CMainFrame()
{
}

CMainFrame::~CMainFrame()
{
    if (uiFont_) { ::DeleteObject(uiFont_); uiFont_ = nullptr; }
    if (menu_) { ::DestroyMenu(menu_); menu_ = nullptr; }
}

BOOL CMainFrame::PreTranslateMessage(MSG* pMsg)
{
    if (pMsg->message == WM_KEYDOWN || pMsg->message == WM_SYSKEYDOWN)
    {
        bool ctrl = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
        bool shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
        bool alt = (::GetKeyState(VK_MENU) & 0x8000) != 0;
        if (HandleShortcut((uint32_t)pMsg->wParam, ctrl, shift, alt))
        {
            return TRUE;
        }
    }
    else if (pMsg->message == WM_MOUSEWHEEL)
    {
        bool ctrl = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
        if (ctrl)
        {
            short delta = GET_WHEEL_DELTA_WPARAM(pMsg->wParam);
            HandleZoom(delta > 0 ? 1 : -1);
            return TRUE;
        }
    }
    else if (pMsg->message == WM_DROPFILES)
    {
        HandleDroppedFiles((HDROP)pMsg->wParam);
        return TRUE;
    }
    return FALSE;
}

LRESULT CMainFrame::OnCreate(UINT, WPARAM, LPARAM, BOOL&)
{
    dpi_ = theme::DpiOf(m_hWnd);
    App().mainHwnd = m_hWnd;
    App().instance = _Module.GetModuleInstance();
    theme::SetDark(App().darkTheme);
    RecreateUiFont();

    ::DragAcceptFiles(m_hWnd, TRUE);
    SetIcon(::LoadIconW(::GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP_ICON)), TRUE);
    SetIcon(::LoadIconW(::GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP_ICON)), FALSE);

    toolbar_.Create(m_hWnd);
    tabBar_.Create(m_hWnd);
    sidebar_.Create(m_hWnd);
    statusBar_.Create(m_hWnd);

    tabBar_.onSelect = [this](int id) { SelectDocumentById(id); };
    tabBar_.onClose = [this](int id) { CloseDocumentById(id); };
    tabBar_.onNew = [this] { NewTab(); };
    sidebar_.onOpenFolder = [this] { OpenFolderDialog(); };
    sidebar_.onOpenFile = [this](const std::wstring& path) { OpenFiles({ path }); };

    docs_.Init(m_hWnd);
    docs_.OnChanged = [this] { UpdateUi(); };
    docs_.OnCursorMoved = [this] { UpdateTitleAndStatus(); };

    ApplyWindowTheme();
    RebuildMenu();
    sidebar_.SetRoot(App().sidebarRoot);
    docs_.CreateInitialDocument();
    shownSession_ = docs_.Active();
    lastMenuSession_ = shownSession_;
    LayoutChildren();
    ShowActiveEditor();

    if (!App().startupFolders.empty())
    {
        SetSidebarRoot(App().startupFolders[0], true);
    }
    if (!App().startupFiles.empty())
    {
        OpenFiles(App().startupFiles);
    }
    UpdateUi();
    return 0;
}

LRESULT CMainFrame::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    docs_.Shutdown();
    if (uiFont_) { ::DeleteObject(uiFont_); uiFont_ = nullptr; }
    App().mainHwnd = nullptr;
    ::PostQuitMessage(0);
    return 0;
}

LRESULT CMainFrame::OnClose(UINT, WPARAM, LPARAM, BOOL&)
{
    if (!allowClose_)
    {
        const auto& sessions = docs_.Sessions();
        for (size_t i = 0; i < sessions.size(); ++i)
        {
            DocumentSession* s = sessions[i].get();
            if (!s->isModified) continue;
            std::wstring msg = loc::Format(L"message.saveChanges", { s->DisplayName() });
            int choice = ::MessageBoxW(m_hWnd, msg.c_str(), loc::T(L"error.title").c_str(),
                MB_YESNOCANCEL | MB_ICONQUESTION);
            if (choice == IDCANCEL || choice == 0) return 0;
            if (choice == IDYES)
            {
                if (!SaveDocument(s, false)) return 0;
            }
        }
        App().prefs.Save();
        allowClose_ = true;
    }
    DestroyWindow();
    return 0;
}

LRESULT CMainFrame::OnSize(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    if (wParam != SIZE_MINIMIZED)
    {
        LayoutChildren();
    }
    return 0;
}

LRESULT CMainFrame::OnEraseBkgnd(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    HDC hdc = (HDC)wParam;
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    ui::FillRectColor(hdc, rc, theme::Palette().bg);
    return 1;
}

LRESULT CMainFrame::OnPaint(UINT, WPARAM, LPARAM, BOOL&)
{
    PAINTSTRUCT ps;
    HDC hdc = ::BeginPaint(m_hWnd, &ps);
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    ui::FillRectColor(hdc, rc, theme::Palette().bg);
    ::EndPaint(m_hWnd, &ps);
    return 0;
}

LRESULT CMainFrame::OnSetFocus(UINT, WPARAM, LPARAM, BOOL&)
{
    if (ActiveSession())
    {
        FocusEditor();
    }
    return 0;
}

LRESULT CMainFrame::OnActivate(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    if (LOWORD(wParam) != WA_INACTIVE && ActiveSession())
    {
        FocusEditor();
    }
    return 0;
}

LRESULT CMainFrame::OnGetMinMaxInfo(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    auto* mmi = (MINMAXINFO*)lParam;
    mmi->ptMinTrackSize.x = theme::Scale(520, dpi_);
    mmi->ptMinTrackSize.y = theme::Scale(360, dpi_);
    return 0;
}

LRESULT CMainFrame::OnDpiChanged(UINT, WPARAM wParam, LPARAM lParam, BOOL&)
{
    dpi_ = (UINT)(wParam >> 16);
    if (dpi_ < 48 || dpi_ > 960) dpi_ = theme::DpiOf(m_hWnd);
    auto* suggested = (RECT*)lParam;
    if (suggested)
    {
        ::SetWindowPos(m_hWnd, nullptr, suggested->left, suggested->top,
            suggested->right - suggested->left, suggested->bottom - suggested->top,
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
    RecreateUiFont();
    tabBar_.RecreateFonts();
    sidebar_.UpdateFont();
    statusBar_.UpdateFont();
    LayoutChildren();
    return 0;
}

void CMainFrame::RecreateUiFont()
{
    if (uiFont_) { ::DeleteObject(uiFont_); uiFont_ = nullptr; }
    std::wstring family = App().prefs.uiFontFamily.empty() ? L"Segoe UI" : App().prefs.uiFontFamily;
    uiFont_ = ui::CreateFontPx(family, 13, dpi_);
}

void CMainFrame::ApplyWindowTheme()
{
    theme::ApplyWindowDark(m_hWnd, theme::IsDark());
    Invalidate(FALSE);
}

void CMainFrame::LayoutChildren()
{
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    int width = rc.right - rc.left;
    int height = rc.bottom - rc.top;
    if (width <= 0 || height <= 0) return;
    int top = 0;
    int toolbarH = theme::Scale(36, dpi_);
    if (App().toolbarVisible)
    {
        ::SetWindowPos(toolbar_.m_hWnd, nullptr, 0, 0, width, toolbarH, SWP_NOZORDER | SWP_NOACTIVATE);
        ::ShowWindow(toolbar_.m_hWnd, SW_SHOW);
        top += toolbarH;
    }
    else
    {
        ::ShowWindow(toolbar_.m_hWnd, SW_HIDE);
    }
    int tabH = theme::Scale(32, dpi_);
    ::SetWindowPos(tabBar_.m_hWnd, nullptr, 0, top, width, tabH, SWP_NOZORDER | SWP_NOACTIVATE);
    top += tabH;
    int statusH = theme::Scale(24, dpi_);
    int bottom = height - statusH;
    int sidebarW = theme::Scale(252, dpi_);
    int contentLeft = 0;
    if (App().sidebarVisible)
    {
        int sideH = std::max(0, bottom - top);
        ::SetWindowPos(sidebar_.m_hWnd, nullptr, 0, top, sidebarW, sideH, SWP_NOZORDER | SWP_NOACTIVATE);
        ::ShowWindow(sidebar_.m_hWnd, SW_SHOW);
        contentLeft = sidebarW;
    }
    else
    {
        ::ShowWindow(sidebar_.m_hWnd, SW_HIDE);
    }
    ::SetWindowPos(statusBar_.m_hWnd, nullptr, 0, bottom, width, statusH, SWP_NOZORDER | SWP_NOACTIVATE);
    editorRect_ = { contentLeft, top, width, bottom };
    ShowActiveEditor();
    Invalidate(FALSE);
}

void CMainFrame::ShowActiveEditor()
{
    DocumentSession* active = docs_.Active();
    RECT er = editorRect_;
    int w = std::max(1, (int)(er.right - er.left));
    int h = std::max(1, (int)(er.bottom - er.top));
    for (auto& handle : docs_.Sessions())
    {
        DocumentSession* s = handle.get();
        if (!s->hwnd) continue;
        ::DragAcceptFiles(s->hwnd, TRUE);
        if (s == active)
        {
            ::SetWindowPos(s->hwnd, HWND_TOP, er.left, er.top, w, h, SWP_NOACTIVATE);
            ::ShowWindow(s->hwnd, SW_SHOW);
        }
        else
        {
            ::ShowWindow(s->hwnd, SW_HIDE);
        }
    }
}

void CMainFrame::FocusEditor()
{
    DocumentSession* s = docs_.Active();
    if (s && s->hwnd)
    {
        ::SetFocus(s->hwnd);
    }
}

void CMainFrame::UpdateTabs()
{
    std::vector<TabBarItem> items;
    items.reserve(docs_.Sessions().size());
    for (const auto& s : docs_.Sessions())
    {
        TabBarItem item;
        item.id = s->id;
        item.title = s->DisplayName();
        item.modified = s->isModified;
        items.push_back(item);
    }
    tabBar_.SetTabs(items, docs_.ActiveIndex());
}

void CMainFrame::UpdateTitleAndStatus()
{
    statusBar_.SetStatus(docs_.Status);
    if (!docs_.Status.title.empty())
    {
        ::SetWindowTextW(m_hWnd, docs_.Status.title.c_str());
    }
}

void CMainFrame::UpdateUi()
{
    DocumentSession* active = docs_.Active();
    if (active != shownSession_)
    {
        shownSession_ = active;
        ShowActiveEditor();
    }
    UpdateTabs();
    UpdateTitleAndStatus();
    if (active != lastMenuSession_)
    {
        lastMenuSession_ = active;
        RebuildMenu();
    }
}

void CMainFrame::RebuildMenu()
{
    DocumentSession* active = ActiveSession();
    auto sep = [](HMENU m) { ::AppendMenuW(m, MF_SEPARATOR, 0, nullptr); };
    auto addLoc = [](HMENU m, UINT id, const wchar_t* key, UINT flags = MF_STRING) {
        std::wstring raw = loc::T(key);
        size_t tab = raw.find(L'\t');
        std::wstring text = raw, gesture;
        if (tab != std::wstring::npos)
        {
            text = raw.substr(0, tab);
            gesture = raw.substr(tab + 1);
        }
        if (!gesture.empty()) text += L"\t" + gesture;
        ::AppendMenuW(m, flags, id, text.c_str());
    };
    auto addLocCheck = [&](HMENU m, UINT id, const wchar_t* key, bool checked) {
        addLoc(m, id, key, MF_STRING | (checked ? MF_CHECKED : MF_UNCHECKED));
    };
    auto checkFlag = [](bool on) -> UINT { return MF_STRING | (on ? MF_CHECKED : MF_UNCHECKED); };

    HMENU mainMenu = ::CreateMenu();

    // File
    HMENU fileMenu = ::CreatePopupMenu();
    addLoc(fileMenu, IDM_FILE_NEW, L"menu.file.newTab");
    addLoc(fileMenu, IDM_FILE_OPEN, L"menu.file.open");
    addLoc(fileMenu, IDM_FILE_OPEN_FOLDER, L"menu.file.openFolder");
    addLoc(fileMenu, IDM_FILE_SAVE, L"menu.file.save");
    addLoc(fileMenu, IDM_FILE_SAVE_AS, L"menu.file.saveAs");
    addLoc(fileMenu, IDM_FILE_REVERT, L"menu.file.revert");
    sep(fileMenu);
    HMENU recentMenu = ::CreatePopupMenu();
    const auto& recent = App().prefs.recentFiles;
    if (recent.empty())
    {
        addLoc(recentMenu, 0, L"menu.file.recentEmpty", MF_STRING | MF_GRAYED);
    }
    else
    {
        int maxItems = std::min<int>((int)recent.size(), 10);
        for (int i = 0; i < maxItems; ++i)
        {
            ::AppendMenuW(recentMenu, MF_STRING, IDM_FILE_RECENT_FIRST + i, recent[i].c_str());
        }
    }
    std::wstring recentTitle = loc::T(L"menu.file.recent");
    ::AppendMenuW(fileMenu, MF_POPUP, (UINT_PTR)recentMenu, recentTitle.c_str());
    sep(fileMenu);
    addLoc(fileMenu, IDM_FILE_CLOSE_TAB, L"menu.file.closeTab");
    addLoc(fileMenu, IDM_FILE_EXIT, L"menu.file.exit");
    std::wstring fileTitle = loc::T(L"menu.file");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)fileMenu, fileTitle.c_str());

    // Edit
    HMENU editMenu = ::CreatePopupMenu();
    addLoc(editMenu, IDM_EDIT_UNDO, L"menu.edit.undo");
    addLoc(editMenu, IDM_EDIT_REDO, L"menu.edit.redo");
    sep(editMenu);
    addLoc(editMenu, IDM_EDIT_CUT, L"menu.edit.cut");
    addLoc(editMenu, IDM_EDIT_COPY, L"menu.edit.copy");
    addLoc(editMenu, IDM_EDIT_PASTE, L"menu.edit.paste");
    addLoc(editMenu, IDM_EDIT_SELECT_ALL, L"menu.edit.selectAll");
    sep(editMenu);
    addLoc(editMenu, IDM_EDIT_DUPLICATE_LINE, L"menu.edit.duplicateLine");
    addLoc(editMenu, IDM_EDIT_DELETE_LINE, L"menu.edit.deleteLine");
    addLoc(editMenu, IDM_EDIT_MOVE_LINE_UP, L"menu.edit.moveLineUp");
    addLoc(editMenu, IDM_EDIT_MOVE_LINE_DOWN, L"menu.edit.moveLineDown");
    addLoc(editMenu, IDM_EDIT_JOIN_LINES, L"menu.edit.joinLines");
    addLoc(editMenu, IDM_EDIT_TRANSPOSE_LINES, L"menu.edit.transposeLines");
    sep(editMenu);
    addLoc(editMenu, IDM_EDIT_TRIM_TRAILING, L"menu.edit.trimTrailing");
    addLoc(editMenu, IDM_EDIT_REMOVE_BLANK, L"menu.edit.removeBlankLines");
    addLoc(editMenu, IDM_EDIT_MERGE_BLANK, L"menu.edit.mergeBlankLines");
    addLoc(editMenu, IDM_EDIT_SORT_ASC, L"menu.edit.sortAsc");
    addLoc(editMenu, IDM_EDIT_SORT_DESC, L"menu.edit.sortDesc");
    sep(editMenu);
    addLoc(editMenu, IDM_EDIT_UPPER, L"menu.edit.upperCase");
    addLoc(editMenu, IDM_EDIT_LOWER, L"menu.edit.lowerCase");
    addLoc(editMenu, IDM_EDIT_INVERT, L"menu.edit.invertCase");
    addLoc(editMenu, IDM_EDIT_TITLE, L"menu.edit.titleCase");
    addLoc(editMenu, IDM_EDIT_SENTENCE, L"menu.edit.sentenceCase");
    sep(editMenu);
    addLoc(editMenu, IDM_EDIT_INSERT_DATETIME, L"menu.edit.insertDateTime");
    addLoc(editMenu, IDM_EDIT_INSERT_SHORTDATE, L"menu.edit.insertShortDate");
    addLoc(editMenu, IDM_EDIT_INSERT_UTC, L"menu.edit.insertUtcDateTime");
    addLoc(editMenu, IDM_EDIT_INSERT_UNIX, L"menu.edit.insertUnixTimestamp");
    addLoc(editMenu, IDM_EDIT_INSERT_GUID, L"menu.edit.insertGuid");
    std::wstring editTitle = loc::T(L"menu.edit");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)editMenu, editTitle.c_str());

    // Search
    HMENU searchMenu = ::CreatePopupMenu();
    addLoc(searchMenu, IDM_SEARCH_FIND, L"menu.search.find");
    addLoc(searchMenu, IDM_SEARCH_REPLACE, L"menu.search.replace");
    addLoc(searchMenu, IDM_SEARCH_GOTO, L"menu.search.goToLine");
    std::wstring searchTitle = loc::T(L"menu.search");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)searchMenu, searchTitle.c_str());

    // View
    HMENU viewMenu = ::CreatePopupMenu();
    addLocCheck(viewMenu, IDM_VIEW_WRAP, L"menu.view.wordWrap", active && active->wrapMode == WrapMode::Word);
    addLocCheck(viewMenu, IDM_VIEW_LINE_NUMBERS, L"menu.view.lineNumbers", active ? active->showLineNumbers : true);
    addLocCheck(viewMenu, IDM_VIEW_INDENT_GUIDES, L"menu.view.indentGuides", active ? active->showIndentGuides : true);
    addLocCheck(viewMenu, IDM_VIEW_TOOLBAR, L"menu.view.showToolbar", App().toolbarVisible);
    addLocCheck(viewMenu, IDM_VIEW_SIDEBAR, L"menu.view.showSidebar", App().sidebarVisible);
    sep(viewMenu);
    addLoc(viewMenu, IDM_VIEW_ZOOM_IN, L"menu.view.zoomIn");
    addLoc(viewMenu, IDM_VIEW_ZOOM_OUT, L"menu.view.zoomOut");
    addLoc(viewMenu, IDM_VIEW_ZOOM_RESET, L"menu.view.resetZoom");
    sep(viewMenu);
    addLocCheck(viewMenu, IDM_VIEW_DARK, L"menu.view.darkMode", theme::IsDark());
    sep(viewMenu);
    addLoc(viewMenu, IDM_VIEW_SETTINGS, L"menu.view.settings");
    HMENU langMenu = ::CreatePopupMenu();
    addLocCheck(langMenu, IDM_VIEW_LANG_ZH, L"menu.view.languageZh", loc::IsZh());
    addLocCheck(langMenu, IDM_VIEW_LANG_EN, L"menu.view.languageEn", loc::CurrentLanguage() == loc::Lang::EnUs);
    std::wstring uiLangTitle = loc::T(L"menu.view.uiLanguage");
    ::AppendMenuW(viewMenu, MF_POPUP, (UINT_PTR)langMenu, uiLangTitle.c_str());
    std::wstring viewTitle = loc::T(L"menu.view");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)viewMenu, viewTitle.c_str());

    // Encoding
    HMENU encMenu = ::CreatePopupMenu();
    TextEncodingKind enc = active ? active->encoding : TextEncodingKind::Utf8;
    addLocCheck(encMenu, IDM_ENC_ANSI, L"menu.encoding.ansi", enc == TextEncodingKind::Ansi);
    addLocCheck(encMenu, IDM_ENC_UTF8, L"menu.encoding.utf8", enc == TextEncodingKind::Utf8);
    addLocCheck(encMenu, IDM_ENC_UTF8BOM, L"menu.encoding.utf8Bom", enc == TextEncodingKind::Utf8Bom);
    addLocCheck(encMenu, IDM_ENC_UTF16LE, L"menu.encoding.utf16Le", enc == TextEncodingKind::Utf16Le);
    addLocCheck(encMenu, IDM_ENC_UTF16BE, L"menu.encoding.utf16Be", enc == TextEncodingKind::Utf16Be);
    addLocCheck(encMenu, IDM_ENC_OEM, L"menu.encoding.oem", enc == TextEncodingKind::Oem);
    std::wstring encTitle = loc::T(L"menu.encoding");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)encMenu, encTitle.c_str());

    // Line endings
    HMENU eolMenu = ::CreatePopupMenu();
    LineEnding eol = active ? active->lineEnding : LineEnding::CrLf;
    addLocCheck(eolMenu, IDM_EOL_CRLF, L"menu.eol.crlf", eol == LineEnding::CrLf);
    addLocCheck(eolMenu, IDM_EOL_LF, L"menu.eol.lf", eol == LineEnding::Lf);
    addLocCheck(eolMenu, IDM_EOL_CR, L"menu.eol.cr", eol == LineEnding::Cr);
    std::wstring eolTitle = loc::T(L"menu.lineEndings");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)eolMenu, eolTitle.c_str());

    // Syntax
    HMENU syntaxMenu = ::CreatePopupMenu();
    addLocCheck(syntaxMenu, IDM_SYNTAX_FIRST, L"lang.plainText", active && active->language.id.empty());
    const auto& languages = langmap::All();
    for (size_t i = 0; i < languages.size(); ++i)
    {
        std::wstring name = loc::LanguageDisplayName(languages[i]);
        bool checked = active && util::IEquals(active->language.id, languages[i].id);
        ::AppendMenuW(syntaxMenu, checkFlag(checked), IDM_SYNTAX_FIRST + 1 + (UINT)i, name.c_str());
    }
    std::wstring syntaxTitle = loc::T(L"menu.syntax");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)syntaxMenu, syntaxTitle.c_str());

    // Help
    HMENU helpMenu = ::CreatePopupMenu();
    addLoc(helpMenu, IDM_HELP_ABOUT, L"menu.help.about");
    std::wstring helpTitle = loc::T(L"menu.help");
    ::AppendMenuW(mainMenu, MF_POPUP, (UINT_PTR)helpMenu, helpTitle.c_str());

    ::SetMenu(m_hWnd, mainMenu);
    if (menu_) ::DestroyMenu(menu_);
    menu_ = mainMenu;
    ::DrawMenuBar(m_hWnd);
}

void CMainFrame::NewTab()
{
    docs_.NewDocument();
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::OpenFileDialog()
{
    auto files = PickFiles(m_hWnd, CleanMenuTitle(loc::T(L"menu.file.open")), true);
    if (!files.empty()) OpenFiles(files);
}

void CMainFrame::OpenFolderDialog()
{
    std::wstring folder = PickFolder(m_hWnd, CleanMenuTitle(loc::T(L"menu.file.openFolder")));
    if (!folder.empty()) SetSidebarRoot(folder, true);
}

void CMainFrame::OpenFiles(const std::vector<std::wstring>& paths)
{
    std::wstring folderToOpen;
    std::vector<std::wstring> filePaths;
    for (const auto& p : paths)
    {
        if (util::Trim(p).empty()) continue;
        if (util::DirectoryExists(p))
        {
            if (folderToOpen.empty()) folderToOpen = p;
        }
        else
        {
            filePaths.push_back(p);
        }
    }
    if (!folderToOpen.empty()) SetSidebarRoot(folderToOpen, true);

    std::vector<std::wstring> errors;
    if (!filePaths.empty())
    {
        errors = docs_.OpenFiles(filePaths);
    }
    if (App().sidebarRoot.empty())
    {
        std::wstring candidate = !filePaths.empty() ? filePaths[0]
            : (ActiveSession() && !ActiveSession()->filePath.empty() ? ActiveSession()->filePath : L"");
        if (!candidate.empty())
        {
            std::wstring dir = util::DirName(util::FullPath(candidate));
            if (!dir.empty() && util::DirectoryExists(dir))
            {
                App().sidebarRoot = dir;
                sidebar_.SetRoot(dir);
            }
        }
    }
    RebuildMenu();
    FocusEditor();
    if (!errors.empty())
    {
        ShowError(util::Join(errors, L"\n"));
    }
}

void CMainFrame::SetSidebarRoot(const std::wstring& path, bool persist)
{
    std::wstring full = util::FullPath(path);
    if (!util::DirectoryExists(full)) return;
    sidebar_.SetRoot(full);
    App().sidebarRoot = full;
    if (!App().sidebarVisible)
    {
        App().sidebarVisible = true;
        App().prefs.showSidebar = true;
        LayoutChildren();
    }
    if (persist)
    {
        App().prefs.sidebarRoot = full;
        App().prefs.showSidebar = App().sidebarVisible;
        App().prefs.Save();
    }
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::ToggleSidebar()
{
    App().sidebarVisible = !App().sidebarVisible;
    App().prefs.showSidebar = App().sidebarVisible;
    App().prefs.Save();
    LayoutChildren();
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::ToggleToolbar()
{
    App().toolbarVisible = !App().toolbarVisible;
    App().prefs.showToolbar = App().toolbarVisible;
    App().prefs.Save();
    LayoutChildren();
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::ToggleWrap()
{
    DocumentSession* s = ActiveSession();
    if (!s || !s->hwnd) return;
    s->wrapMode = (s->wrapMode == WrapMode::Word) ? WrapMode::Off : WrapMode::Word;
    App().prefs.wordWrap = (s->wrapMode == WrapMode::Word);
    docs_.ApplySessionOptions(s);
    docs_.UpdateStatus();
    docs_.NotifyViewChanged(s);
    App().prefs.Save();
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::ToggleLineNumbers()
{
    DocumentSession* s = ActiveSession();
    if (!s || !s->hwnd) return;
    s->showLineNumbers = !s->showLineNumbers;
    App().prefs.showLineNumbers = s->showLineNumbers;
    docs_.ApplySessionOptions(s);
    docs_.UpdateStatus();
    docs_.NotifyViewChanged(s);
    App().prefs.Save();
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::ToggleIndentGuides()
{
    DocumentSession* s = ActiveSession();
    if (!s || !s->hwnd) return;
    s->showIndentGuides = !s->showIndentGuides;
    App().prefs.showIndentGuides = s->showIndentGuides;
    docs_.ApplySessionOptions(s);
    App().prefs.Save();
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::ToggleTheme()
{
    bool dark = !theme::IsDark();
    theme::SetDark(dark);
    App().darkTheme = dark;
    App().prefs.darkTheme = dark;
    App().prefs.Save();
    ApplyWindowTheme();
    docs_.ApplyThemeToAll();
    sidebar_.UpdateTheme();
    statusBar_.UpdateTheme();
    tabBar_.Invalidate(FALSE);
    RebuildMenu();
    UpdateUi();
    FocusEditor();
}

void CMainFrame::HandleZoom(int delta)
{
    DocumentSession* s = ActiveSession();
    if (!s) return;
    float newSize = std::clamp(App().prefs.fontSize + (float)delta, 6.0f, 72.0f);
    if (std::abs(newSize - App().prefs.fontSize) < 0.01f) return;
    App().prefs.fontSize = newSize;
    docs_.ApplyOptionsToAll();
    docs_.UpdateStatus();
    docs_.NotifyViewChanged(s);
    App().prefs.Save();
    FocusEditor();
}

void CMainFrame::ResetZoom()
{
    App().prefs.fontSize = 14.0f;
    docs_.ApplyOptionsToAll();
    docs_.UpdateStatus();
    docs_.NotifyViewChanged(ActiveSession());
    App().prefs.Save();
    FocusEditor();
}

void CMainFrame::SetEncoding(TextEncodingKind encoding)
{
    DocumentSession* s = ActiveSession();
    if (!s) return;
    docs_.SetEncoding(s, encoding);
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::SetLineEnding(LineEnding eol)
{
    DocumentSession* s = ActiveSession();
    if (!s) return;
    docs_.SetLineEnding(s, eol);
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::SetLanguage(const LanguageInfo& language)
{
    DocumentSession* s = ActiveSession();
    if (!s) return;
    s->language = language;
    docs_.ApplyLanguage(s);
    docs_.NotifyViewChanged(s);
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::SaveActive(bool saveAs)
{
    DocumentSession* s = ActiveSession();
    if (s) SaveDocument(s, saveAs);
}

bool CMainFrame::SaveDocument(DocumentSession* session, bool saveAs)
{
    if (!session) return false;
    std::wstring path = session->filePath;
    if (saveAs || path.empty())
    {
        std::wstring suggested = !session->filePath.empty()
            ? util::FileName(session->filePath)
            : session->DisplayName() + L".txt";
        path = PickSaveFile(m_hWnd, CleanMenuTitle(loc::T(L"menu.file.saveAs")), suggested);
        if (path.empty()) return false;
    }
    try
    {
        docs_.SaveSession(session, path);
        RebuildMenu();
        UpdateUi();
        FocusEditor();
        return true;
    }
    catch (const util::AppError& ex)
    {
        ShowError(ex.message);
        return false;
    }
    catch (const std::exception& ex)
    {
        ShowError(util::Utf8ToWide(ex.what()));
        return false;
    }
}

void CMainFrame::CloseDocument(DocumentSession* session)
{
    if (!session) return;
    if (session->isModified)
    {
        std::wstring msg = loc::Format(L"message.saveChanges", { session->DisplayName() });
        int choice = ::MessageBoxW(m_hWnd, msg.c_str(), loc::T(L"error.title").c_str(),
            MB_YESNOCANCEL | MB_ICONQUESTION);
        if (choice == IDCANCEL || choice == 0) return;
        if (choice == IDYES)
        {
            if (!SaveDocument(session, false)) return;
        }
    }
    docs_.CloseSession(session);
    RebuildMenu();
    UpdateUi();
    FocusEditor();
}

void CMainFrame::CloseActiveTab()
{
    if (ActiveSession()) CloseDocument(ActiveSession());
}

void CMainFrame::CloseDocumentById(int id)
{
    for (auto& s : docs_.Sessions())
    {
        if (s->id == id)
        {
            CloseDocument(s.get());
            return;
        }
    }
}

void CMainFrame::SelectDocumentById(int id)
{
    for (auto& s : docs_.Sessions())
    {
        if (s->id == id)
        {
            docs_.Activate(s.get());
            RebuildMenu();
            FocusEditor();
            return;
        }
    }
}

void CMainFrame::RevertActive()
{
    DocumentSession* s = ActiveSession();
    if (!s || s->filePath.empty()) return;
    if (s->isModified)
    {
        std::wstring msg = loc::Format(L"message.revert", { s->DisplayName() });
        int r = ::MessageBoxW(m_hWnd, msg.c_str(), loc::T(L"error.title").c_str(), MB_YESNO | MB_ICONQUESTION);
        if (r != IDYES) return;
    }
    try
    {
        docs_.ReloadSession(s);
        RebuildMenu();
        UpdateUi();
        FocusEditor();
    }
    catch (const util::AppError& ex)
    {
        ShowError(ex.message);
    }
}

void CMainFrame::SendEditorMessage(UINT msg)
{
    DocumentSession* s = ActiveSession();
    if (!s || !s->hwnd) return;
    s->BindSci();
    if (msg == WM_CUT) SciCall_Cut(false);
    else if (msg == WM_COPY) SciCall_Copy(false);
    else if (msg == WM_PASTE) SciCall_Paste(false);
    else ::SendMessageW(s->hwnd, msg, 0, 0);
    FocusEditor();
}

void CMainFrame::EditCommand(const std::function<void(HWND)>& fn)
{
    DocumentSession* s = ActiveSession();
    if (!s || !s->hwnd) return;
    fn(s->hwnd);
    docs_.UpdateStatus();
    docs_.NotifyViewChanged(s);
    RebuildMenu();
    FocusEditor();
}

void CMainFrame::ShowError(const std::wstring& message)
{
    if (message.empty()) return;
    ::MessageBoxW(m_hWnd, message.c_str(), loc::T(L"error.title").c_str(), MB_OK | MB_ICONERROR);
}

void CMainFrame::ShowInfo(const std::wstring& message)
{
    ::MessageBoxW(m_hWnd, message.c_str(), loc::T(L"error.title").c_str(), MB_OK | MB_ICONINFORMATION);
}

void CMainFrame::ShowSettingsDialog()
{
    CSettingsDialog dlg;
    dlg.onApply = [this](const SettingsResult& result) { ApplySettings(result); };
    dlg.DoModal(m_hWnd);
    FocusEditor();
}

void CMainFrame::ShowAboutDialog()
{
    CAboutDialog dlg;
    dlg.DoModal(m_hWnd);
    FocusEditor();
}

LRESULT CMainFrame::OnNotify(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    docs_.HandleEditorNotify(lParam);
    return 0;
}

LRESULT CMainFrame::OnCopyData(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    auto* cds = (COPYDATASTRUCT*)lParam;
    if (cds == nullptr || cds->dwData != singleinstance::kCopyDataOpenFiles ||
        cds->lpData == nullptr || cds->cbData < sizeof(wchar_t))
    {
        return FALSE;
    }
    size_t chars = cds->cbData / sizeof(wchar_t);
    std::wstring payload((const wchar_t*)cds->lpData, chars);
    while (!payload.empty() && payload.back() == L'\0') payload.pop_back();
    std::vector<std::wstring> files;
    for (const auto& part : util::Split(payload, L'\n', true))
    {
        std::wstring path = util::Trim(part);
        if (path.empty()) continue;
        if (util::DirectoryExists(path))
        {
            SetSidebarRoot(path, true);
        }
        else
        {
            files.push_back(path);
        }
    }
    if (!files.empty()) OpenFiles(files);
    if (::IsIconic(m_hWnd)) ::ShowWindow(m_hWnd, SW_RESTORE);
    else ::ShowWindow(m_hWnd, SW_SHOW);
    ::SetForegroundWindow(m_hWnd);
    return TRUE;
}

static bool SciSelectionMatches(HWND sci, const std::wstring& findText, bool matchCase)
{
    InitScintillaHandle(sci);
    Sci_Position len = SciCall_GetSelTextLength();
    if (len <= 1) return false;
    std::string buf((size_t)len + 1, '\0');
    SciCall_GetSelText(buf.data());
    std::wstring selected = util::Utf8ToWide(buf.c_str());
    if (matchCase) return selected == findText;
    return util::IEquals(selected, findText);
}

static bool FindNextInSci(HWND sci, const std::wstring& findText, bool matchCase)
{
    if (sci == nullptr || findText.empty()) return false;
    InitScintillaHandle(sci);
    std::wstring text = textcmd::GetText(sci);
    if (text.empty()) return false;
    std::wstring hay = matchCase ? text : util::ToLower(text);
    std::wstring needle = matchCase ? findText : util::ToLower(findText);
    if (needle.empty()) return false;
    std::string utf8 = util::WideToUtf8(text);
    Sci_Position selEnd = SciCall_GetSelectionEnd();
    if (selEnd < 0) selEnd = 0;
    if (selEnd > (Sci_Position)utf8.size()) selEnd = (Sci_Position)utf8.size();
    size_t startWide = util::Utf8ToWide(utf8.substr(0, (size_t)selEnd)).size();
    size_t found = hay.find(needle, startWide);
    if (found == std::wstring::npos && startWide > 0) found = hay.find(needle, 0);
    if (found == std::wstring::npos) return false;
    Sci_Position startByte = (Sci_Position)util::WideToUtf8(text.substr(0, found)).size();
    Sci_Position endByte = (Sci_Position)util::WideToUtf8(text.substr(0, found + needle.size())).size();
    SciCall_SetSel(startByte, endByte);
    SciCall_ScrollCaret();
    return true;
}

static bool ReplaceCurrentInSci(HWND sci, const std::wstring& findText, const std::wstring& replaceText, bool matchCase)
{
    if (sci == nullptr || findText.empty()) return false;
    InitScintillaHandle(sci);
    if (!SciSelectionMatches(sci, findText, matchCase)) return false;
    std::string utf8 = util::WideToUtf8(textfile::NormalizeToLf(replaceText));
    SciCall_ReplaceSel(utf8.c_str());
    return true;
}

static int ReplaceAllInSci(HWND sci, const std::wstring& findText, const std::wstring& replaceText, bool matchCase)
{
    if (sci == nullptr || findText.empty()) return 0;
    InitScintillaHandle(sci);
    std::wstring text = textcmd::GetText(sci);
    std::wstring hay = matchCase ? text : util::ToLower(text);
    std::wstring needle = matchCase ? findText : util::ToLower(findText);
    std::wstring replacement = textfile::NormalizeToLf(replaceText);
    std::wstring result;
    result.reserve(text.size());
    size_t pos = 0;
    size_t searchPos = 0;
    int count = 0;
    while (true)
    {
        size_t found = hay.find(needle, searchPos);
        if (found == std::wstring::npos) break;
        result.append(text, pos, found - pos);
        result += replacement;
        pos = found + needle.size();
        searchPos = pos;
        ++count;
    }
    if (count == 0) return 0;
    result.append(text, pos, std::wstring::npos);
    size_t prefix = 0, oldEnd = text.size(), newEnd = result.size();
    while (prefix < oldEnd && prefix < newEnd && text[prefix] == result[prefix]) ++prefix;
    while (oldEnd > prefix && newEnd > prefix && text[oldEnd - 1] == result[newEnd - 1]) { --oldEnd; --newEnd; }
    Sci_Position startByte = (Sci_Position)util::WideToUtf8(text.substr(0, prefix)).size();
    Sci_Position endByte = (Sci_Position)util::WideToUtf8(text.substr(0, oldEnd)).size();
    std::string middle = util::WideToUtf8(result.substr(prefix, newEnd - prefix));
    SciCall_BeginUndoAction();
    SciCall_SetTargetRange(startByte, endByte);
    SciCall_ReplaceTarget((Sci_Position)middle.size(), middle.c_str());
    SciCall_EndUndoAction();
    return count;
}

void CMainFrame::ShowFindDialog(bool replace)
{
    DocumentSession* s = ActiveSession();
    if (!s || !s->hwnd) return;
    static std::wstring lastFind;
    static std::wstring lastReplace;
    s->BindSci();
    std::wstring initialFind;
    Sci_Position selLen = SciCall_GetSelTextLength();
    if (selLen > 1)
    {
        std::string buf((size_t)selLen + 1, '\0');
        SciCall_GetSelText(buf.data());
        std::wstring sel = util::Utf8ToWide(buf.c_str());
        if (sel.find(L'\n') == std::wstring::npos && sel.find(L'\r') == std::wstring::npos) initialFind = sel;
    }
    CFindDialog dlg;
    dlg.withReplace = replace;
    dlg.initialFind = initialFind.empty() ? lastFind : initialFind;
    dlg.initialReplace = lastReplace;
    dlg.onAction = [this](const std::wstring& find, const std::wstring& rep, bool matchCase, CFindDialog::Action action)
    {
        lastFind = find;
        lastReplace = rep;
        DocumentSession* cur = ActiveSession();
        if (!cur || !cur->hwnd) return;
        cur->BindSci();
        if (action == CFindDialog::Action::FindNext)
        {
            FindNextInSci(cur->hwnd, find, matchCase);
        }
        else if (action == CFindDialog::Action::Replace)
        {
            ReplaceCurrentInSci(cur->hwnd, find, rep, matchCase);
            FindNextInSci(cur->hwnd, find, matchCase);
        }
        else
        {
            ReplaceAllInSci(cur->hwnd, find, rep, matchCase);
        }
        docs_.UpdateStatus();
        docs_.NotifyViewChanged(cur);
    };
    dlg.DoModal(m_hWnd);
    FocusEditor();
}

void CMainFrame::ShowGoToLineDialog()
{
    DocumentSession* s = ActiveSession();
    if (!s || !s->hwnd) return;
    int maxLine = std::max(1, s->LineCount());
    textcmd::CaretPos caret = textcmd::PrimaryCaret(s->hwnd);
    CGoToLineDialog dlg;
    dlg.maxLine = maxLine;
    dlg.currentLine = caret.line + 1;
    dlg.currentColumn = caret.col + 1;
    int targetLine = 1, targetCol = 1;
    dlg.onGo = [&](int line, int col) { targetLine = line; targetCol = col; };
    if (dlg.DoModal(m_hWnd) == IDOK)
    {
        DocumentSession* cur = ActiveSession();
        if (cur && cur->hwnd)
        {
            textcmd::GoToLine(cur->hwnd, targetLine, targetCol);
            FocusEditor();
        }
    }
}

void CMainFrame::ApplySettings(const SettingsResult& result)
{
    EditorPreferences& prefs = App().prefs;
    prefs.uiFontFamily = result.uiFontFamily;
    prefs.fontFamily = result.editorFontFamily;
    prefs.fontSize = result.fontSize;
    prefs.tabSize = result.tabSize;
    prefs.insertSpaces = result.insertSpaces;
    prefs.wordWrap = result.wordWrap;
    prefs.showLineNumbers = result.showLineNumbers;
    prefs.showIndentGuides = result.showIndentGuides;
    prefs.showToolbar = result.showToolbar;
    prefs.darkTheme = result.darkTheme;
    prefs.singleInstance = result.singleInstance;
    prefs.language = loc::NormalizeCode(result.language);

    App().toolbarVisible = result.showToolbar;
    theme::SetDark(result.darkTheme);
    App().darkTheme = result.darkTheme;
    loc::SetLanguage(result.language);

    RecreateUiFont();
    tabBar_.RecreateFonts();
    sidebar_.UpdateFont();
    statusBar_.UpdateFont();
    toolbar_.RefreshTooltips();

    docs_.ApplySettingsChanged();
    sidebar_.UpdateTheme();
    statusBar_.UpdateTheme();
    ApplyWindowTheme();
    LayoutChildren();
    RebuildMenu();
    UpdateUi();
    prefs.Save();
    FocusEditor();
}

void CMainFrame::SetUiLanguage(const std::wstring& code)
{
    loc::SetLanguage(code);
    App().prefs.language = loc::Code();
    App().prefs.Save();
    toolbar_.RefreshTooltips();
    tabBar_.RefreshLanguage();
    sidebar_.UpdateFont();
    statusBar_.UpdateFont();
    docs_.UpdateStatus();
    docs_.NotifyViewChanged(ActiveSession());
    RebuildMenu();
    UpdateUi();
    FocusEditor();
}

void CMainFrame::HandleDroppedFiles(HDROP drop)
{
    std::vector<std::wstring> paths;
    UINT count = ::DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
    for (UINT i = 0; i < count; ++i)
    {
        UINT len = ::DragQueryFileW(drop, i, nullptr, 0);
        if (len == 0) continue;
        std::wstring buf((size_t)len + 1, L'\0');
        UINT got = ::DragQueryFileW(drop, i, buf.data(), len + 1);
        buf.resize(got);
        paths.push_back(buf);
    }
    ::DragFinish(drop);
    if (!paths.empty()) OpenFiles(paths);
}

void CMainFrame::RequestExit()
{
    ::SendMessageW(m_hWnd, WM_CLOSE, 0, 0);
}

bool CMainFrame::HandleShortcut(uint32_t vk, bool ctrl, bool shift, bool alt)
{
    if (alt && !ctrl && vk == VK_F4)
    {
        RequestExit();
        return true;
    }
    if (ctrl && !alt)
    {
        switch (vk)
        {
        case 'N':
        case 'T':
            NewTab();
            return true;
        case 'W':
            if (shift) { ToggleWrap(); return true; }
            CloseActiveTab();
            return true;
        case 'O':
            if (shift) OpenFolderDialog(); else OpenFileDialog();
            return true;
        case 'S':
            SaveActive(shift);
            return true;
        case 'G':
            if (shift) ToggleIndentGuides(); else ShowGoToLineDialog();
            return true;
        case 'A':
            if (::GetFocus() != (ActiveSession() ? ActiveSession()->hwnd : nullptr))
            {
                if (ActiveSession())
                {
                    textcmd::SelectAll(ActiveSession()->hwnd);
                    FocusEditor();
                    return true;
                }
            }
            return false;
        case 'F':
        case 'H':
            ShowFindDialog(vk == 'H');
            return true;
        case 'D':
            if (shift) EditCommand(textcmd::DeleteLine); else EditCommand(textcmd::DuplicateLine);
            return true;
        case 'U':
            EditCommand([shift](HWND sci) { textcmd::ConvertCase(sci, shift ? textcmd::CaseStyle::Upper : textcmd::CaseStyle::Lower); });
            return true;
        case 'J':
            EditCommand(textcmd::JoinLines);
            return true;
        case VK_F5:
            EditCommand([](HWND sci) { textcmd::InsertDateTime(sci, textcmd::DateTimeKind::LongDate); });
            return true;
        case VK_TAB:
            docs_.CycleActive(shift ? -1 : 1);
            RebuildMenu();
            FocusEditor();
            return true;
        case VK_PRIOR:
            docs_.CycleActive(-1);
            RebuildMenu();
            FocusEditor();
            return true;
        case VK_NEXT:
            docs_.CycleActive(1);
            RebuildMenu();
            FocusEditor();
            return true;
        case VK_ADD:
        case VK_OEM_PLUS:
            HandleZoom(1);
            return true;
        case VK_SUBTRACT:
        case VK_OEM_MINUS:
            HandleZoom(-1);
            return true;
        case '0':
            ResetZoom();
            return true;
        case VK_F11:
            ToggleToolbar();
            return true;
        case VK_F12:
            ShowSettingsDialog();
            return true;
        case 'M':
        case 'P':
            return true;
        default:
            break;
        }
        if (shift)
        {
            switch (vk)
            {
            case 'N': ToggleLineNumbers(); return true;
            case 'G': ToggleIndentGuides(); return true;
            case 'W': ToggleWrap(); return true;
            case 'B': ToggleSidebar(); return true;
            default: break;
            }
        }
    }
    if (ctrl && alt && !shift)
    {
        if (vk == 'U')
        {
            EditCommand([](HWND sci) { textcmd::ConvertCase(sci, textcmd::CaseStyle::Invert); });
            return true;
        }
    }
    if (!ctrl && alt)
    {
        switch (vk)
        {
        case VK_UP: EditCommand([](HWND sci) { textcmd::MoveLine(sci, -1); }); return true;
        case VK_DOWN: EditCommand([](HWND sci) { textcmd::MoveLine(sci, 1); }); return true;
        case 'T': EditCommand(textcmd::TrimTrailingBlanks); return true;
        case 'R': EditCommand(textcmd::RemoveBlankLines); return true;
        case 'B': EditCommand(textcmd::MergeBlankLines); return true;
        case 'O': EditCommand([](HWND sci) { textcmd::SortLines(sci, false, true); }); return true;
        case 'S': EditCommand(textcmd::TransposeLines); return true;
        default: break;
        }
    }
    if (!ctrl && !alt)
    {
        switch (vk)
        {
        case VK_F5: RevertActive(); return true;
        case VK_F6: SaveActive(true); return true;
        default: break;
        }
    }
    return false;
}

LRESULT CMainFrame::OnCommand(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    UINT id = LOWORD(wParam);
    if (id >= IDM_FILE_RECENT_FIRST && id <= IDM_FILE_RECENT_LAST)
    {
        size_t index = id - IDM_FILE_RECENT_FIRST;
        const auto& recent = App().prefs.recentFiles;
        if (index < recent.size()) OpenFiles({ recent[index] });
        return 0;
    }
    if (id >= IDM_SYNTAX_FIRST && id < IDM_SYNTAX_FIRST + IDM_SYNTAX_COUNT)
    {
        if (id == IDM_SYNTAX_FIRST) SetLanguage(langmap::PlainText());
        else
        {
            size_t index = id - IDM_SYNTAX_FIRST - 1;
            const auto& langs = langmap::All();
            if (index < langs.size()) SetLanguage(langs[index]);
        }
        return 0;
    }
    switch (id)
    {
    case IDM_FILE_NEW: NewTab(); break;
    case IDM_FILE_OPEN: OpenFileDialog(); break;
    case IDM_FILE_OPEN_FOLDER: OpenFolderDialog(); break;
    case IDM_FILE_SAVE: SaveActive(false); break;
    case IDM_FILE_SAVE_AS: SaveActive(true); break;
    case IDM_FILE_REVERT: RevertActive(); break;
    case IDM_FILE_CLOSE_TAB: CloseActiveTab(); break;
    case IDM_FILE_EXIT: RequestExit(); break;

    case IDM_EDIT_UNDO:
        if (DocumentSession* s = ActiveSession(); s && s->hwnd)
        {
            s->BindSci();
            SciCall_Undo();
            docs_.NotifyViewChanged(s);
        }
        FocusEditor();
        break;
    case IDM_EDIT_REDO:
        if (DocumentSession* s = ActiveSession(); s && s->hwnd)
        {
            s->BindSci();
            SciCall_Redo();
            docs_.NotifyViewChanged(s);
        }
        FocusEditor();
        break;
    case IDM_EDIT_CUT: SendEditorMessage(WM_CUT); break;
    case IDM_EDIT_COPY: SendEditorMessage(WM_COPY); break;
    case IDM_EDIT_PASTE: SendEditorMessage(WM_PASTE); break;
    case IDM_EDIT_SELECT_ALL:
        if (ActiveSession()) { textcmd::SelectAll(ActiveSession()->hwnd); FocusEditor(); }
        break;
    case IDM_EDIT_DUPLICATE_LINE: EditCommand(textcmd::DuplicateLine); break;
    case IDM_EDIT_DELETE_LINE: EditCommand(textcmd::DeleteLine); break;
    case IDM_EDIT_MOVE_LINE_UP: EditCommand([](HWND sci) { textcmd::MoveLine(sci, -1); }); break;
    case IDM_EDIT_MOVE_LINE_DOWN: EditCommand([](HWND sci) { textcmd::MoveLine(sci, 1); }); break;
    case IDM_EDIT_JOIN_LINES: EditCommand(textcmd::JoinLines); break;
    case IDM_EDIT_TRANSPOSE_LINES: EditCommand(textcmd::TransposeLines); break;
    case IDM_EDIT_TRIM_TRAILING: EditCommand(textcmd::TrimTrailingBlanks); break;
    case IDM_EDIT_REMOVE_BLANK: EditCommand(textcmd::RemoveBlankLines); break;
    case IDM_EDIT_MERGE_BLANK: EditCommand(textcmd::MergeBlankLines); break;
    case IDM_EDIT_SORT_ASC: EditCommand([](HWND sci) { textcmd::SortLines(sci, false, true); }); break;
    case IDM_EDIT_SORT_DESC: EditCommand([](HWND sci) { textcmd::SortLines(sci, true, true); }); break;
    case IDM_EDIT_UPPER: EditCommand([](HWND sci) { textcmd::ConvertCase(sci, textcmd::CaseStyle::Upper); }); break;
    case IDM_EDIT_LOWER: EditCommand([](HWND sci) { textcmd::ConvertCase(sci, textcmd::CaseStyle::Lower); }); break;
    case IDM_EDIT_INVERT: EditCommand([](HWND sci) { textcmd::ConvertCase(sci, textcmd::CaseStyle::Invert); }); break;
    case IDM_EDIT_TITLE: EditCommand([](HWND sci) { textcmd::ConvertCase(sci, textcmd::CaseStyle::Title); }); break;
    case IDM_EDIT_SENTENCE: EditCommand([](HWND sci) { textcmd::ConvertCase(sci, textcmd::CaseStyle::Sentence); }); break;
    case IDM_EDIT_INSERT_DATETIME: EditCommand([](HWND sci) { textcmd::InsertDateTime(sci, textcmd::DateTimeKind::LongDate); }); break;
    case IDM_EDIT_INSERT_SHORTDATE: EditCommand([](HWND sci) { textcmd::InsertDateTime(sci, textcmd::DateTimeKind::ShortDate); }); break;
    case IDM_EDIT_INSERT_UTC: EditCommand([](HWND sci) { textcmd::InsertDateTime(sci, textcmd::DateTimeKind::UtcDateTime); }); break;
    case IDM_EDIT_INSERT_UNIX: EditCommand([](HWND sci) { textcmd::InsertDateTime(sci, textcmd::DateTimeKind::UnixTimestamp); }); break;
    case IDM_EDIT_INSERT_GUID:
    {
        GUID g{};
        ::CoCreateGuid(&g);
        wchar_t buf[64];
        swprintf_s(buf, L"%08lX-%04X-%04X-%02X%02X-%02X%02X%02X%02X%02X%02X",
            g.Data1, g.Data2, g.Data3, g.Data4[0], g.Data4[1], g.Data4[2], g.Data4[3], g.Data4[4], g.Data4[5], g.Data4[6], g.Data4[7]);
        std::wstring text = buf;
        EditCommand([text](HWND sci) { textcmd::InsertAtCaret(sci, text); });
        break;
    }

    case IDM_SEARCH_FIND:
    case IDM_SEARCH_REPLACE:
        ShowFindDialog(id == IDM_SEARCH_REPLACE);
        break;
    case IDM_SEARCH_GOTO: ShowGoToLineDialog(); break;

    case IDM_VIEW_WRAP: ToggleWrap(); break;
    case IDM_VIEW_LINE_NUMBERS: ToggleLineNumbers(); break;
    case IDM_VIEW_INDENT_GUIDES: ToggleIndentGuides(); break;
    case IDM_VIEW_TOOLBAR: ToggleToolbar(); break;
    case IDM_VIEW_SIDEBAR: ToggleSidebar(); break;
    case IDM_VIEW_ZOOM_IN: HandleZoom(1); break;
    case IDM_VIEW_ZOOM_OUT: HandleZoom(-1); break;
    case IDM_VIEW_ZOOM_RESET: ResetZoom(); break;
    case IDM_VIEW_DARK: ToggleTheme(); break;
    case IDM_VIEW_SETTINGS: ShowSettingsDialog(); break;
    case IDM_VIEW_LANG_ZH: SetUiLanguage(L"zh-CN"); break;
    case IDM_VIEW_LANG_EN: SetUiLanguage(L"en-US"); break;

    case IDM_ENC_ANSI: SetEncoding(TextEncodingKind::Ansi); break;
    case IDM_ENC_UTF8: SetEncoding(TextEncodingKind::Utf8); break;
    case IDM_ENC_UTF8BOM: SetEncoding(TextEncodingKind::Utf8Bom); break;
    case IDM_ENC_UTF16LE: SetEncoding(TextEncodingKind::Utf16Le); break;
    case IDM_ENC_UTF16BE: SetEncoding(TextEncodingKind::Utf16Be); break;
    case IDM_ENC_OEM: SetEncoding(TextEncodingKind::Oem); break;

    case IDM_EOL_CRLF: SetLineEnding(LineEnding::CrLf); break;
    case IDM_EOL_LF: SetLineEnding(LineEnding::Lf); break;
    case IDM_EOL_CR: SetLineEnding(LineEnding::Cr); break;

    case IDM_HELP_ABOUT: ShowAboutDialog(); break;
    default: break;
    }
    return 0;
}
