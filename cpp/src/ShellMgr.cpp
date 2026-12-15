#include "common.h"
#include "ShellMgr.h"
#include "Util.h"

// Adapted from WTLExplorer's ShellMgr.cpp (WTL Samples/WTLExplorer).

int CShellMgr::GetIconIndex(LPITEMIDLIST lpi, UINT uFlags)
{
    SHFILEINFOW sfi{};
    DWORD_PTR ret = ::SHGetFileInfoW((LPCWSTR)lpi, 0, &sfi, sizeof(sfi), uFlags);
    return ret != 0 ? sfi.iIcon : -1;
}

void CShellMgr::GetNormalAndSelectedIcons(LPITEMIDLIST lpifq, TVITEMW* item)
{
    if (item == nullptr) return;
    item->iImage = GetIconIndex(lpifq, SHGFI_PIDL | SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
    if (item->iImage < 0) item->iImage = 0;
    int selected = GetIconIndex(lpifq, SHGFI_PIDL | SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_OPENICON);
    if (selected < 0) selected = item->iImage;
    item->iSelectedImage = selected;
}

LPITEMIDLIST CShellMgr::ConcatPidls(LPCITEMIDLIST pidl1, LPCITEMIDLIST pidl2)
{
    UINT cb1 = 0;
    if (pidl1 != nullptr)
    {
        cb1 = GetSize(pidl1) - sizeof(pidl1->mkid.cb);
    }
    UINT cb2 = GetSize(pidl2);
    LPITEMIDLIST pidlNew = (LPITEMIDLIST)::CoTaskMemAlloc(cb1 + cb2);
    if (pidlNew != nullptr)
    {
        if (pidl1 != nullptr && cb1 > 0)
        {
            memcpy(pidlNew, pidl1, cb1);
        }
        memcpy(((LPBYTE)pidlNew) + cb1, pidl2, cb2);
    }
    return pidlNew;
}

bool CShellMgr::GetName(IShellFolder* folder, LPCITEMIDLIST lpi, DWORD flags, std::wstring& outName)
{
    outName.clear();
    if (folder == nullptr || lpi == nullptr) return false;
    STRRET str{};
    if (FAILED(folder->GetDisplayNameOf(lpi, flags, &str))) return false;
    switch (str.uType)
    {
    case STRRET_WSTR:
        if (str.pOleStr != nullptr)
        {
            outName.assign(str.pOleStr);
            ::CoTaskMemFree(str.pOleStr);
        }
        break;
    case STRRET_OFFSET:
        outName.assign((LPCWSTR)((const BYTE*)lpi + str.uOffset));
        break;
    case STRRET_CSTR:
    {
        int need = ::MultiByteToWideChar(CP_ACP, 0, str.cStr, -1, nullptr, 0);
        if (need > 0)
        {
            std::wstring buf((size_t)need, L'\0');
            ::MultiByteToWideChar(CP_ACP, 0, str.cStr, -1, buf.data(), need);
            buf.resize((size_t)need - 1);
            outName = std::move(buf);
        }
        break;
    }
    default:
        return false;
    }
    return true;
}

UINT CShellMgr::GetSize(LPCITEMIDLIST pidl)
{
    UINT cbTotal = 0;
    if (pidl != nullptr)
    {
        cbTotal += sizeof(pidl->mkid.cb);
        while (pidl->mkid.cb != 0)
        {
            cbTotal += pidl->mkid.cb;
            pidl = (LPCITEMIDLIST)((const BYTE*)pidl + pidl->mkid.cb);
        }
    }
    return cbTotal;
}

LPITEMIDLIST CShellMgr::CopyITEMID(LPCITEMIDLIST lpi)
{
    if (lpi == nullptr) return nullptr;
    UINT size = lpi->mkid.cb + sizeof(lpi->mkid.cb);
    LPITEMIDLIST copy = (LPITEMIDLIST)::CoTaskMemAlloc(size);
    if (copy != nullptr)
    {
        memcpy(copy, lpi, size);
    }
    return copy;
}
