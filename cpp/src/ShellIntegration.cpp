#include "common.h"
#include "ShellIntegration.h"
#include "Localization.h"
#include "Util.h"
#include "Theme.h"

namespace shell
{
    static const wchar_t* const MenuKeyName = L"NotepadCpp";
    static const wchar_t* const FileShellKey = L"Software\\Classes\\*\\shell\\NotepadCpp";
    static const wchar_t* const DirectoryShellKey = L"Software\\Classes\\Directory\\shell\\NotepadCpp";
    static const wchar_t* const DirectoryBackgroundKey = L"Software\\Classes\\Directory\\Background\\shell\\NotepadCpp";

    static void NotifyShell()
    {
        ::SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
    }

    std::wstring ExecutablePath()
    {
        wchar_t buf[MAX_PATH * 4];
        DWORD n = ::GetModuleFileNameW(nullptr, buf, (DWORD)(sizeof(buf) / sizeof(buf[0])));
        if (n > 0)
        {
            std::wstring path(buf, n);
            if (util::IEndsWith(path, L".exe") && util::FileExists(path))
            {
                return path;
            }
        }
        return util::GetModuleDir() + L"\\NotepadCpp.exe";
    }

    static bool HasCommand(const std::wstring& keyPath)
    {
        HKEY key = nullptr;
        if (::RegOpenKeyExW(HKEY_CURRENT_USER, keyPath.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS) return false;
        HKEY cmd = nullptr;
        bool ok = false;
        if (::RegOpenKeyExW(key, L"command", 0, KEY_READ, &cmd) == ERROR_SUCCESS)
        {
            wchar_t buf[2048];
            DWORD size = sizeof(buf);
            DWORD type = 0;
            if (::RegQueryValueExW(cmd, nullptr, nullptr, &type, (LPBYTE)buf, &size) == ERROR_SUCCESS &&
                (type == REG_SZ || type == REG_EXPAND_SZ) && size > 0)
            {
                ok = true;
            }
            ::RegCloseKey(cmd);
        }
        ::RegCloseKey(key);
        return ok;
    }

    bool IsFileMenuInstalled()
    {
        return HasCommand(FileShellKey);
    }

    bool IsFolderMenuInstalled()
    {
        return HasCommand(DirectoryShellKey) || HasCommand(DirectoryBackgroundKey);
    }

    std::wstring MenuLabel(const std::wstring& kind)
    {
        bool zh = loc::IsZh();
        if (zh)
        {
            return kind == L"file" ? L"用 NotepadCpp 打开(&A)" : L"用 NotepadCpp 打开文件夹(&A)";
        }
        return kind == L"file" ? L"Open with NotepadCpp" : L"Open Folder with NotepadCpp";
    }

    std::wstring BuildCommandValue(const std::wstring& exePath, const std::wstring& argToken)
    {
        return L"\"" + exePath + L"\" \"" + argToken + L"\"";
    }

    std::wstring BuildIconValue(const std::wstring& exePath)
    {
        return L"\"" + exePath + L"\",0";
    }

    static bool RegisterKey(const std::wstring& keyPath, const std::wstring& label, const std::wstring& argToken, std::wstring& error)
    {
        std::wstring exe = ExecutablePath();
        HKEY key = nullptr;
        LONG res = ::RegCreateKeyExW(HKEY_CURRENT_USER, keyPath.c_str(), 0, nullptr, 0, KEY_WRITE, nullptr, &key, nullptr);
        if (res != ERROR_SUCCESS)
        {
            error = util::Win32Error((DWORD)res);
            return false;
        }
        std::wstring cmd = BuildCommandValue(exe, argToken);
        std::wstring icon = BuildIconValue(exe);
        ::RegSetValueExW(key, nullptr, 0, REG_SZ, (const BYTE*)label.c_str(), (DWORD)((label.size() + 1) * sizeof(wchar_t)));
        ::RegSetValueExW(key, L"Icon", 0, REG_SZ, (const BYTE*)icon.c_str(), (DWORD)((icon.size() + 1) * sizeof(wchar_t)));
        HKEY cmdKey = nullptr;
        res = ::RegCreateKeyExW(key, L"command", 0, nullptr, 0, KEY_WRITE, nullptr, &cmdKey, nullptr);
        if (res == ERROR_SUCCESS)
        {
            ::RegSetValueExW(cmdKey, nullptr, 0, REG_SZ, (const BYTE*)cmd.c_str(), (DWORD)((cmd.size() + 1) * sizeof(wchar_t)));
            ::RegCloseKey(cmdKey);
        }
        ::RegCloseKey(key);
        if (res != ERROR_SUCCESS)
        {
            error = util::Win32Error((DWORD)res);
            return false;
        }
        return true;
    }

    static void DeleteKey(const std::wstring& keyPath)
    {
        ::RegDeleteTreeW(HKEY_CURRENT_USER, keyPath.c_str());
    }

    void SetFileMenu(bool enabled)
    {
        std::wstring error;
        if (enabled)
        {
            if (!RegisterKey(FileShellKey, MenuLabel(L"file"), L"%1", error))
            {
                throw util::AppError{ error };
            }
        }
        else
        {
            DeleteKey(FileShellKey);
        }
        NotifyShell();
    }

    void SetFolderMenu(bool enabled)
    {
        std::wstring error;
        if (enabled)
        {
            if (!RegisterKey(DirectoryShellKey, MenuLabel(L"folder"), L"%1", error) ||
                !RegisterKey(DirectoryBackgroundKey, MenuLabel(L"folder"), L"%V", error))
            {
                throw util::AppError{ error };
            }
        }
        else
        {
            DeleteKey(DirectoryShellKey);
            DeleteKey(DirectoryBackgroundKey);
        }
        NotifyShell();
    }
}
