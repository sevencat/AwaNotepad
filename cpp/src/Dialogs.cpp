#include "common.h"
#include "Dialogs.h"
#include "App.h"
#include "Localization.h"
#include "ShellIntegration.h"
#include "Theme.h"
#include "UiUtil.h"
#include "Util.h"

namespace dlgutil
{
    void ApplyFontToChildren(HWND dlg, HFONT font)
    {
        if (font == nullptr) return;
        HWND child = ::GetWindow(dlg, GW_CHILD);
        while (child != nullptr)
        {
            ::SendMessageW(child, WM_SETFONT, (WPARAM)font, TRUE);
            child = ::GetWindow(child, GW_HWNDNEXT);
        }
    }

    HFONT CreateDialogUiFont(HWND dlg)
    {
        std::wstring family = App().prefs.uiFontFamily.empty() ? L"Segoe UI" : App().prefs.uiFontFamily;
        return ui::CreateFontPx(family, 13, theme::DpiOf(dlg));
    }

    static void ApplyDialogChrome(HWND dlg)
    {
        theme::ApplyWindowDark(dlg, theme::IsDark());
        HICON icon = (HICON)::LoadImageW(::GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
            ::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
        if (icon)
        {
            ::SendMessageW(dlg, WM_SETICON, ICON_SMALL, (LPARAM)icon);
            ::SendMessageW(dlg, WM_SETICON, ICON_BIG, (LPARAM)icon);
        }
        if (theme::IsDark())
        {
            ::SetWindowTheme(dlg, L"DarkMode_Explorer", nullptr);
        }
    }

    static std::wstring GetDlgText(HWND dlg, int id)
    {
        HWND ctrl = ::GetDlgItem(dlg, id);
        if (!ctrl) return L"";
        int len = ::GetWindowTextLengthW(ctrl);
        if (len <= 0) return L"";
        std::wstring buf((size_t)len + 1, L'\0');
        int got = ::GetWindowTextW(ctrl, buf.data(), len + 1);
        buf.resize(got > 0 ? (size_t)got : 0);
        return buf;
    }

    static bool IsChecked(HWND dlg, int id)
    {
        HWND ctrl = ::GetDlgItem(dlg, id);
        return ctrl && ::SendMessageW(ctrl, BM_GETCHECK, 0, 0) == BST_CHECKED;
    }

    static void SetChecked(HWND dlg, int id, bool checked)
    {
        HWND ctrl = ::GetDlgItem(dlg, id);
        if (ctrl) ::SendMessageW(ctrl, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
    }
}

using namespace dlgutil;

// ---------------------------------------------------------------------------
// About dialog
// ---------------------------------------------------------------------------

LRESULT CAboutDialog::OnInitDialog(UINT, WPARAM, LPARAM, BOOL&)
{
    const ThemePalette& pal = theme::Palette();
    brushBg_ = ::CreateSolidBrush(pal.dialogBg);
    brushInput_ = ::CreateSolidBrush(pal.inputBg);
    font_ = CreateDialogUiFont(m_hWnd);
    ApplyFontToChildren(m_hWnd, font_);
    ApplyDialogChrome(m_hWnd);

    HICON icon = (HICON)::LoadImageW(::GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_APP_ICON), IMAGE_ICON,
        theme::Scale(48, theme::DpiOf(m_hWnd)), theme::Scale(48, theme::DpiOf(m_hWnd)), LR_DEFAULTCOLOR);
    if (icon && ::GetDlgItem(m_hWnd, IDC_ABOUT_ICON))
    {
        ::SendDlgItemMessageW(m_hWnd, IDC_ABOUT_ICON, STM_SETICON, (WPARAM)icon, 0);
    }

    ::SetWindowTextW(m_hWnd, loc::T(L"about.title").c_str());
    std::wstring text = loc::T(L"about.version") + L"\r\n\r\n" +
        loc::T(L"about.description") + L"\r\n\r\n" +
        loc::T(L"about.modeledAfter") + L"\r\n\r\n" +
        loc::T(L"about.engine") + L"\r\n" +
        loc::Format(L"about.settings", { EditorPreferences::SettingsPath() });
    ::SetDlgItemTextW(m_hWnd, IDC_ABOUT_TEXT, text.c_str());
    ::SetDlgItemTextW(m_hWnd, IDOK, loc::T(L"dialog.ok").c_str());
    return TRUE;
}

LRESULT CAboutDialog::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    if (font_) { ::DeleteObject(font_); font_ = nullptr; }
    if (brushBg_) { ::DeleteObject(brushBg_); brushBg_ = nullptr; }
    if (brushInput_) { ::DeleteObject(brushInput_); brushInput_ = nullptr; }
    return 0;
}

