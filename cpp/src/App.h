#pragma once

#include "Preferences.h"

struct AppState
{
    EditorPreferences prefs;
    bool darkTheme = false;
    bool toolbarVisible = true;
    bool sidebarVisible = true;
    std::wstring sidebarRoot;
    std::vector<std::wstring> startupFiles;
    std::vector<std::wstring> startupFolders;
    bool startDark = false;
    bool startLight = false;
    bool startSoftware = false;
    HWND mainHwnd = nullptr;
    HINSTANCE instance = nullptr;
};

inline AppState& App()
{
    static AppState state;
    return state;
}
