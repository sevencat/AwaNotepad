#pragma once

#include <string>
#include <vector>

struct LanguageInfo
{
    std::wstring id;
    std::wstring displayName;
    std::vector<std::wstring> extensions;
    bool builtIn = false;
};

namespace langmap
{
    const std::wstring& PlainTextId();
    const LanguageInfo& PlainText();
    const std::vector<LanguageInfo>& All();
    const LanguageInfo& FromPath(const std::wstring& path);
    const LanguageInfo& FromLanguageId(const std::wstring& id);
}