LRESULT CAboutDialog::OnCommand(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    int id = LOWORD(wParam);
    if (id == IDOK || id == IDCANCEL)
    {
        EndDialog(id);
        return 1;
    }
    return 0;
}

LRESULT CAboutDialog::OnCtlColor(UINT msg, WPARAM wParam, LPARAM, BOOL&)
{
    HDC hdc = (HDC)wParam;
    const ThemePalette& pal = theme::Palette();
    if (msg == WM_CTLCOLORDLG || msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN)
    {
        ::SetBkColor(hdc, pal.dialogBg);
        ::SetTextColor(hdc, pal.fg);
        return (LRESULT)brushBg_;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Go To Line dialog
// ---------------------------------------------------------------------------

LRESULT CGoToLineDialog::OnInitDialog(UINT, WPARAM, LPARAM, BOOL&)
{
    const ThemePalette& pal = theme::Palette();
    brushBg_ = ::CreateSolidBrush(pal.dialogBg);
    brushInput_ = ::CreateSolidBrush(pal.inputBg);
    font_ = CreateDialogUiFont(m_hWnd);
    ApplyFontToChildren(m_hWnd, font_);
    ApplyDialogChrome(m_hWnd);

    ::SetWindowTextW(m_hWnd, loc::T(L"goto.title").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_GOTO_LINE_LABEL, loc::Format(L"goto.lineLabel", { std::to_wstring(maxLine) }).c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_GOTO_COL_LABEL, loc::T(L"goto.colLabel").c_str());
    ::SetDlgItemTextW(m_hWnd, IDOK, loc::T(L"dialog.go").c_str());
    ::SetDlgItemTextW(m_hWnd, IDCANCEL, loc::T(L"dialog.cancel").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_GOTO_LINE_EDIT, std::to_wstring(currentLine).c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_GOTO_COL_EDIT, std::to_wstring(currentColumn).c_str());
    ::SendDlgItemMessageW(m_hWnd, IDC_GOTO_LINE_EDIT, EM_SETSEL, 0, -1);
    ::SetFocus(::GetDlgItem(m_hWnd, IDC_GOTO_LINE_EDIT));
    return FALSE;
}

LRESULT CGoToLineDialog::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    if (font_) { ::DeleteObject(font_); font_ = nullptr; }
    if (brushBg_) { ::DeleteObject(brushBg_); brushBg_ = nullptr; }
    if (brushInput_) { ::DeleteObject(brushInput_); brushInput_ = nullptr; }
    return 0;
}

void CGoToLineDialog::OnGoClicked()
{
    std::wstring lineText = util::Trim(GetDlgText(m_hWnd, IDC_GOTO_LINE_EDIT));
    std::wstring colText = util::Trim(GetDlgText(m_hWnd, IDC_GOTO_COL_EDIT));
    bool ok = false;
    int line = util::ParseInt(lineText, ok);
    if (!ok || line < 1 || line > maxLine)
    {
        ::SetDlgItemTextW(m_hWnd, IDC_GOTO_ERROR, loc::Format(L"goto.error.line", { std::to_wstring(maxLine) }).c_str());
        return;
    }
    int col = 1;
    if (!colText.empty())
    {
        col = util::ParseInt(colText, ok);
        if (!ok || col < 1)
        {
            ::SetDlgItemTextW(m_hWnd, IDC_GOTO_ERROR, loc::T(L"goto.error.col").c_str());
            return;
        }
    }
    if (onGo) onGo(line, col);
    EndDialog(IDOK);
}

LRESULT CGoToLineDialog::OnCommand(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    int id = LOWORD(wParam);
    if (id == IDOK)
    {
        OnGoClicked();
        return 1;
    }
    if (id == IDCANCEL)
    {
        EndDialog(IDCANCEL);
        return 1;
    }
    return 0;
}

LRESULT CGoToLineDialog::OnCtlColor(UINT msg, WPARAM wParam, LPARAM lParam, BOOL&)
{
    HDC hdc = (HDC)wParam;
    HWND ctrl = (HWND)lParam;
    const ThemePalette& pal = theme::Palette();
    if (msg == WM_CTLCOLORDLG)
    {
        ::SetBkColor(hdc, pal.dialogBg);
        return (LRESULT)brushBg_;
    }
    if (msg == WM_CTLCOLORSTATIC)
    {
        int id = ctrl ? ::GetDlgCtrlID(ctrl) : 0;
        ::SetBkColor(hdc, pal.dialogBg);
        ::SetTextColor(hdc, id == IDC_GOTO_ERROR ? RGB(0xC6, 0x28, 0x28) : pal.fg);
        return (LRESULT)brushBg_;
    }
    if (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX)
    {
        ::SetBkColor(hdc, pal.inputBg);
        ::SetTextColor(hdc, pal.fg);
        return (LRESULT)brushInput_;
    }
    if (msg == WM_CTLCOLORBTN)
    {
        ::SetBkColor(hdc, pal.dialogBg);
        ::SetTextColor(hdc, pal.fg);
        return (LRESULT)brushBg_;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Find / Replace dialog
// ---------------------------------------------------------------------------

LRESULT CFindDialog::OnInitDialog(UINT, WPARAM, LPARAM, BOOL&)
{
    const ThemePalette& pal = theme::Palette();
    brushBg_ = ::CreateSolidBrush(pal.dialogBg);
    brushInput_ = ::CreateSolidBrush(pal.inputBg);
    font_ = CreateDialogUiFont(m_hWnd);
    ApplyFontToChildren(m_hWnd, font_);
    ApplyDialogChrome(m_hWnd);
    const bool zh = loc::IsZh();

    ::SetWindowTextW(m_hWnd, (withReplace ? (zh ? L"替换" : L"Replace") : (zh ? L"查找" : L"Find")));
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_LABEL, zh ? L"查找内容：" : L"Find what:");
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_REPLACE_LABEL, zh ? L"替换为：" : L"Replace with:");
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_MATCH_CASE, zh ? L"区分大小写" : L"Match case");
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_NEXT, zh ? L"查找下一个" : L"Find Next");
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_REPLACE_BTN, zh ? L"替换" : L"Replace");
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_REPLACE_ALL_BTN, zh ? L"全部替换" : L"Replace All");
    ::SetDlgItemTextW(m_hWnd, IDCANCEL, zh ? L"关闭" : L"Close");
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_EDIT, initialFind.c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_FIND_REPLACE_EDIT, withReplace ? initialReplace.c_str() : L"");
    if (!withReplace)
    {
        ::ShowWindow(::GetDlgItem(m_hWnd, IDC_FIND_REPLACE_LABEL), SW_HIDE);
        ::ShowWindow(::GetDlgItem(m_hWnd, IDC_FIND_REPLACE_EDIT), SW_HIDE);
        ::ShowWindow(::GetDlgItem(m_hWnd, IDC_FIND_REPLACE_BTN), SW_HIDE);
        ::ShowWindow(::GetDlgItem(m_hWnd, IDC_FIND_REPLACE_ALL_BTN), SW_HIDE);
    }
    ::SendDlgItemMessageW(m_hWnd, IDC_FIND_EDIT, EM_SETSEL, 0, -1);
    ::SetFocus(::GetDlgItem(m_hWnd, IDC_FIND_EDIT));
    return FALSE;
}

