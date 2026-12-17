#pragma once

#include "Document.h"
#include "SettingsResult.h"
#include "TabBar.h"
#include "ToolbarBar.h"
#include "SidebarView.h"
#include "StatusBarView.h"

class CMainFrame : public CWindowImpl<CMainFrame>, public CMessageFilter
{
public:
    CMainFrame();
    ~CMainFrame();

    DECLARE_WND_CLASS_EX(L"NotepadCppMain", CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS, 0)

    BOOL PreTranslateMessage(MSG* pMsg) override;

    BEGIN_MSG_MAP(CMainFrame)
        MESSAGE_HANDLER(WM_CREATE, OnCreate)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_CLOSE, OnClose)
        MESSAGE_HANDLER(WM_SIZE, OnSize)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT, OnPaint)
        MESSAGE_HANDLER(WM_COMMAND, OnCommand)
        MESSAGE_HANDLER(WM_NOTIFY, OnNotify)
        MESSAGE_HANDLER(WM_COPYDATA, OnCopyData)
        MESSAGE_HANDLER(WM_SETFOCUS, OnSetFocus)
        MESSAGE_HANDLER(WM_GETMINMAXINFO, OnGetMinMaxInfo)
        MESSAGE_HANDLER(WM_DPICHANGED, OnDpiChanged)
        MESSAGE_HANDLER(WM_ACTIVATE, OnActivate)
    END_MSG_MAP()

    void FocusEditor();

private:
    LRESULT OnCreate(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnClose(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnSize(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnPaint(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCommand(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnNotify(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCopyData(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnSetFocus(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnGetMinMaxInfo(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDpiChanged(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnActivate(UINT, WPARAM, LPARAM, BOOL&);

    void LayoutChildren();
    void ShowActiveEditor();
    void UpdateUi();
    void UpdateTabs();
    void UpdateTitleAndStatus();
    void RebuildMenu();
    void ApplyWindowTheme();
    void RecreateUiFont();
    void ApplySettings(const SettingsResult& result);
    void SetUiLanguage(const std::wstring& code);

    DocumentSession* ActiveSession() const { return docs_.Active(); }

    // Commands
    void NewTab();
    void OpenFileDialog();
    void OpenFolderDialog();
    void SaveActive(bool saveAs);
    bool SaveDocument(DocumentSession* session, bool saveAs);
    void CloseActiveTab();
    void CloseDocument(DocumentSession* session);
    void CloseDocumentById(int id);
    void SelectDocumentById(int id);
    void RevertActive();
    void OpenFiles(const std::vector<std::wstring>& paths);
    void SetSidebarRoot(const std::wstring& path, bool persist);
    void ToggleSidebar();
    void ToggleToolbar();
    void ToggleWrap();
    void ToggleLineNumbers();
    void ToggleIndentGuides();
    void ToggleTheme();
    void HandleZoom(int delta);
    void ResetZoom();
    void SetEncoding(TextEncodingKind encoding);
    void SetLineEnding(LineEnding eol);
    void SetLanguage(const LanguageInfo& language);
    void ShowSettingsDialog();
    void ShowAboutDialog();
    void ShowGoToLineDialog();
    void ShowFindDialog(bool replace);
    void EditCommand(const std::function<void(HWND)>& fn);
    void SendEditorMessage(UINT msg);
    void ShowError(const std::wstring& message);
    void ShowInfo(const std::wstring& message);
    void HandleShortcutKey(uint32_t vk, bool ctrl, bool shift, bool alt);
    bool HandleShortcut(uint32_t vk, bool ctrl, bool shift, bool alt);
    void HandleDroppedFiles(HDROP drop);
    void RequestExit();

    DocumentManager docs_;
    CToolbarBar toolbar_;
    CTabBar tabBar_;
    CSidebarView sidebar_;
    CStatusBarView statusBar_;
    HMENU menu_ = nullptr;
    HFONT uiFont_ = nullptr;
    UINT dpi_ = 96;
    RECT editorRect_{};
    DocumentSession* shownSession_ = nullptr;
    DocumentSession* lastMenuSession_ = nullptr;
    bool allowClose_ = false;
    bool darkApplied_ = false;
};
