#include "common.h"
#include "SingleInstance.h"

namespace singleinstance
{
    namespace
    {
        const wchar_t* const kMutexName = L"Local\\NotepadCpp.InstanceMutex";
        const wchar_t* const kMappingName = L"Local\\NotepadCpp.PrimaryHwnd";

        HANDLE g_mutex = nullptr;
        HANDLE g_mapping = nullptr;

        bool IsMainWindow(HWND hwnd)
        {
            if (hwnd == nullptr || !::IsWindow(hwnd)) return false;
            wchar_t cls[64] = {};
            ::GetClassNameW(hwnd, cls, 64);
            return wcscmp(cls, L"NotepadCppMain") == 0;
        }

        HWND FindExistingMainWindow()
        {
            HANDLE map = ::OpenFileMappingW(FILE_MAP_READ, FALSE, kMappingName);
            if (map != nullptr)
            {
                void* view = ::MapViewOfFile(map, FILE_MAP_READ, 0, 0, sizeof(HWND));
                HWND hwnd = nullptr;
                if (view != nullptr)
                {
                    hwnd = *(HWND*)view;
                    ::UnmapViewOfFile(view);
                }
                ::CloseHandle(map);
                if (IsMainWindow(hwnd)) return hwnd;
            }
            HWND found = nullptr;
            ::EnumWindows([](HWND h, LPARAM lp) -> BOOL {
                DWORD pid = 0;
                ::GetWindowThreadProcessId(h, &pid);
                if (pid == ::GetCurrentProcessId()) return TRUE;
                wchar_t cls[64] = {};
                ::GetClassNameW(h, cls, 64);
                if (wcscmp(cls, L"NotepadCppMain") == 0)
                {
                    *(HWND*)lp = h;
                    return FALSE;
                }
                return TRUE;
            }, (LPARAM)&found);
            return found;
        }
    }

    bool AcquirePrimaryRole()
    {
        if (g_mutex != nullptr) return true;
        HANDLE mutex = ::CreateMutexW(nullptr, FALSE, kMutexName);
        if (mutex == nullptr)
        {
            // Cannot create the named object: behave as a lone primary instance.
            return true;
        }
        if (::GetLastError() == ERROR_ALREADY_EXISTS)
        {
            ::CloseHandle(mutex);
            return false;
        }
        g_mutex = mutex;
        return true;
    }

    void PublishPrimaryWindow(HWND hwnd)
    {
        if (g_mutex == nullptr) return;
        if (g_mapping == nullptr)
        {
            g_mapping = ::CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
                sizeof(HWND), kMappingName);
        }
        if (g_mapping == nullptr) return;
        void* view = ::MapViewOfFile(g_mapping, FILE_MAP_WRITE, 0, 0, sizeof(HWND));
        if (view != nullptr)
        {
            *(HWND*)view = hwnd;
            ::UnmapViewOfFile(view);
        }
    }

    void UnpublishPrimaryWindow()
    {
        if (g_mapping != nullptr)
        {
            void* view = ::MapViewOfFile(g_mapping, FILE_MAP_WRITE, 0, 0, sizeof(HWND));
            if (view != nullptr)
            {
                *(HWND*)view = nullptr;
                ::UnmapViewOfFile(view);
            }
            ::CloseHandle(g_mapping);
            g_mapping = nullptr;
        }
        if (g_mutex != nullptr)
        {
            ::CloseHandle(g_mutex);
            g_mutex = nullptr;
        }
    }

    bool ForwardToExisting(const std::vector<std::wstring>& paths)
    {
        if (paths.empty()) return false;
        HWND target = nullptr;
        // The primary may still be publishing its window right after start-up.
        for (int i = 0; i < 40 && target == nullptr; ++i)
        {
            target = FindExistingMainWindow();
            if (target == nullptr) ::Sleep(50);
        }
        if (target == nullptr) return false;

        std::wstring payload;
        for (size_t i = 0; i < paths.size(); ++i)
        {
            if (i > 0) payload.push_back(L'\n');
            payload += paths[i];
        }
        COPYDATASTRUCT cds{};
        cds.dwData = kCopyDataOpenFiles;
        cds.cbData = (DWORD)((payload.size() + 1) * sizeof(wchar_t));
        cds.lpData = (void*)payload.c_str();

        DWORD targetPid = 0;
        ::GetWindowThreadProcessId(target, &targetPid);
        if (targetPid != 0) ::AllowSetForegroundWindow(targetPid);

        DWORD_PTR result = 0;
        LRESULT sent = ::SendMessageTimeoutW(target, WM_COPYDATA, 0, (LPARAM)&cds,
            SMTO_ABORTIFHUNG | SMTO_BLOCK, 5000, &result);
        return sent != 0 && result != 0;
    }
}
