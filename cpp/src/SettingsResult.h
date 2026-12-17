#pragma once

#include <string>

struct SettingsResult
{
    std::wstring uiFontFamily;
    std::wstring editorFontFamily;
    float fontSize = 14.0f;
    int tabSize = 4;
    std::wstring language;
    bool insertSpaces = true;
    bool wordWrap = false;
    bool showLineNumbers = true;
    bool showIndentGuides = true;
    bool showToolbar = true;
    bool darkTheme = false;
    bool singleInstance = true;
    bool fileContextMenu = false;
    bool folderContextMenu = false;
};