LRESULT CFindDialog::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    if (font_) { ::DeleteObject(font_); font_ = nullptr; }
    if (brushBg_) { ::DeleteObject(brushBg_); brushBg_ = nullptr; }
    if (brushInput_) { ::DeleteObject(brushInput_); brushInput_ = nullptr; }
    return 0;
}

void CFindDialog::Trigger(Action action)
{
    std::wstring find = GetDlgText(m_hWnd, IDC_FIND_EDIT);
    if (find.empty()) return;
    std::wstring replace = GetDlgText(m_hWnd, IDC_FIND_REPLACE_EDIT);
    bool matchCase = IsChecked(m_hWnd, IDC_FIND_MATCH_CASE);
    if (onAction) onAction(find, replace, matchCase, action);
}

LRESULT CFindDialog::OnCommand(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    int id = LOWORD(wParam);
    if (id == IDC_FIND_NEXT) { Trigger(Action::FindNext); return 1; }
    if (id == IDC_FIND_REPLACE_BTN) { Trigger(Action::Replace); return 1; }
    if (id == IDC_FIND_REPLACE_ALL_BTN) { Trigger(Action::ReplaceAll); return 1; }
    if (id == IDCANCEL) { EndDialog(IDCANCEL); return 1; }
    return 0;
}

LRESULT CFindDialog::OnCtlColor(UINT msg, WPARAM wParam, LPARAM, BOOL&)
{
    HDC hdc = (HDC)wParam;
    const ThemePalette& pal = theme::Palette();
    if (msg == WM_CTLCOLORDLG || msg == WM_CTLCOLORSTATIC || msg == WM_CTLCOLORBTN)
    {
        ::SetBkColor(hdc, pal.dialogBg);
        ::SetTextColor(hdc, pal.fg);
        return (LRESULT)brushBg_;
    }
    if (msg == WM_CTLCOLOREDIT)
    {
        ::SetBkColor(hdc, pal.inputBg);
        ::SetTextColor(hdc, pal.fg);
        return (LRESULT)brushInput_;
    }
    return 0;
}

