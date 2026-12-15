#include "common.h"
#include "TabBar.h"
#include "App.h"
#include "Theme.h"
#include "UiUtil.h"

static const int kTabBarHeightDip = 32;

BOOL CTabBar::Create(HWND parent)
{
    return CWindowImpl<CTabBar>::Create(parent, CWindow::rcDefault, nullptr,
        WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 0) != nullptr;
}

void CTabBar::RecreateFonts()
{
    if (titleFont_) ::DeleteObject(titleFont_);
    if (smallFont_) ::DeleteObject(smallFont_);
    std::wstring family = App().prefs.uiFontFamily.empty() ? L"Segoe UI" : App().prefs.uiFontFamily;
    titleFont_ = ui::CreateFontPx(family, 12, dpi_);
    smallFont_ = ui::CreateFontPx(family, 15, dpi_);
    Invalidate(FALSE);
}

LRESULT CTabBar::OnCreate(UINT, WPARAM, LPARAM, BOOL&)
{
    dpi_ = theme::DpiOf(m_hWnd);
    RecreateFonts();
    return 0;
}

LRESULT CTabBar::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    if (titleFont_) { ::DeleteObject(titleFont_); titleFont_ = nullptr; }
    if (smallFont_) { ::DeleteObject(smallFont_); smallFont_ = nullptr; }
    return 0;
}

void CTabBar::SetTabs(const std::vector<TabBarItem>& items, int activeIndex)
{
    tabs_ = items;
    active_ = activeIndex;
    if (tabs_.empty()) scrollOffset_ = 0;
    HDC hdc = ::GetDC(m_hWnd);
    ComputeLayout(hdc);
    EnsureActiveVisible(hdc);
    ComputeLayout(hdc);
    ::ReleaseDC(m_hWnd, hdc);
    Invalidate(FALSE);
}

void CTabBar::SetActive(int activeIndex)
{
    active_ = activeIndex;
    HDC hdc = ::GetDC(m_hWnd);
    EnsureActiveVisible(hdc);
    ComputeLayout(hdc);
    ::ReleaseDC(m_hWnd, hdc);
    Invalidate(FALSE);
}

void CTabBar::RefreshLanguage()
{
    RecreateFonts();
}

int CTabBar::TabWidth(HDC hdc, const TabBarItem& item) const
{
    SIZE size = ui::MeasureText(hdc, item.title, titleFont_);
    int padLeft = theme::Scale(12, dpi_);
    int padRight = theme::Scale(4, dpi_);
    int closeW = theme::Scale(22, dpi_);
    int closeGap = theme::Scale(6, dpi_);
    int dirty = item.modified ? theme::Scale(10, dpi_) : 0;
    int w = padLeft + size.cx + dirty + closeGap + closeW + padRight;
    int maxW = theme::Scale(230, dpi_);
    int minW = theme::Scale(70, dpi_);
    if (w > maxW) w = maxW;
    if (w < minW) w = minW;
    return w;
}

void CTabBar::ComputeLayout(HDC hdc)
{
    layout_.clear();
    int stripW = std::max(0, (int)AddButtonRect().left);
    int height = theme::Scale(kTabBarHeightDip, dpi_);
    int x = -scrollOffset_;
    totalWidth_ = 0;
    for (int i = 0; i < (int)tabs_.size(); ++i)
    {
        int w = TabWidth(hdc, tabs_[i]);
        totalWidth_ += w;
        Layout l;
        l.index = i;
        l.tabRect = { x, 0, x + w, height };
        int closeW = theme::Scale(22, dpi_);
        int closeH = theme::Scale(22, dpi_);
        int padRight = theme::Scale(4, dpi_);
        int closeX = l.tabRect.right - padRight - closeW;
        int closeY = (height - closeH) / 2;
        l.closeRect = { closeX, closeY, closeX + closeW, closeY + closeH };
        l.visible = (l.tabRect.right > 0 && l.tabRect.left < stripW);
        layout_.push_back(l);
        x += w;
    }
}

