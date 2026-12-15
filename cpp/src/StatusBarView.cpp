#include "common.h"
#include "StatusBarView.h"
#include "App.h"
#include "Theme.h"
#include "UiUtil.h"

BOOL CStatusBarView::Create(HWND parent)
{
    return CWindowImpl<CStatusBarView>::Create(parent, CWindow::rcDefault, nullptr,
        WS_CHILD | WS_VISIBLE, 0) != nullptr;
}

LRESULT CStatusBarView::OnCreate(UINT, WPARAM, LPARAM, BOOL&)
{
    dpi_ = theme::DpiOf(m_hWnd);
    UpdateFont();
    return 0;
}

LRESULT CStatusBarView::OnDestroy(UINT, WPARAM, LPARAM, BOOL&)
{
    if (font_) { ::DeleteObject(font_); font_ = nullptr; }
    return 0;
}

void CStatusBarView::UpdateFont()
{
    if (font_) { ::DeleteObject(font_); font_ = nullptr; }
    std::wstring family = App().prefs.uiFontFamily.empty() ? L"Segoe UI" : App().prefs.uiFontFamily;
    font_ = ui::CreateFontPx(family, 12, dpi_);
    Invalidate(FALSE);
}

void CStatusBarView::UpdateTheme()
{
    Invalidate(FALSE);
}

void CStatusBarView::SetStatus(const StatusSnapshot& status)
{
    status_ = status;
    Invalidate(FALSE);
}

LRESULT CStatusBarView::OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&)
{
    return 1;
}

LRESULT CStatusBarView::OnPaint(UINT, WPARAM, LPARAM, BOOL&)
{
    PAINTSTRUCT ps;
    ui::BufferedPaintDC dc(m_hWnd, ps);
    HDC hdc = dc.get();
    const ThemePalette& pal = theme::Palette();
    const RECT& rc = dc.bounds();
    ui::FillRectColor(hdc, rc, pal.statusBg);
    RECT topBorder{ rc.left, rc.top, rc.right, rc.top + 1 };
    ui::FillRectColor(hdc, topBorder, pal.border);

    int pad = theme::Scale(10, dpi_);
    int gap = theme::Scale(12, dpi_);
    int textH = rc.bottom - rc.top;
    UINT flags = DT_SINGLELINE | DT_VCENTER | DT_LEFT;

    // Left side: position, doc info.
    int x = pad;
    auto drawLeft = [&](const std::wstring& text) {
        if (text.empty()) return;
        SIZE sz = ui::MeasureText(hdc, text, font_);
        RECT r{ x, 0, x + sz.cx + 2, textH };
        ui::DrawTextLine(hdc, text, r, pal.statusFg, font_, flags);
        x += sz.cx + gap;
    };
    drawLeft(status_.position);
    drawLeft(status_.docInfo);

    // Right side: mode, eol, encoding, language (right-aligned, language rightmost).
    std::vector<std::wstring> rightParts = { status_.mode, status_.eol, status_.encoding, status_.language };
    int rightX = rc.right - pad;
    for (auto it = rightParts.rbegin(); it != rightParts.rend(); ++it)
    {
        if (it->empty()) continue;
        SIZE sz = ui::MeasureText(hdc, *it, font_);
        RECT r{ rightX - sz.cx - 2, 0, rightX, textH };
        ui::DrawTextLine(hdc, *it, r, pal.statusFg, font_, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        rightX -= sz.cx + gap;
    }
    return 0;
}