// ---------------------------------------------------------------------------
// Settings dialog
// ---------------------------------------------------------------------------

void CSettingsDialog::BuildFontList()
{
    fonts_.clear();
    std::unordered_set<std::wstring> seen;
    auto add = [&](const std::wstring& raw) {
        std::wstring family = fontcatalog::ResolveFamily(raw);
        if (family.empty()) return;
        std::wstring key = util::ToLower(family);
        if (seen.insert(key).second)
        {
            fonts_.push_back({ family, fontcatalog::GetDisplayName(family) });
        }
    };
    add(App().prefs.uiFontFamily);
    add(App().prefs.fontFamily);
    for (const auto& entry : fontcatalog::GetEntries())
    {
        add(entry.family);
    }
}

void CSettingsDialog::FillFontCombo(int controlId, const std::wstring& selectedFamily)
{
    HWND combo = ::GetDlgItem(m_hWnd, controlId);
    if (!combo) return;
    ::SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    int select = -1;
    for (int i = 0; i < (int)fonts_.size(); ++i)
    {
        std::wstring display = fontcatalog::GetDisplayName(fonts_[i].family);
        ::SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)display.c_str());
        if (util::IEquals(fonts_[i].family, selectedFamily)) select = i;
    }
    if (select < 0 && !fonts_.empty()) select = 0;
    ::SendMessageW(combo, CB_SETCURSEL, (WPARAM)select, 0);
    ::SendMessageW(combo, CB_SETDROPPEDWIDTH, theme::Scale(260, theme::DpiOf(m_hWnd)), 0);
}

std::wstring CSettingsDialog::SelectedFontFamily(int controlId) const
{
    HWND combo = ::GetDlgItem(m_hWnd, controlId);
    if (!combo) return L"";
    int sel = (int)::SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (sel < 0 || sel >= (int)fonts_.size()) return L"";
    return fonts_[sel].family;
}

std::wstring CSettingsDialog::PreviewLanguageCode() const
{
    HWND combo = ::GetDlgItem(m_hWnd, IDC_LANGUAGE_COMBO);
    int sel = combo ? (int)::SendMessageW(combo, CB_GETCURSEL, 0, 0) : 0;
    return sel == 1 ? L"en-US" : L"zh-CN";
}

void CSettingsDialog::UpdateTexts()
{
    ::SetWindowTextW(m_hWnd, loc::T(L"settings.title").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_UI_FONT_LABEL, loc::T(L"settings.uiFont").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_EDITOR_FONT_LABEL, loc::T(L"settings.editorFont").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_FONT_SIZE_LABEL, loc::T(L"settings.fontSize").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_TAB_SIZE_LABEL, loc::T(L"settings.tabSize").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_LANGUAGE_LABEL, loc::T(L"settings.language").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_INSERT_SPACES, loc::T(L"settings.insertSpaces").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_WORD_WRAP, loc::T(L"settings.wordWrap").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_LINE_NUMBERS, loc::T(L"settings.lineNumbers").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_INDENT_GUIDES, loc::T(L"settings.indentGuides").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_TOOLBAR, loc::T(L"settings.showToolbar").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_DARK_THEME, loc::T(L"settings.darkTheme").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_SINGLE_INSTANCE, loc::T(L"settings.singleInstance").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_SHELL_SECTION, loc::T(L"settings.shellSection").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_FILE_MENU, loc::T(L"settings.fileContextMenu").c_str());
    ::SetDlgItemTextW(m_hWnd, IDC_CHK_FOLDER_MENU, loc::T(L"settings.folderContextMenu").c_str());
    ::SetDlgItemTextW(m_hWnd, IDOK, loc::T(L"dialog.apply").c_str());
    ::SetDlgItemTextW(m_hWnd, IDCANCEL, loc::T(L"dialog.cancel").c_str());
}

