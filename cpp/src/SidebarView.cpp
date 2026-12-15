#include "common.h"
#include "SidebarView.h"
#include "App.h"
#include "Localization.h"
#include "Theme.h"
#include "UiUtil.h"
#include "Util.h"

#include <shlobj.h>

static const int kSidebarHeaderHeightDip = 32;

BOOL CSidebarView::Create(HWND parent)
{
    return CWindowImpl<CSidebarView>::Create(parent, CWindow::rcDefault, nullptr,
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0) != nullptr;
}

LRESULT CSidebarView::OnCreate(UINT, WPARAM, LPARAM, BOOL&)
{
    dpi_ = theme::DpiOf(m_hWnd);
    UpdateFont();

    // Obtain the system small image list exactly like WTLExplorer's InitViews().
    CShellItemIDList desktopPidl;
    ::SHGetSpecialFolderLocation(m_hWnd, CSIDL_DESKTOP, &desktopPidl.m_pidl);
    SHFILEINFOW sfi{};
    HIMAGELIST hImageListSmall = nullptr;
    if (!desktopPidl.IsNull())
    {
        hImageListSmall = (HIMAGELIST)::SHGetFileInfoW((LPCWSTR)desktopPidl.m_pidl, 0, &sfi, sizeof(sfi),
            SHGFI_PIDL | SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
    }
    if (hImageListSmall == nullptr)
    {
        hImageListSmall = (HIMAGELIST)::SHGetFileInfoW(L"folder", FILE_ATTRIBUTE_DIRECTORY, &sfi, sizeof(sfi),
            SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_USEFILEATTRIBUTES);
    }
    imageList_ = hImageListSmall;

    // Standard WTLExplorer tree styles: TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS are required
    // for the expand/collapse glyphs to be displayed.
    tree_.Create(m_hWnd, CWindow::rcDefault, nullptr,
        WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN |
            TVS_HASLINES | TVS_LINESATROOT | TVS_HASBUTTONS | TVS_SHOWSELALWAYS | TVS_FULLROWSELECT | WS_TABSTOP,
        0);
    if (tree_.IsWindow())
    {
        if (imageList_ != nullptr)
        {
            tree_.SetImageList(imageList_, TVSIL_NORMAL);
        }
        if (uiFont_ != nullptr)
        {
            tree_.SetFont(uiFont_, TRUE);
        }
    }
    UpdateTheme();
    SetRoot(App().sidebarRoot);
    return 0;
}

LRESULT CSidebarView::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    ClearItems();
    if (tree_.IsWindow())
    {
        tree_.DestroyWindow();
    }
    if (uiFont_) { ::DeleteObject(uiFont_); uiFont_ = nullptr; }
    if (iconFont_) { ::DeleteObject(iconFont_); iconFont_ = nullptr; }
    return 0;
}

void CSidebarView::UpdateFont()
{
    if (uiFont_) { ::DeleteObject(uiFont_); uiFont_ = nullptr; }
    if (iconFont_) { ::DeleteObject(iconFont_); iconFont_ = nullptr; }
    std::wstring family = App().prefs.uiFontFamily.empty() ? L"Segoe UI" : App().prefs.uiFontFamily;
    uiFont_ = ui::CreateFontPx(family, 12, dpi_);
    iconFont_ = ui::CreateIconFont(14, dpi_);
    if (tree_.IsWindow())
    {
        tree_.SetFont(uiFont_, TRUE);
    }
    Invalidate(FALSE);
}

