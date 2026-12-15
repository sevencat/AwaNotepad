#include "common.h"
#include "ToolbarBar.h"
#include "Localization.h"
#include "Resource.h"
#include "Theme.h"
#include "UiUtil.h"

BOOL CToolbarBar::Create(HWND parent)
{
    return CWindowImpl<CToolbarBar>::Create(parent, CWindow::rcDefault, nullptr, WS_CHILD | WS_VISIBLE, 0) != nullptr;
}

const std::vector<CToolbarBar::Button>& CToolbarBar::Buttons() const
{
    static const std::vector<Button> buttons = {
        { IDM_FILE_NEW, L"\uE710", L"toolbar.newTab" },
        { IDM_FILE_OPEN, L"\uE8E5", L"toolbar.open" },
        { IDM_FILE_OPEN_FOLDER, L"\uE838", L"toolbar.openFolder" },
        { IDM_VIEW_SIDEBAR, L"\uE700", L"toolbar.sidebar" },
        { IDM_FILE_SAVE, L"\uE74E", L"toolbar.save" },
        { IDM_EDIT_UNDO, L"\uE7A7", L"toolbar.undo" },
        { IDM_EDIT_REDO, L"\uE7A6", L"toolbar.redo" },
        { IDM_EDIT_CUT, L"\uE8C6", L"toolbar.cut" },
        { IDM_EDIT_COPY, L"\uE8C8", L"toolbar.copy" },
        { IDM_EDIT_PASTE, L"\uE77F", L"toolbar.paste" },
        { IDM_SEARCH_FIND, L"\uE721", L"toolbar.find" },
        { IDM_SEARCH_REPLACE, L"\uE8AB", L"toolbar.replace" },
        { IDM_VIEW_WRAP, L"\uE8A9", L"toolbar.wordWrap" },
        { IDM_SEARCH_GOTO, L"\uE8B7", L"toolbar.goToLine" },
        { IDM_VIEW_DARK, L"\uE708", L"toolbar.toggleTheme" },
        { IDM_VIEW_SETTINGS, L"\uE713", L"toolbar.settings" },
    };
    return buttons;
}

LRESULT CToolbarBar::OnCreate(UINT, WPARAM, LPARAM, BOOL&)
{
    dpi_ = theme::DpiOf(m_hWnd);
    iconFont_ = ui::CreateIconFont(16, dpi_);
    RefreshTooltips();
    return 0;
}

LRESULT CToolbarBar::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    if (tipHwnd_)
    {
        ::DestroyWindow(tipHwnd_);
        tipHwnd_ = nullptr;
    }
    if (iconFont_)
    {
        ::DeleteObject(iconFont_);
        iconFont_ = nullptr;
    }
    return 0;
}

void CToolbarBar::RefreshTooltips()
{
    if (tipHwnd_)
    {
        ::DestroyWindow(tipHwnd_);
        tipHwnd_ = nullptr;
    }
    tooltipTexts_.clear();
    tipHwnd_ = ::CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr,
        WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT,
        m_hWnd, nullptr, _Module.GetModuleInstance(), nullptr);
    if (!tipHwnd_) return;
    const auto& buttons = Buttons();
    tooltipTexts_.reserve(buttons.size());
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        tooltipTexts_.push_back(loc::T(buttons[i].tooltipKey));
    }
    ::SendMessageW(tipHwnd_, TTM_SETMAXTIPWIDTH, 0, 600);
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        TOOLINFOW ti{};
        ti.cbSize = sizeof(ti);
        ti.uFlags = TTF_SUBCLASS;
        ti.hwnd = m_hWnd;
        ti.uId = (UINT)i + 1;
        ti.lpszText = tooltipTexts_[i].data();
        ti.rect = ButtonRect((int)i);
        ::SendMessageW(tipHwnd_, TTM_ADDTOOLW, 0, (LPARAM)&ti);
    }
}

RECT CToolbarBar::ButtonRect(int index) const
{
    RECT rc{};
    const auto& buttons = Buttons();
    int x = theme::Scale(6, dpi_);
    int btn = theme::Scale(32, dpi_);
    for (int i = 0; i < (int)buttons.size(); ++i)
    {
        RECT r{ x, 0, x + btn, theme::Scale(36, dpi_) };
        if (i == index)
        {
            return r;
        }
        x += btn;
    }
    rc = { 0, 0, 0, 0 };
    return rc;
}

int CToolbarBar::HitTest(POINT pt) const
{
    int n = (int)Buttons().size();
    for (int i = 0; i < n; ++i)
    {
        RECT rc = ButtonRect(i);
        if (::PtInRect(&rc, pt)) return i;
    }
    return -1;
}

LRESULT CToolbarBar::OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&)
{
    return 1;
}

LRESULT CToolbarBar::OnPaint(UINT, WPARAM, LPARAM, BOOL&)
{
    PAINTSTRUCT ps;
    ui::BufferedPaintDC dc(m_hWnd, ps);
    HDC hdc = dc.get();
    const ThemePalette& pal = theme::Palette();
    const RECT& rc = dc.bounds();
    ui::FillRectColor(hdc, rc, pal.toolbarBg);
    RECT bottom{ rc.left, rc.bottom - 1, rc.right, rc.bottom };
    ui::FillRectColor(hdc, bottom, pal.toolbarBorder);

    const auto& buttons = Buttons();
    int btnSize = theme::Scale(28, dpi_);
    for (int i = 0; i < (int)buttons.size(); ++i)
    {
        RECT r = ButtonRect(i);
        int cx = (r.left + r.right) / 2;
        int cy = (r.top + r.bottom) / 2;
        RECT inner{ cx - btnSize / 2, cy - btnSize / 2, cx + btnSize / 2, cy + btnSize / 2 };
        if (i == pressed_)
        {
            ui::FillRectColor(hdc, inner, pal.buttonActive);
        }
        else if (i == hover_)
        {
            ui::FillRectColor(hdc, inner, pal.buttonHover);
        }
        ui::DrawGlyph(hdc, buttons[i].glyph, inner, pal.fg, iconFont_);
    }
    return 0;
}

LRESULT CToolbarBar::OnMouseMove(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    int idx = HitTest(pt);
    if (idx != hover_)
    {
        hover_ = idx;
        Invalidate(FALSE);
    }
    TRACKMOUSEEVENT tme{};
    tme.cbSize = sizeof(tme);
    tme.dwFlags = TME_LEAVE;
    tme.hwndTrack = m_hWnd;
    ::TrackMouseEvent(&tme);
    return 0;
}

LRESULT CToolbarBar::OnLButtonDown(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    pressed_ = HitTest(pt);
    if (pressed_ >= 0)
    {
        SetCapture();
        Invalidate(FALSE);
    }
    return 0;
}

LRESULT CToolbarBar::OnLButtonUp(UINT, WPARAM, LPARAM lParam, BOOL&)
{
    if (pressed_ < 0) return 0;
    POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
    int idx = HitTest(pt);
    int pressed = pressed_;
    pressed_ = -1;
    if (::GetCapture() == m_hWnd) ::ReleaseCapture();
    Invalidate(FALSE);
    if (idx == pressed)
    {
        ::SendMessageW(::GetParent(m_hWnd), WM_COMMAND, (WPARAM)Buttons()[pressed].commandId, 0);
    }
    return 0;
}

LRESULT CToolbarBar::OnMouseLeave(UINT, WPARAM, LPARAM, BOOL&)
{
    if (hover_ != -1)
    {
        hover_ = -1;
        Invalidate(FALSE);
    }
    return 0;
}
