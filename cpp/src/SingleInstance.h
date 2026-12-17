#pragma once

#include <windows.h>
#include <vector>
#include <string>

// Single-instance support: forward file/folder open requests to the existing
// primary instance through WM_COPYDATA unless the user disabled reuse.
namespace singleinstance
{
    // Custom WM_COPYDATA dwData magic identifying an "open these paths" request.
    constexpr ULONG_PTR kCopyDataOpenFiles = 0x4E504F46; // 'NPOF'

    // Returns true when this process became the primary (first) instance and
    // should publish its main window handle with PublishPrimaryWindow().
    // Returns false when another instance already holds the primary role.
    bool AcquirePrimaryRole();

    // Publishes / clears the primary instance's main window handle so later
    // launches can locate it. Unpublish also releases the mutex.
    void PublishPrimaryWindow(HWND hwnd);
    void UnpublishPrimaryWindow();

    // Sends the paths (files and/or folders) to the existing instance's main
    // window. Returns false if no existing instance accepted them.
    bool ForwardToExisting(const std::vector<std::wstring>& paths);
}
