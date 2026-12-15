#include "common.h"
#include "Util.h"

#include <cwctype>
#include <cstdlib>
#include <filesystem>

namespace util
{
    std::wstring Win32Error(DWORD err)
    {
        if (err == 0) err = ::GetLastError();
        wchar_t* buf = nullptr;
        DWORD n = ::FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS,
            nullptr, err, 0, (LPWSTR)&buf, 0, nullptr);
        std::wstring result;
        if (n && buf)
        {
            result.assign(buf, n);
            while (!result.empty() && (result.back() == L'\r' || result.back() == L'\n' || result.back() == L' '))
            {
                result.pop_back();
            }
            ::LocalFree(buf);
        }
        if (result.empty())
        {
            wchar_t code[32];
            swprintf_s(code, L"%lu", err);
            result = code;
        }
        return result;
    }

    std::wstring Trim(const std::wstring& s)
    {
        size_t b = 0, e = s.size();
        while (b < e && iswspace(s[b])) ++b;
        while (e > b && iswspace(s[e - 1])) --e;
        return s.substr(b, e - b);
    }

    std::wstring ToLower(const std::wstring& s)
    {
        std::wstring r = s;
        for (auto& c : r) c = (wchar_t)towlower(c);
        return r;
    }

    bool IEquals(const std::wstring& a, const std::wstring& b)
    {
        return _wcsicmp(a.c_str(), b.c_str()) == 0;
    }

    bool IStartsWith(const std::wstring& s, const std::wstring& prefix)
    {
        if (prefix.size() > s.size()) return false;
        return _wcsnicmp(s.c_str(), prefix.c_str(), prefix.size()) == 0;
    }

    bool IEndsWith(const std::wstring& s, const std::wstring& suffix)
    {
        if (suffix.size() > s.size()) return false;
        return _wcsicmp(s.c_str() + s.size() - suffix.size(), suffix.c_str()) == 0;
    }

    std::wstring FullPath(const std::wstring& path)
    {
        if (path.empty()) return path;
        DWORD need = ::GetFullPathNameW(path.c_str(), 0, nullptr, nullptr);
        if (need == 0) return path;
        std::wstring out(need, L'\0');
        DWORD n = ::GetFullPathNameW(path.c_str(), need, out.data(), nullptr);
        if (n == 0) return path;
        out.resize(n);
        return out;
    }

    std::wstring FileName(const std::wstring& path)
    {
        std::filesystem::path p(path);
        return p.filename().wstring();
    }

    std::wstring DirName(const std::wstring& path)
    {
        std::filesystem::path p(path);
        return p.parent_path().wstring();
    }

    std::wstring Extension(const std::wstring& path)
    {
        std::filesystem::path p(path);
        return p.extension().wstring();
    }

    bool FileExists(const std::wstring& path)
    {
        if (path.empty()) return false;
        DWORD attr = ::GetFileAttributesW(path.c_str());
        return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    bool DirectoryExists(const std::wstring& path)
    {
        if (path.empty()) return false;
        DWORD attr = ::GetFileAttributesW(path.c_str());
        return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }

    std::vector<std::wstring> Split(const std::wstring& s, wchar_t sep, bool removeEmpty)
    {
        std::vector<std::wstring> out;
        size_t start = 0;
        while (start <= s.size())
        {
            size_t pos = s.find(sep, start);
            std::wstring part = (pos == std::wstring::npos) ? s.substr(start) : s.substr(start, pos - start);
            if (!removeEmpty || !part.empty())
            {
                out.push_back(part);
            }
            if (pos == std::wstring::npos) break;
            start = pos + 1;
        }
        return out;
    }

    std::wstring Join(const std::vector<std::wstring>& parts, const std::wstring& sep)
    {
        std::wstring out;
        for (size_t i = 0; i < parts.size(); ++i)
        {
            if (i) out += sep;
            out += parts[i];
        }
        return out;
    }

    std::wstring GetAppDataDir()
    {
        wchar_t buf[MAX_PATH];
        DWORD n = ::GetEnvironmentVariableW(L"APPDATA", buf, MAX_PATH);
        if (n > 0 && n < MAX_PATH)
        {
            return buf;
        }
        return L".";
    }

    std::wstring GetModuleDir()
    {
        wchar_t buf[MAX_PATH * 4];
        DWORD n = ::GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
        if (n == 0) return L".";
        return DirName(std::wstring(buf, n));
    }

    std::wstring ReplaceAll(std::wstring s, const std::wstring& from, const std::wstring& to)
    {
        if (from.empty()) return s;
        size_t pos = 0;
        while ((pos = s.find(from, pos)) != std::wstring::npos)
        {
            s.replace(pos, from.size(), to);
            pos += to.size();
        }
        return s;
    }

    float ParseFloat(const std::wstring& s, bool& ok)
    {
        std::wstring t = Trim(s);
        if (t.empty()) { ok = false; return 0.0f; }
        wchar_t* end = nullptr;
        float v = wcstof(t.c_str(), &end);
        ok = (end != nullptr && *end == L'\0');
        return v;
    }

    int ParseInt(const std::wstring& s, bool& ok)
    {
        std::wstring t = Trim(s);
        if (t.empty()) { ok = false; return 0; }
        wchar_t* end = nullptr;
        long v = wcstol(t.c_str(), &end, 10);
        ok = (end != nullptr && *end == L'\0');
        return (int)v;
    }

    bool ReadAllBytes(const std::wstring& path, std::vector<uint8_t>& out, std::wstring& outError)
    {
        out.clear();
        HANDLE h = ::CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
            nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE)
        {
            outError = Win32Error();
            return false;
        }
        LARGE_INTEGER size{};
        if (!::GetFileSizeEx(h, &size))
        {
            outError = Win32Error();
            ::CloseHandle(h);
            return false;
        }
        if (size.QuadPart > 0)
        {
            if (size.QuadPart > (LONGLONG)512 * 1024 * 1024)
            {
                outError = L"File is too large.";
                ::CloseHandle(h);
                return false;
            }
            out.resize((size_t)size.QuadPart);
            size_t total = 0;
            while (total < out.size())
            {
                DWORD chunk = (DWORD)std::min<size_t>(out.size() - total, 1u << 24);
                DWORD read = 0;
                if (!::ReadFile(h, out.data() + total, chunk, &read, nullptr))
                {
                    outError = Win32Error();
                    ::CloseHandle(h);
                    out.clear();
                    return false;
                }
                if (read == 0) break;
                total += read;
            }
            out.resize(total);
        }
        ::CloseHandle(h);
        return true;
    }

    bool WriteAllBytes(const std::wstring& path, const std::vector<uint8_t>& data, std::wstring& outError)
    {
        HANDLE h = ::CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE)
        {
            outError = Win32Error();
            return false;
        }
        size_t writtenTotal = 0;
        while (writtenTotal < data.size())
        {
            DWORD chunk = (DWORD)std::min<size_t>(data.size() - writtenTotal, 1u << 24);
            DWORD written = 0;
            if (!::WriteFile(h, data.data() + writtenTotal, chunk, &written, nullptr))
            {
                outError = Win32Error();
                ::CloseHandle(h);
                return false;
            }
            writtenTotal += written;
        }
        ::CloseHandle(h);
        return true;
    }

    std::wstring Utf8ToWide(const std::string& s)
    {
        if (s.empty()) return L"";
        int n = ::MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
        if (n <= 0) return L"";
        std::wstring w((size_t)n, L'\0');
        ::MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
        return w;
    }

    std::string WideToUtf8(const std::wstring& s)
    {
        if (s.empty()) return "";
        int n = ::WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
        if (n <= 0) return "";
        std::string r((size_t)n, '\0');
        ::WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), r.data(), n, nullptr, nullptr);
        return r;
    }
}
