#pragma once

#include "common.h"
#include "ShellMgr.h"
#include <functional>
#include <string>
#include <unordered_set>

// Left-hand file tree. Uses the same WTL shell idiom as the official WTLExplorer sample:
// IShellFolder enumeration with PIDLs, SHGetFileInfo system icons and WTL notification handlers.
class CSidebarView : public CWindowImpl<CSidebarView>
{
public:
    DECLARE_WND_CLASS(L"NotepadCppSidebar")

    BOOL Create(HWND parent);

    std::function<void()> onOpenFolder;
    std::function<void(const std::wstring&)> onOpenFile;

    void SetRoot(const std::wstring& root);
    const std::wstring& Root() const { return root_; }
    void Refresh();
    void UpdateTheme();
    void UpdateFont();

    BEGIN_MSG_MAP(CSidebarView)
        MESSAGE_HANDLER(WM_CREATE, OnCreate)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT, OnPaint)
        MESSAGE_HANDLER(WM_SIZE, OnSize)
        MESSAGE_HANDLER(WM_MOUSEMOVE, OnMouseMove)
        MESSAGE_HANDLER(WM_MOUSELEAVE, OnMouseLeave)
        MESSAGE_HANDLER(WM_LBUTTONDOWN, OnLButtonDown)
        NOTIFY_CODE_HANDLER_EX(TVN_SELCHANGED, OnTVSelChanged)
        NOTIFY_CODE_HANDLER_EX(TVN_ITEMEXPANDING, OnTVItemExpanding)
        NOTIFY_CODE_HANDLER_EX(TVN_DELETEITEM, OnTVDeleteItem)
        NOTIFY_CODE_HANDLER_EX(NM_DBLCLK, OnTVItemDblClk)
    END_MSG_MAP()

private:
    LRESULT OnCreate(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnPaint(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnSize(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMouseMove(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMouseLeave(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnLButtonDown(UINT, WPARAM, LPARAM, BOOL&);

    LRESULT OnTVSelChanged(LPNMHDR pnmh);
    LRESULT OnTVItemExpanding(LPNMHDR pnmh);
    LRESULT OnTVDeleteItem(LPNMHDR pnmh);
    LRESULT OnTVItemDblClk(LPNMHDR pnmh);

    void RebuildTree();
    void ClearItems();
    void FillTreeView(IShellFolder* folder, LPCITEMIDLIST parentFq, HTREEITEM parentItem);
    void SortChildren(HTREEITEM parentItem);
    static int CALLBACK CompareProc(LPARAM lParam1, LPARAM lParam2, LPARAM lParamSort);

    RECT HeaderRect() const;
    RECT HeaderButtonRect(int index) const; // 0 = open folder, 1 = refresh
    RECT EmptyButtonRect() const;
    bool HasValidRoot() const;
    void LayoutTree();

    CTreeViewCtrlEx tree_;
    CShellMgr shellMgr_;
    HIMAGELIST imageList_ = nullptr;
    CShellItemIDList rootPidl_;
    std::unordered_set<TVITEMDATA*> items_;
    std::wstring root_;
    HFONT uiFont_ = nullptr;
    HFONT iconFont_ = nullptr;
    UINT dpi_ = 96;
    int hoverButton_ = -1;
    bool hoverEmptyButton_ = false;
};