void CSidebarView::UpdateTheme()
{
    if (tree_.IsWindow())
    {
        // Same themed tree setup as WTLExplorer: system image list + standard Explorer theme.
        // Note: TVM_SETBKCOLOR expects a real COLORREF (CLR_DEFAULT is not valid here).
        const ThemePalette& pal = theme::Palette();
        ::SetWindowTheme(tree_.m_hWnd, theme::IsDark() ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        if (theme::IsDark())
        {
            ::SendMessageW(tree_.m_hWnd, TVM_SETBKCOLOR, 0, (LPARAM)pal.toolbarBg);
            ::SendMessageW(tree_.m_hWnd, TVM_SETTEXTCOLOR, 0, (LPARAM)pal.fg);
        }
        else
        {
            ::SendMessageW(tree_.m_hWnd, TVM_SETBKCOLOR, 0, (LPARAM)pal.toolbarBg);
            ::SendMessageW(tree_.m_hWnd, TVM_SETTEXTCOLOR, 0, (LPARAM)pal.fg);
        }
    }
    Invalidate(FALSE);
}

RECT CSidebarView::HeaderRect() const
{
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    rc.bottom = theme::Scale(kSidebarHeaderHeightDip, dpi_);
    return rc;
}

RECT CSidebarView::HeaderButtonRect(int index) const
{
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    int headerH = theme::Scale(kSidebarHeaderHeightDip, dpi_);
    int btn = theme::Scale(24, dpi_);
    int margin = theme::Scale(2, dpi_);
    int right = rc.right - theme::Scale(4, dpi_);
    int x = right - (2 - index) * (btn + margin);
    int y = (headerH - btn) / 2;
    return { x, y, x + btn, y + btn };
}

RECT CSidebarView::EmptyButtonRect() const
{
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    int top = theme::Scale(kSidebarHeaderHeightDip, dpi_) + theme::Scale(44, dpi_);
    int w = theme::Scale(110, dpi_);
    int h = theme::Scale(28, dpi_);
    int left = theme::Scale(12, dpi_);
    return { left, top, left + w, top + h };
}

bool CSidebarView::HasValidRoot() const
{
    return !root_.empty() && util::DirectoryExists(root_);
}

void CSidebarView::SetRoot(const std::wstring& root)
{
    std::wstring full = root.empty() ? L"" : util::FullPath(root);
    if (!full.empty() && !util::DirectoryExists(full))
    {
        full.clear();
    }
    root_ = full;
    RebuildTree();
}

void CSidebarView::Refresh()
{
    RebuildTree();
}

void CSidebarView::ClearItems()
{
    if (tree_.IsWindow())
    {
        tree_.DeleteAllItems();
    }
    for (TVITEMDATA* data : items_)
    {
        delete data;
    }
    items_.clear();
}

void CSidebarView::RebuildTree()
{
    ClearItems();
    rootPidl_.Attach(nullptr);
    if (HasValidRoot())
    {
        LPITEMIDLIST pidl = nullptr;
        if (SUCCEEDED(::SHParseDisplayName(root_.c_str(), nullptr, &pidl, 0, nullptr)) && pidl != nullptr)
        {
            rootPidl_.Attach(pidl);
            CComPtr<IShellFolder> desktop;
            if (SUCCEEDED(::SHGetDesktopFolder(&desktop)) && desktop)
            {
                CComPtr<IShellFolder> rootFolder;
                if (SUCCEEDED(desktop->BindToObject(rootPidl_.m_pidl, nullptr, IID_IShellFolder, (void**)&rootFolder)) && rootFolder)
                {
                    FillTreeView(rootFolder, rootPidl_.m_pidl, TVI_ROOT);
                    SortChildren(TVI_ROOT);
                }
            }
        }
    }
    LayoutTree();
    Invalidate(FALSE);
}

void CSidebarView::FillTreeView(IShellFolder* folder, LPCITEMIDLIST parentFq, HTREEITEM parentItem)
{
    if (folder == nullptr || !tree_.IsWindow()) return;
    CComPtr<IEnumIDList> enumList;
    if (FAILED(folder->EnumObjects(m_hWnd, SHCONTF_FOLDERS | SHCONTF_NONFOLDERS, &enumList)) || !enumList)
    {
        return;
    }

    LPITEMIDLIST relPidl = nullptr;
    ULONG fetched = 0;
    wchar_t nameBuf[MAX_PATH] = {};
    while (enumList->Next(1, &relPidl, &fetched) == S_OK)
    {
        CShellItemIDList lpi(relPidl);
        relPidl = nullptr;
        if (lpi.IsNull()) continue;

        ULONG attrs = SFGAO_FOLDER | SFGAO_HASSUBFOLDER;
        folder->GetAttributesOf(1, (LPCITEMIDLIST*)&lpi.m_pidl, &attrs);
        bool isFolder = (attrs & SFGAO_FOLDER) != 0;

        std::wstring displayName;
        if (!shellMgr_.GetName(folder, lpi.m_pidl, SHGDN_NORMAL, displayName))
        {
            continue;
        }
        nameBuf[0] = 0;
        wcsncpy_s(nameBuf, displayName.c_str(), _TRUNCATE);

        auto* data = new TVITEMDATA();
        data->spParentFolder = folder;
        data->lpi.Attach(shellMgr_.CopyITEMID(lpi.m_pidl));
        data->lpifq.Attach(shellMgr_.ConcatPidls(parentFq, lpi.m_pidl));
        data->name = displayName;
        data->isFolder = isFolder;

        TVITEMW tvi{};
        tvi.mask = TVIF_TEXT | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_PARAM;
        tvi.pszText = nameBuf;
        tvi.cchTextMax = MAX_PATH;
        tvi.lParam = (LPARAM)data;
        shellMgr_.GetNormalAndSelectedIcons(data->lpifq.m_pidl, &tvi);
        if (isFolder)
        {
            // The tree lists both files and folders, so SFGAO_HASSUBFOLDER is not enough to decide
            // whether an expand button is needed (files-only folders would lose it). Mark every
            // folder as expandable; OnTVItemExpanding clears the button if the folder turns out empty.
            tvi.mask |= TVIF_CHILDREN;
            tvi.cChildren = 1;
        }

        TVINSERTSTRUCTW tvins{};
        tvins.item = tvi;
        tvins.hInsertAfter = TVI_LAST;
        tvins.hParent = parentItem;
        HTREEITEM item = tree_.InsertItem(&tvins);
        if (item != nullptr)
        {
            items_.insert(data);
        }
        else
        {
            delete data;
        }
    }
    if (relPidl != nullptr)
    {
        ::CoTaskMemFree(relPidl);
    }
}

void CSidebarView::SortChildren(HTREEITEM parentItem)
{
    if (!tree_.IsWindow()) return;
    TVSORTCB sort{};
    sort.hParent = parentItem;
    sort.lpfnCompare = &CSidebarView::CompareProc;
    sort.lParam = 0;
    tree_.SendMessage(TVM_SORTCHILDRENCB, 0, (LPARAM)&sort);
}

int CALLBACK CSidebarView::CompareProc(LPARAM lParam1, LPARAM lParam2, LPARAM)
{
    auto* a = (TVITEMDATA*)lParam1;
    auto* b = (TVITEMDATA*)lParam2;
    if (a == nullptr || b == nullptr) return 0;
    if (a->isFolder != b->isFolder)
    {
        return a->isFolder ? -1 : 1;
    }
    return _wcsicmp(a->name.c_str(), b->name.c_str());
}

void CSidebarView::LayoutTree()
{
    if (!tree_.IsWindow()) return;
    RECT rc{};
    ::GetClientRect(m_hWnd, &rc);
    int headerH = theme::Scale(kSidebarHeaderHeightDip, dpi_);
    int rootLabelH = theme::Scale(24, dpi_);
    int top = headerH + rootLabelH;
    bool show = HasValidRoot();
    ::ShowWindow(tree_.m_hWnd, show ? SW_SHOW : SW_HIDE);
    if (show)
    {
        ::SetWindowPos(tree_.m_hWnd, nullptr, 0, top, rc.right - rc.left, std::max(0, (int)(rc.bottom - top)),
            SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

LRESULT CSidebarView::OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&)
{
    return 1;
}

LRESULT CSidebarView::OnSize(UINT, WPARAM, LPARAM, BOOL&)
{
    LayoutTree();
    Invalidate(FALSE);
    return 0;
}

LRESULT CSidebarView::OnPaint(UINT, WPARAM, LPARAM, BOOL&)
{
    PAINTSTRUCT ps;
    ui::BufferedPaintDC dc(m_hWnd, ps);
    HDC hdc = dc.get();
    const ThemePalette& pal = theme::Palette();
    const RECT& rc = dc.bounds();
    ui::FillRectColor(hdc, rc, pal.toolbarBg);
    RECT rightBorder{ rc.right - 1, rc.top, rc.right, rc.bottom };
    ui::FillRectColor(hdc, rightBorder, pal.border);

    int headerH = theme::Scale(kSidebarHeaderHeightDip, dpi_);
    RECT titleRc{ theme::Scale(10, dpi_), 0, rc.right - theme::Scale(60, dpi_), headerH };
    ui::DrawTextLine(hdc, loc::T(L"sidebar.title"), titleRc, pal.fg, uiFont_,
        DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    RECT headerBorder{ 0, headerH - 1, rc.right, headerH };
    ui::FillRectColor(hdc, headerBorder, pal.border);

    for (int i = 0; i < 2; ++i)
    {
        RECT r = HeaderButtonRect(i);
        if (i == hoverButton_)
        {
            ui::FillRectColor(hdc, r, pal.buttonHover);
        }
        const wchar_t* glyph = (i == 0) ? L"\uE838" : L"\uE72C";
        ui::DrawGlyph(hdc, glyph, r, pal.muted, iconFont_);
    }

    if (HasValidRoot())
    {
        std::wstring title = util::FileName(root_);
        if (title.empty()) title = root_;
        RECT rootRc{ theme::Scale(10, dpi_), headerH, rc.right - theme::Scale(8, dpi_), headerH + theme::Scale(24, dpi_) };
        ui::DrawTextLine(hdc, title, rootRc, pal.muted, uiFont_,
            DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
    }
    else
    {
        RECT emptyRc{ theme::Scale(12, dpi_), headerH + theme::Scale(16, dpi_), rc.right - theme::Scale(12, dpi_), headerH + theme::Scale(36, dpi_) };
        ui::DrawTextLine(hdc, loc::T(L"sidebar.empty"), emptyRc, pal.muted, uiFont_,
            DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        RECT btn = EmptyButtonRect();
        ui::FillRectColor(hdc, btn, hoverEmptyButton_ ? pal.buttonActive : pal.accent);
        ui::DrawTextLine(hdc, loc::T(L"sidebar.openFolder"), btn, RGB(255, 255, 255), uiFont_,
            DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }
    return 0;
}

LRESULT CSidebarView::OnMouseMove(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    int btn = -1;
    for (int i = 0; i < 2; ++i)
    {
        RECT r = HeaderButtonRect(i);
        if (::PtInRect(&r, pt)) { btn = i; break; }
    }
    bool emptyHover = false;
    if (!HasValidRoot())
    {
        RECT r = EmptyButtonRect();
        emptyHover = ::PtInRect(&r, pt) != FALSE;
    }
    if (btn != hoverButton_ || emptyHover != hoverEmptyButton_)
    {
        hoverButton_ = btn;
        hoverEmptyButton_ = emptyHover;
        Invalidate(FALSE);
    }
    TRACKMOUSEEVENT tme{};
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = m_hWnd;
    ::TrackMouseEvent(&tme);
    return 0;
}

LRESULT CSidebarView::OnMouseLeave(UINT, WPARAM, LPARAM, BOOL&)
{
    if (hoverButton_ != -1 || hoverEmptyButton_)
    {
        hoverButton_ = -1;
        hoverEmptyButton_ = false;
        Invalidate(FALSE);
    }
    return 0;
}

LRESULT CSidebarView::OnLButtonDown(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    for (int i = 0; i < 2; ++i)
    {
        RECT r = HeaderButtonRect(i);
        if (::PtInRect(&r, pt))
        {
            if (i == 0)
            {
                if (onOpenFolder) onOpenFolder();
            }
            else
            {
                Refresh();
            }
            return 0;
        }
    }
    if (!HasValidRoot())
    {
        RECT r = EmptyButtonRect();
        if (::PtInRect(&r, pt))
        {
            if (onOpenFolder) onOpenFolder();
            return 0;
        }
    }
    return 0;
}

LRESULT CSidebarView::OnTVSelChanged(LPNMHDR pnmh)
{
    if (pnmh == nullptr || pnmh->hwndFrom != tree_.m_hWnd)
    {
        return 0;
    }
    auto* info = (LPNMTREEVIEWW)pnmh;
    auto* data = (TVITEMDATA*)info->itemNew.lParam;
    if (data == nullptr || data->isFolder)
    {
        return 0;
    }
    std::wstring path;
    if (shellMgr_.GetName(data->spParentFolder, data->lpi.m_pidl, SHGDN_FORPARSING, path) && !path.empty())
    {
        if (onOpenFile) onOpenFile(path);
    }
    return 0;
}

LRESULT CSidebarView::OnTVItemExpanding(LPNMHDR pnmh)
{
    if (pnmh == nullptr || pnmh->hwndFrom != tree_.m_hWnd)
    {
        return 0;
    }
    auto* info = (LPNMTREEVIEWW)pnmh;
    if ((info->itemNew.state & TVIS_EXPANDEDONCE) != 0)
    {
        return 0;
    }
    auto* data = (TVITEMDATA*)info->itemNew.lParam;
    if (data == nullptr || !data->isFolder)
    {
        return 0;
    }
    CComPtr<IShellFolder> subFolder;
    if (FAILED(data->spParentFolder->BindToObject(data->lpi.m_pidl, nullptr, IID_IShellFolder, (void**)&subFolder)) || !subFolder)
    {
        return 0;
    }
    FillTreeView(subFolder, data->lpifq.m_pidl, info->itemNew.hItem);
    SortChildren(info->itemNew.hItem);
    if (tree_.GetChildItem(info->itemNew.hItem) == nullptr)
    {
        TVITEMW tvi{};
        tvi.mask = TVIF_CHILDREN;
        tvi.hItem = info->itemNew.hItem;
        tvi.cChildren = 0;
        tree_.SetItem(&tvi);
    }
    return 0;
}

LRESULT CSidebarView::OnTVDeleteItem(LPNMHDR pnmh)
{
    if (pnmh == nullptr) return 0;
    auto* info = (LPNMTREEVIEWW)pnmh;
    auto* data = (TVITEMDATA*)info->itemOld.lParam;
    if (data != nullptr)
    {
        auto it = items_.find(data);
        if (it != items_.end())
        {
            items_.erase(it);
            delete data;
        }
    }
    return 0;
}

LRESULT CSidebarView::OnTVItemDblClk(LPNMHDR pnmh)
{
    if (pnmh == nullptr || pnmh->hwndFrom != tree_.m_hWnd)
    {
        return 0;
    }
    HTREEITEM selected = tree_.GetSelectedItem();
    if (selected == nullptr) return 0;
    TVITEMW tvi{};
    tvi.mask = TVIF_PARAM;
    tvi.hItem = selected;
    if (!tree_.GetItem(&tvi)) return 0;
    auto* data = (TVITEMDATA*)tvi.lParam;
    if (data != nullptr && data->isFolder)
    {
        tree_.Expand(selected, TVE_TOGGLE);
    }
    return 0;
}