void CTabBar::EnsureActiveVisible(HDC hdc)
{
    if (active_ < 0 || active_ >= (int)tabs_.size()) return;
    RECT client{};
    ::GetClientRect(m_hWnd, &client);
    int stripW = std::max(0, (int)(AddButtonRect().left));
    int activeLeft = 0, activeRight = 0;
    int x = 0;
    for (int i = 0; i < (int)tabs_.size(); ++i)
    {
        int w = TabWidth(hdc, tabs_[i]);
        if (i == active_) { activeLeft = x; activeRight = x + w; break; }
        x += w;
    }
    if (activeLeft < scrollOffset_) scrollOffset_ = activeLeft;
    if (activeRight > scrollOffset_ + stripW) scrollOffset_ = activeRight - stripW;
    int total = 0;
    for (const auto& t : tabs_) total += TabWidth(hdc, t);
    int maxOffset = std::max(0, total - stripW);
    scrollOffset_ = std::clamp(scrollOffset_, 0, maxOffset);
}

RECT CTabBar::AddButtonRect() const
{
    RECT client{};
    ::GetClientRect(m_hWnd, &client);
    int w = theme::Scale(34, dpi_);
    return { client.right - w, 0, client.right, client.bottom };
}

int CTabBar::HitTest(POINT pt, bool* onClose) const
{
    if (onClose) *onClose = false;
    for (const auto& l : layout_)
    {
        if (!l.visible) continue;
        if (::PtInRect(&l.closeRect, pt))
        {
            if (onClose) *onClose = true;
            return l.index;
        }
        if (::PtInRect(&l.tabRect, pt))
        {
            return l.index;
        }
    }
    return -1;
}

void CTabBar::EnsureHoverTme()
{
    TRACKMOUSEEVENT tme{};
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = m_hWnd;
    ::TrackMouseEvent(&tme);
}

LRESULT CTabBar::OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&)
{
    return 1;
}

LRESULT CTabBar::OnSize(UINT, WPARAM, LPARAM, BOOL&)
{
    HDC hdc = ::GetDC(m_hWnd);
    ComputeLayout(hdc);
    EnsureActiveVisible(hdc);
    ComputeLayout(hdc);
    ::ReleaseDC(m_hWnd, hdc);
    Invalidate(FALSE);
    return 0;
}

