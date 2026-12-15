#pragma once

#include <string>
#include <vector>
#include <initializer_list>
#include "LanguageMap.h"

namespace loc
{
    extern const wchar_t* const ZhCnCode;
    extern const wchar_t* const EnUsCode;

    enum class Lang
    {
        ZhCn,
        EnUs,
    };

    Lang CurrentLanguage();
    bool IsZh();
    void SetLanguage(const std::wstring& code);
    void SetLanguageCode(const std::string& code);
    std::wstring NormalizeCode(const std::wstring& code);
    std::wstring Code();

    const std::wstring& T(const std::wstring& key);
    std::wstring Format(const std::wstring& key, std::initializer_list<std::wstring> args);
    std::wstring LanguageDisplayName(const LanguageInfo& lang);
}
