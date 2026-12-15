#pragma once

#include "Document.h"

class CStatusBarView : public CWindowImpl<CStatusBarView>
{
public:
    DECLARE_WND_CLASS(L"NotepadCppStatusBar")

    BOOL Create(HWND parent);
    void SetStatus(const StatusSnapshot& status);
    void UpdateTheme();
    void UpdateFont();

    BEGIN_MSG_MAP(CStatusBarView)
        MESSAGE_HANDLER(WM_CREATE, OnCreate)
        MESSAGE_HANDLER(WM_DESTROY, OnDestroy)
        MESSAGE_HANDLER(WM_ERASEBKGND, OnEraseBkgnd)
        MESSAGE_HANDLER(WM_PAINT, OnPaint)
    END_MSG_MAP()

private:
    LRESULT OnCreate(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnDestroy(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnEraseBkgnd(UINT, WPARAM, LPARAM, BOOL&);
    LRESULT OnPaint(UINT, WPARAM, LPARAM, BOOL&);

    StatusSnapshot status_;
    HFONT font_ = nullptr;
    UINT dpi_ = 96;
};
