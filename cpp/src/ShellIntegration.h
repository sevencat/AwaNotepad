#pragma once

#include <string>

namespace shell
{
    std::wstring ExecutablePath();
    bool IsFileMenuInstalled();
    bool IsFolderMenuInstalled();
    void SetFileMenu(bool enabled);
    void SetFolderMenu(bool enabled);
    std::wstring MenuLabel(const std::wstring& kind);
    std::wstring BuildCommandValue(const std::wstring& exePath, const std::wstring& argToken);
    std::wstring BuildIconValue(const std::wstring& exePath);
}
