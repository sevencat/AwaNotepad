#pragma once

#include <vector>
#include <string>
#include <functional>

class CToolbarBar : public CWindowImpl<CToolbarBar>
{
public:
    DECLARE_WND_CLASS(L"NotepadCppToolbar")

    BOOL Create(HWND parent);

    BEGIN_MSG_MAP(CToolbarBar)
        MESSAGE_HANDLER(WM_CREATE, OnCreate)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT, OnPaint)
        MESSAGE_HANDLER(WM_MOUSEMOVE, OnMouseMove)
        MESSAGE_HANDLER(WM_LBUTTONDOWN, OnLButtonDown)
        MESSAGE_HANDLER(WM_LBUTTONUP, OnLButtonUp)
        MESSAGE_HANDLER(WM_MOUSELEAVE, OnMouseLeave)
    END_MSG_MAP()

    void RefreshTooltips();

private:
    struct Button
    {
        int commandId = 0;
        const wchar_t* glyph = nullptr;
        const wchar_t* tooltipKey = nullptr;
    };

    LRESULT OnCreate(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnPaint(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMouseMove(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnLButtonDown(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnLButtonUp(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMouseLeave(UINT, WPARAM, LPARAM, BOOL&);

    const std::vector<Button>& Buttons() const;
    RECT ButtonRect(int index) const;
    int HitTest(POINT pt) const;

    HFONT iconFont_ = nullptr;
    HWND tipHwnd_ = nullptr;
    std::vector<std::wstring> tooltipTexts_;
    int hover_ = -1;
    int pressed_ = -1;
    UINT dpi_ = 96;
};