LRESULT CSettingsDialog::OnInitDialog(UINT, WPARAM, LPARAM, BOOL&)
{
    const ThemePalette& pal = theme::Palette();
    brushBg_ = ::CreateSolidBrush(pal.dialogBg);
    brushInput_ = ::CreateSolidBrush(pal.inputBg);
    font_ = CreateDialogUiFont(m_hWnd);
    ApplyFontToChildren(m_hWnd, font_);
    ApplyDialogChrome(m_hWnd);

    UpdateTexts();

    BuildFontList();
    FillFontCombo(IDC_UI_FONT_COMBO, fontcatalog::ResolveFamily(App().prefs.uiFontFamily));
    FillFontCombo(IDC_EDITOR_FONT_COMBO, fontcatalog::ResolveFamily(App().prefs.fontFamily));

    HWND langCombo = ::GetDlgItem(m_hWnd, IDC_LANGUAGE_COMBO);
    ::SendMessageW(langCombo, CB_ADDSTRING, 0, (LPARAM)loc::T(L"settings.languageZh").c_str());
    ::SendMessageW(langCombo, CB_ADDSTRING, 0, (LPARAM)loc::T(L"settings.languageEn").c_str());
    bool isEn = loc::NormalizeCode(App().prefs.language) == loc::EnUsCode;
    ::SendMessageW(langCombo, CB_SETCURSEL, isEn ? 1 : 0, 0);

    wchar_t sizeBuf[32];
    swprintf_s(sizeBuf, L"%.10g", App().prefs.fontSize);
    ::SetDlgItemTextW(m_hWnd, IDC_FONT_SIZE_EDIT, sizeBuf);
    ::SetDlgItemTextW(m_hWnd, IDC_TAB_SIZE_EDIT, std::to_wstring(App().prefs.tabSize).c_str());

    SetChecked(m_hWnd, IDC_CHK_INSERT_SPACES, App().prefs.insertSpaces);
    SetChecked(m_hWnd, IDC_CHK_WORD_WRAP, App().prefs.wordWrap);
    SetChecked(m_hWnd, IDC_CHK_LINE_NUMBERS, App().prefs.showLineNumbers);
    SetChecked(m_hWnd, IDC_CHK_INDENT_GUIDES, App().prefs.showIndentGuides);
    SetChecked(m_hWnd, IDC_CHK_TOOLBAR, App().prefs.showToolbar);
    SetChecked(m_hWnd, IDC_CHK_DARK_THEME, App().prefs.darkTheme);
    SetChecked(m_hWnd, IDC_CHK_SINGLE_INSTANCE, App().prefs.singleInstance);
    SetChecked(m_hWnd, IDC_CHK_FILE_MENU, shell::IsFileMenuInstalled());
    SetChecked(m_hWnd, IDC_CHK_FOLDER_MENU, shell::IsFolderMenuInstalled());

    ready_ = true;
    return TRUE;
}

LRESULT CSettingsDialog::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    if (font_) { ::DeleteObject(font_); font_ = nullptr; }
    if (brushBg_) { ::DeleteObject(brushBg_); brushBg_ = nullptr; }
    if (brushInput_) { ::DeleteObject(brushInput_); brushInput_ = nullptr; }
    return 0;
}

LRESULT CSettingsDialog::OnCommand(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    int id = LOWORD(wParam);
    int code = HIWORD(wParam);
    if (id == IDOK)
    {
        OnApplyClicked();
        return 1;
    }
    if (id == IDCANCEL)
    {
        EndDialog(IDCANCEL);
        return 1;
    }
    (void)code;
    return 0;
}

