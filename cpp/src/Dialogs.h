#pragma once

#include "common.h"
#include "Resource.h"
#include "SettingsResult.h"
#include "FontCatalog.h"
#include <functional>
#include <string>
#include <vector>

// Shared helpers for themed dialogs.
namespace dlgutil
{
    void ApplyFontToChildren(HWND dlg, HFONT font);
    HFONT CreateDialogUiFont(HWND dlg);
}

class CAboutDialog : public CDialogImpl<CAboutDialog>
{
public:
    enum { IDD = IDD_ABOUT };
    BEGIN_MSG_MAP(CAboutDialog)
        MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_COMMAND, OnCommand)
        MESSAGE_HANDLER(WM_CTLCOLORDLG, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORSTATIC, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORBTN, OnCtlColor)
    END_MSG_MAP()

private:
    LRESULT OnInitDialog(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCommand(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCtlColor(UINT, WPARAM, LPARAM, BOOL&);

    HFONT font_ = nullptr;
    HBRUSH brushBg_ = nullptr;
    HBRUSH brushInput_ = nullptr;
};

class CGoToLineDialog : public CDialogImpl<CGoToLineDialog>
{
public:
    enum { IDD = IDD_GOTO };
    int maxLine = 1;
    int currentLine = 1;
    int currentColumn = 1;
    std::function<void(int, int)> onGo;

    BEGIN_MSG_MAP(CGoToLineDialog)
        MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_COMMAND, OnCommand)
        MESSAGE_HANDLER(WM_CTLCOLORDLG, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORSTATIC, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLOREDIT, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORBTN, OnCtlColor)
    END_MSG_MAP()

private:
    LRESULT OnInitDialog(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCommand(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCtlColor(UINT, WPARAM, LPARAM, BOOL&);
    void OnGoClicked();

    HFONT font_ = nullptr;
    HBRUSH brushBg_ = nullptr;
    HBRUSH brushInput_ = nullptr;
};

class CFindDialog : public CDialogImpl<CFindDialog>
{
public:
    enum { IDD = IDD_FIND };
    enum class Action { FindNext, Replace, ReplaceAll };

    bool withReplace = false;
    std::wstring initialFind;
    std::wstring initialReplace;
    std::function<void(const std::wstring& find, const std::wstring& replace, bool matchCase, Action action)> onAction;

    BEGIN_MSG_MAP(CFindDialog)
        MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_COMMAND, OnCommand)
        MESSAGE_HANDLER(WM_CTLCOLORDLG, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORSTATIC, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLOREDIT, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORBTN, OnCtlColor)
    END_MSG_MAP()

private:
    LRESULT OnInitDialog(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCommand(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCtlColor(UINT, WPARAM, LPARAM, BOOL&);
    void Trigger(Action action);

    HFONT font_ = nullptr;
    HBRUSH brushBg_ = nullptr;
    HBRUSH brushInput_ = nullptr;
};

class CSettingsDialog : public CDialogImpl<CSettingsDialog>
{
public:
    enum { IDD = IDD_SETTINGS };
    std::function<void(const SettingsResult&)> onApply;

    BEGIN_MSG_MAP(CSettingsDialog)
        MESSAGE_HANDLER(WM_INITDIALOG, OnInitDialog)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_COMMAND, OnCommand)
        MESSAGE_HANDLER(WM_CTLCOLORDLG, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORSTATIC, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLOREDIT, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORLISTBOX, OnCtlColor)
        MESSAGE_HANDLER(WM_CTLCOLORBTN, OnCtlColor)
    END_MSG_MAP()

private:
    LRESULT OnInitDialog(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCommand(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnCtlColor(UINT, WPARAM, LPARAM, BOOL&);

    void BuildFontList();
    void FillFontCombo(int controlId, const std::wstring& selectedFamily);
    std::wstring SelectedFontFamily(int controlId) const;
    void UpdateTexts();
    std::wstring PreviewLanguageCode() const;
    void OnApplyClicked();

    std::vector<FontItem> fonts_;
    HFONT font_ = nullptr;
    HBRUSH brushBg_ = nullptr;
    HBRUSH brushInput_ = nullptr;
    bool ready_ = false;
};
