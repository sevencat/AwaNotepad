#pragma once

// Shell helper types adapted from the WTLExplorer sample in the official WTL distribution
// (Samples/WTLExplorer/ShellMgr.h) so the sidebar tree uses the standard WTL shell idiom:
// PIDLs + IShellFolder + SHGetFileInfo system icons.

#include "common.h"
#include <shlobj.h>
#include <string>

class CShellItemIDList
{
public:
    LPITEMIDLIST m_pidl;

    explicit CShellItemIDList(LPITEMIDLIST pidl = nullptr) : m_pidl(pidl) {}
    ~CShellItemIDList() { ::CoTaskMemFree(m_pidl); }

    CShellItemIDList(const CShellItemIDList&) = delete;
    CShellItemIDList& operator=(const CShellItemIDList&) = delete;

    void Attach(LPITEMIDLIST pidl)
    {
        ::CoTaskMemFree(m_pidl);
        m_pidl = pidl;
    }

    LPITEMIDLIST Detach()
    {
        LPITEMIDLIST pidl = m_pidl;
        m_pidl = nullptr;
        return pidl;
    }

    bool IsNull() const { return m_pidl == nullptr; }
    operator LPITEMIDLIST() const { return m_pidl; }
};

struct TVITEMDATA
{
    CComPtr<IShellFolder> spParentFolder;
    CShellItemIDList lpi;    // relative PIDL under spParentFolder
    CShellItemIDList lpifq;  // fully qualified PIDL
    std::wstring name;
    bool isFolder = false;
};

class CShellMgr
{
public:
    int GetIconIndex(LPITEMIDLIST lpi, UINT uFlags);
    void GetNormalAndSelectedIcons(LPITEMIDLIST lpifq, TVITEMW* item);

    LPITEMIDLIST ConcatPidls(LPCITEMIDLIST pidl1, LPCITEMIDLIST pidl2);
    bool GetName(IShellFolder* folder, LPCITEMIDLIST lpi, DWORD flags, std::wstring& outName);
    UINT GetSize(LPCITEMIDLIST pidl);
    LPITEMIDLIST CopyITEMID(LPCITEMIDLIST lpi);
};