LRESULT CTabBar::OnPaint(UINT, WPARAM, LPARAM, BOOL&)
{
    PAINTSTRUCT ps;
    ui::BufferedPaintDC dc(m_hWnd, ps);
    HDC hdc = dc.get();
    const ThemePalette& pal = theme::Palette();
    const RECT& rc = dc.bounds();
    ui::FillRectColor(hdc, rc, pal.tabbarBg);

    int stripRight = (int)AddButtonRect().left;
    for (const auto& l : layout_)
    {
        if (l.index < 0 || l.index >= (int)tabs_.size()) continue;
        const TabBarItem& item = tabs_[l.index];
        RECT r = l.tabRect;
        if (r.right <= 0 || r.left >= stripRight) continue;
        bool isActive = (l.index == active_);
        bool isHover = (l.index == hover_);
        COLORREF bg = isActive ? pal.tabActiveBg : (isHover ? pal.tabHover : pal.tabBg);
        if (r.left < 0) r.left = 0;
        if (r.right > stripRight) r.right = stripRight;
        if (r.right <= r.left) continue;

        ui::FillRectColor(hdc, r, bg);
        RECT sep{ l.tabRect.right - 1, l.tabRect.top + theme::Scale(6, dpi_), l.tabRect.right, l.tabRect.bottom };
        if (sep.left >= 0 && sep.right <= stripRight)
        {
            ui::FillRectColor(hdc, sep, pal.border);
        }
        if (isActive)
        {
            RECT topBar{ l.tabRect.left, 0, l.tabRect.right, theme::Scale(2, dpi_) };
            ui::FillRectColor(hdc, topBar, pal.accent);
        }

        RECT textRc = l.tabRect;
        textRc.left += theme::Scale(12, dpi_);
        textRc.right = l.closeRect.left + theme::Scale(2, dpi_) - (item.modified ? theme::Scale(8, dpi_) : 0);
        ui::DrawTextLine(hdc, item.title, textRc, isActive ? pal.tabActiveFg : pal.tabFg, titleFont_,
            DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS);
        if (item.modified)
        {
            RECT starRc = l.closeRect;
            starRc.left -= theme::Scale(10, dpi_);
            starRc.right -= theme::Scale(10, dpi_);
            ui::DrawTextLine(hdc, L"*", starRc, pal.accent, titleFont_, DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        bool closeHover = isHover && hoverClose_;
        if (closeHover)
        {
            ui::FillRectColor(hdc, l.closeRect, pal.buttonHover);
        }
        ui::DrawTextLine(hdc, L"\u00D7", l.closeRect, closeHover ? pal.fg : pal.muted, smallFont_,
            DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    // "+" add button
    RECT addRc = AddButtonRect();
    if (hoverAdd_)
    {
        ui::FillRectColor(hdc, addRc, pal.buttonHover);
    }
    ui::DrawTextLine(hdc, L"+", addRc, pal.muted, smallFont_, DT_SINGLELINE | DT_VCENTER | DT_CENTER);

    // bottom border
    RECT bottom{ rc.left, rc.bottom - 1, rc.right, rc.bottom };
    ui::FillRectColor(hdc, bottom, pal.border);
    return 0;
}

LRESULT CTabBar::OnMouseMove(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    bool closeHit = false;
    int idx = HitTest(pt, &closeHit);
    RECT addRc = AddButtonRect();
    bool onAdd = ::PtInRect(&addRc, pt) != FALSE;
    if (idx != hover_ || closeHit != hoverClose_ || onAdd != hoverAdd_)
    {
        hover_ = idx;
        hoverClose_ = closeHit;
        hoverAdd_ = onAdd;
        Invalidate(FALSE);
    }
    EnsureHoverTme();
    return 0;
}

LRESULT CTabBar::OnMouseLeave(UINT, WPARAM, LPARAM, BOOL&)
{
    if (hover_ != -1 || hoverAdd_ || hoverClose_)
    {
        hover_ = -1;
        hoverClose_ = false;
        hoverAdd_ = false;
        Invalidate(FALSE);
    }
    return 0;
}

LRESULT CTabBar::OnLButtonDown(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    bool closeHit = false;
    int idx = HitTest(pt, &closeHit);
    RECT addRc = AddButtonRect();
    pressedAdd_ = ::PtInRect(&addRc, pt) != FALSE;
    pressed_ = idx;
    pressedClose_ = closeHit;
    if (pressed_ >= 0 || pressedAdd_)
    {
        SetCapture();
    }
    return 0;
}

LRESULT CTabBar::OnLButtonUp(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    int pressed = pressed_;
    bool pressedClose = pressedClose_;
    bool pressedAdd = pressedAdd_;
    pressed_ = -1;
    pressedClose_ = false;
    pressedAdd_ = false;
    if (::GetCapture() == m_hWnd) ::ReleaseCapture();
    if (pressedAdd)
    {
        RECT addRc = AddButtonRect();
        if (::PtInRect(&addRc, pt) && onNew) onNew();
        return 0;
    }
    if (pressed < 0 || pressed >= (int)tabs_.size()) return 0;
    bool closeHit = false;
    int idx = HitTest(pt, &closeHit);
    if (idx != pressed) return 0;
    int targetId = tabs_[pressed].id;
    if (pressedClose)
    {
        if (closeHit && onClose) onClose(targetId);
    }
    else if (!closeHit)
    {
        if (onSelect) onSelect(targetId);
    }
    return 0;
}

LRESULT CTabBar::OnMButtonUp(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    bool closeHit = false;
    int idx = HitTest(pt, &closeHit);
    if (idx >= 0 && idx < (int)tabs_.size())
    {
        if (onClose) onClose(tabs_[idx].id);
    }
    return 0;
}

LRESULT CTabBar::OnLButtonDblClk(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    bool closeHit = false;
    int idx = HitTest(pt, &closeHit);
    RECT addRc = AddButtonRect();
    if (idx < 0 && !::PtInRect(&addRc, pt))
    {
        if (onNew) onNew();
    }
    return 0;
}

LRESULT CTabBar::OnMouseWheel(UINT, WPARAM wParam, LPARAM, BOOL&)
{
    int delta = GET_WHEEL_DELTA_WPARAM(wParam);
    RECT client{};
    ::GetClientRect(m_hWnd, &client);
    int stripW = std::max(0, (int)(AddButtonRect().left));
    int maxOffset = std::max(0, totalWidth_ - stripW);
    int step = theme::Scale(48, dpi_);
    scrollOffset_ = std::clamp(scrollOffset_ - (delta > 0 ? step : -step), 0, maxOffset);
    HDC hdc = ::GetDC(m_hWnd);
    ComputeLayout(hdc);
    ::ReleaseDC(m_hWnd, hdc);
    Invalidate(FALSE);
    return 0;
}
