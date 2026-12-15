#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace util
{
    struct AppError
    {
        std::wstring message;
    };
    std::wstring Win32Error(DWORD err = ::GetLastError());
    std::wstring Trim(const std::wstring& s);
    std::wstring ToLower(const std::wstring& s);
    bool IEquals(const std::wstring& a, const std::wstring& b);
    bool IStartsWith(const std::wstring& s, const std::wstring& prefix);
    bool IEndsWith(const std::wstring& s, const std::wstring& suffix);
    std::wstring FullPath(const std::wstring& path);
    std::wstring FileName(const std::wstring& path);
    std::wstring DirName(const std::wstring& path);
    std::wstring Extension(const std::wstring& path);
    bool FileExists(const std::wstring& path);
    bool DirectoryExists(const std::wstring& path);
    std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep, bool removeEmpty = true);
    std::wstring Join(const std::vector<std::wstring>& parts, const std::wstring& sep);
    std::wstring GetAppDataDir();
    std::wstring GetModuleDir();
    std::wstring ReplaceAll(std::wstring s, const std::wstring& from, const std::wstring& to);
    float ParseFloat(const std::wstring& s, bool& ok);
    int ParseInt(const std::wstring& s, bool& ok);
    bool ReadAllBytes(const std::wstring& path, std::vector<uint8_t>& out, std::wstring& outError);
    bool WriteAllBytes(const std::wstring& path, const std::vector<uint8_t>& data, std::wstring& outError);
    std::wstring Utf8ToWide(const std::string& s);
    std::string WideToUtf8(const std::wstring& s);
}
