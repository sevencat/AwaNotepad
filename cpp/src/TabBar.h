#pragma once

#include <vector>
#include <string>
#include <functional>

struct TabBarItem
{
    int id = 0;
    std::wstring title;
    bool modified = false;
};

class CTabBar : public CWindowImpl<CTabBar>
{
public:
    DECLARE_WND_CLASS(L"NotepadCppTabBar")

    BOOL Create(HWND parent);

    std::function<void(int)> onSelect;
    std::function<void(int)> onClose;
    std::function<void()> onNew;

    void SetTabs(const std::vector<TabBarItem>& items, int activeIndex);
    void SetActive(int activeIndex);
    void RefreshLanguage();
    void RecreateFonts();

    BEGIN_MSG_MAP(CTabBar)
        MESSAGE_HANDLER(WM_CREATE, OnCreate)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT, OnPaint)
        MESSAGE_HANDLER(WM_SIZE, OnSize)
        MESSAGE_HANDLER(WM_MOUSEMOVE, OnMouseMove)
        MESSAGE_HANDLER(WM_MOUSELEAVE, OnMouseLeave)
        MESSAGE_HANDLER(WM_LBUTTONDOWN, OnLButtonDown)
        MESSAGE_HANDLER(WM_LBUTTONUP, OnLButtonUp)
        MESSAGE_HANDLER(WM_MBUTTONUP, OnMButtonUp)
        MESSAGE_HANDLER(WM_LBUTTONDBLCLK, OnLButtonDblClk)
        MESSAGE_HANDLER(WM_MOUSEWHEEL, OnMouseWheel)
    END_MSG_MAP()

private:
    struct Layout
    {
        RECT tabRect{};
        RECT closeRect{};
        bool visible = false;
        int index = -1;
    };

    LRESULT OnCreate(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnPaint(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnSize(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMouseMove(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMouseLeave(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnLButtonDown(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnLButtonUp(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMButtonUp(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnLButtonDblClk(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnMouseWheel(UINT, WPARAM, LPARAM, BOOL&);

    void ComputeLayout(HDC hdc);
    int HitTest(POINT pt, bool* onClose = nullptr) const;
    RECT AddButtonRect() const;
    int TabWidth(HDC hdc, const TabBarItem& item) const;
    void EnsureActiveVisible(HDC hdc);
    void EnsureHoverTme();

    std::vector<TabBarItem> tabs_;
    std::vector<Layout> layout_;
    int active_ = -1;
    int hover_ = -1;
    bool hoverClose_ = false;
    bool hoverAdd_ = false;
    int pressed_ = -1;
    bool pressedClose_ = false;
    bool pressedAdd_ = false;
    int scrollOffset_ = 0;
    int totalWidth_ = 0;

    HFONT titleFont_ = nullptr;
    HFONT smallFont_ = nullptr;
    UINT dpi_ = 96;
};
