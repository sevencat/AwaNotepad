#pragma once

#include <string>
#include <vector>

struct FontItem
{
    std::wstring family;
    std::wstring displayName;
};

namespace fontcatalog
{
    const std::vector<std::wstring>& GetInstalledFamilies();
    std::vector<FontItem> GetEntries();
    std::wstring ResolveFamily(const std::wstring& name);
    std::wstring GetDisplayName(const std::wstring& family);
    std::vector<std::wstring> Filter(const std::wstring& query);
    // Exposed for tests / verification.
    std::vector<std::wstring> ParseRegistryName(const std::wstring& raw);
}