void CSettingsDialog::OnApplyClicked()
{
    std::wstring uiFamily = SelectedFontFamily(IDC_UI_FONT_COMBO);
    std::wstring editorFamily = SelectedFontFamily(IDC_EDITOR_FONT_COMBO);
    if (uiFamily.empty() || editorFamily.empty())
    {
        ::SetDlgItemTextW(m_hWnd, IDC_SETTINGS_ERROR, loc::T(L"settings.error.fontFamily").c_str());
        return;
    }
    bool ok = false;
    float fontSize = util::ParseFloat(GetDlgText(m_hWnd, IDC_FONT_SIZE_EDIT), ok);
    if (!ok || fontSize < 6.0f || fontSize > 72.0f)
    {
        ::SetDlgItemTextW(m_hWnd, IDC_SETTINGS_ERROR, loc::T(L"settings.error.fontSize").c_str());
        return;
    }
    int tabSize = util::ParseInt(GetDlgText(m_hWnd, IDC_TAB_SIZE_EDIT), ok);
    if (!ok || tabSize < 1 || tabSize > 16)
    {
        ::SetDlgItemTextW(m_hWnd, IDC_SETTINGS_ERROR, loc::T(L"settings.error.tabSize").c_str());
        return;
    }
    bool fileMenu = IsChecked(m_hWnd, IDC_CHK_FILE_MENU);
    bool folderMenu = IsChecked(m_hWnd, IDC_CHK_FOLDER_MENU);
    try
    {
        shell::SetFileMenu(fileMenu);
        shell::SetFolderMenu(folderMenu);
    }
    catch (const util::AppError& ex)
    {
        std::wstring msg = loc::T(L"settings.shellError") + ex.message;
        ::SetDlgItemTextW(m_hWnd, IDC_SETTINGS_ERROR, msg.c_str());
        return;
    }

    SettingsResult r;
    r.uiFontFamily = uiFamily;
    r.editorFontFamily = editorFamily;
    r.fontSize = fontSize;
    r.tabSize = tabSize;
    r.language = PreviewLanguageCode();
    r.insertSpaces = IsChecked(m_hWnd, IDC_CHK_INSERT_SPACES);
    r.wordWrap = IsChecked(m_hWnd, IDC_CHK_WORD_WRAP);
    r.showLineNumbers = IsChecked(m_hWnd, IDC_CHK_LINE_NUMBERS);
    r.showIndentGuides = IsChecked(m_hWnd, IDC_CHK_INDENT_GUIDES);
    r.showToolbar = IsChecked(m_hWnd, IDC_CHK_TOOLBAR);
    r.darkTheme = IsChecked(m_hWnd, IDC_CHK_DARK_THEME);
    r.singleInstance = IsChecked(m_hWnd, IDC_CHK_SINGLE_INSTANCE);
    r.fileContextMenu = fileMenu;
    r.folderContextMenu = folderMenu;
    if (onApply) onApply(r);
    EndDialog(IDOK);
}

LRESULT CSettingsDialog::OnCtlColor(UINT msg, WPARAM wParam, LPARAM lParam, BOOL&)
{
    HDC hdc = (HDC)wParam;
    HWND ctrl = (HWND)lParam;
    const ThemePalette& pal = theme::Palette();
    if (msg == WM_CTLCOLORDLG)
    {
        ::SetBkColor(hdc, pal.dialogBg);
        return (LRESULT)brushBg_;
    }
    if (msg == WM_CTLCOLORSTATIC)
    {
        int id = ctrl ? ::GetDlgCtrlID(ctrl) : 0;
        ::SetBkColor(hdc, pal.dialogBg);
        ::SetTextColor(hdc, id == IDC_SETTINGS_ERROR ? RGB(0xC6, 0x28, 0x28) : pal.fg);
        return (LRESULT)brushBg_;
    }
    if (msg == WM_CTLCOLOREDIT || msg == WM_CTLCOLORLISTBOX)
    {
        ::SetBkColor(hdc, pal.inputBg);
        ::SetTextColor(hdc, pal.fg);
        return (LRESULT)brushInput_;
    }
    if (msg == WM_CTLCOLORBTN)
    {
        ::SetBkColor(hdc, pal.dialogBg);
        ::SetTextColor(hdc, pal.fg);
        return (LRESULT)brushBg_;
    }
    return 0;
}
