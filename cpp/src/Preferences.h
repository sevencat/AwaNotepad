#pragma once

#include <string>
#include <vector>

struct EditorPreferences
{
    std::wstring fontFamily = L"Consolas";
    std::wstring uiFontFamily = L"Segoe UI";
    std::wstring language = L"zh-CN";
    float fontSize = 14.0f;
    int tabSize = 4;
    bool insertSpaces = true;
    bool darkTheme = false;
    bool wordWrap = false;
    bool showLineNumbers = true;
    bool showIndentGuides = true;
    bool showToolbar = true;
    bool showSidebar = true;
    bool singleInstance = true;
    std::wstring sidebarRoot;
    std::vector<std::wstring> recentFiles;

    static std::wstring SettingsDirectory();
    static std::wstring SettingsPath();
    static EditorPreferences Load();
    void Save() const;
    void AddRecentFile(const std::wstring& path);
    void ClearRecentFiles();

private:
    void Apply(const std::wstring& key, const std::wstring& value);
};
