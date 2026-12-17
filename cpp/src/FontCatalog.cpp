#include "common.h"
#include "FontCatalog.h"
#include "Localization.h"
#include "Util.h"

#include <dwrite.h>

namespace fontcatalog
{
    static const std::vector<std::wstring>& FallbackFamilies()
    {
        static const std::vector<std::wstring> list = {
            L"Segoe UI", L"Microsoft YaHei UI", L"Microsoft YaHei", L"SimSun", L"NSimSun", L"YouYuan", L"Consolas",
            L"Cascadia Mono", L"Cascadia Code", L"Courier New", L"Lucida Console", L"Arial", L"Calibri",
            L"Segoe UI Variable", L"DengXian", L"KaiTi", L"FangSong", L"SimHei", L"Microsoft JhengHei",
        };
        return list;
    }

    static const std::vector<std::pair<std::wstring, std::wstring>>& ChineseNames()
    {
        static const std::vector<std::pair<std::wstring, std::wstring>> list = {
            { L"SimSun", L"宋体" },
            { L"NSimSun", L"新宋体" },
            { L"SimSun-ExtB", L"宋体-ExtB" },
            { L"SimSun-ExtG", L"宋体-ExtG" },
            { L"SimHei", L"黑体" },
            { L"Microsoft YaHei", L"微软雅黑" },
            { L"Microsoft YaHei UI", L"微软雅黑 UI" },
            { L"YouYuan", L"幼圆" },
            { L"KaiTi", L"楷体" },
            { L"FangSong", L"仿宋" },
            { L"DengXian", L"等线" },
            { L"LiSu", L"隶书" },
            { L"STSong", L"华文宋体" },
            { L"STKaiti", L"华文楷体" },
            { L"STFangsong", L"华文仿宋" },
            { L"STHeiti", L"华文黑体" },
            { L"STXihei", L"华文细黑" },
            { L"STXingkai", L"华文行楷" },
            { L"STZhongsong", L"华文中宋" },
            { L"FZShuTi", L"方正舒体" },
            { L"FZYaoTi", L"方正姚体" },
            { L"Microsoft JhengHei", L"微軟正黑體" },
            { L"Microsoft JhengHei UI", L"微軟正黑體 UI" },
            { L"PMingLiU", L"新細明體" },
            { L"MingLiU", L"細明體" },
            { L"MingLiU-ExtB", L"細明體-ExtB" },
            { L"PMingLiU-ExtB", L"新細明體-ExtB" },
            { L"MingLiU_HKSCS", L"香港增補字符集-細明體" },
            { L"MingLiU_HKSCS-ExtB", L"香港增補字符集-細明體-ExtB" },
        };
        return list;
    }

    static const std::vector<std::wstring>& StyleSuffixes()
    {
        static const std::vector<std::wstring> list = {
            L" Bold Italic", L" Bold", L" Italic", L" Regular", L" Light", L" Medium", L" Semibold",
            L" SemiBold", L" ExtraLight", L" ExtraBold", L" Black", L" Thin", L" Condensed", L" Heavy",
        };
        return list;
    }

    static std::wstring StripStyleSuffix(std::wstring name)
    {
        bool stripped = false;
        do
        {
            stripped = false;
            for (const auto& suffix : StyleSuffixes())
            {
                if (name.size() > suffix.size() && util::IEndsWith(name, suffix))
                {
                    name = util::Trim(name.substr(0, name.size() - suffix.size()));
                    stripped = true;
                    break;
                }
            }
        } while (stripped && !name.empty());
        return name;
    }

    std::vector<std::wstring> ParseRegistryName(const std::wstring& raw)
    {
        std::vector<std::wstring> result;
        std::wstring name = util::Trim(raw);
        size_t paren = name.rfind(L" (");
        if (paren != std::wstring::npos && paren > 0 && !name.empty() && name.back() == L')')
        {
            name = util::Trim(name.substr(0, paren));
        }
        size_t start = 0;
        while (start <= name.size())
        {
            size_t amp = name.find(L'&', start);
            std::wstring piece = (amp == std::wstring::npos) ? name.substr(start) : name.substr(start, amp - start);
            piece = StripStyleSuffix(util::Trim(piece));
            if (!piece.empty())
            {
                result.push_back(piece);
            }
            if (amp == std::wstring::npos) break;
            start = amp + 1;
        }
        return result;
    }

    static void CollectFromRegistry(std::unordered_set<std::wstring>& set, const std::wstring& subKey, HKEY root = HKEY_LOCAL_MACHINE)
    {
        HKEY key = nullptr;
        if (::RegOpenKeyExW(root, subKey.c_str(), 0, KEY_READ, &key) != ERROR_SUCCESS)
        {
            return;
        }
        DWORD index = 0;
        wchar_t nameBuf[1024];
        for (;;)
        {
            DWORD nameLen = (DWORD)(sizeof(nameBuf) / sizeof(nameBuf[0]));
            LONG res = ::RegEnumValueW(key, index, nameBuf, &nameLen, nullptr, nullptr, nullptr, nullptr);
            if (res == ERROR_NO_MORE_ITEMS) break;
            if (res == ERROR_SUCCESS)
            {
                for (const auto& name : ParseRegistryName(nameBuf))
                {
                    set.insert(name);
                }
            }
            ++index;
        }
        ::RegCloseKey(key);
    }

    // Enumerates font families from DirectWrite so per-user fonts installed under
    // %LOCALAPPDATA%\Microsoft\Windows\Fonts (registered in HKCU, not HKLM) are included,
    // and the names are the English family names that DirectWrite/Scintilla accept.
    static bool CollectFromDirectWrite(std::unordered_set<std::wstring>& set)
    {
        IDWriteFactory* factory = nullptr;
        if (FAILED(::DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory), (IUnknown**)&factory)) || factory == nullptr)
        {
            return false;
        }
        IDWriteFontCollection* collection = nullptr;
        HRESULT hr = factory->GetSystemFontCollection(&collection, FALSE);
        if (FAILED(hr) || collection == nullptr)
        {
            factory->Release();
            return false;
        }
        UINT32 count = collection->GetFontFamilyCount();
        for (UINT32 i = 0; i < count; ++i)
        {
            IDWriteFontFamily* family = nullptr;
            if (FAILED(collection->GetFontFamily(i, &family)) || family == nullptr) continue;
            IDWriteLocalizedStrings* names = nullptr;
            if (SUCCEEDED(family->GetFamilyNames(&names)) && names != nullptr)
            {
                UINT32 index = 0;
                BOOL exists = FALSE;
                names->FindLocaleName(L"en-us", &index, &exists);
                if (!exists || index >= names->GetCount()) index = 0;
                wchar_t buf[256] = {};
                if (SUCCEEDED(names->GetString(index, buf, 256)) && buf[0] != L'\0')
                {
                    set.insert(buf);
                }
                names->Release();
            }
            family->Release();
        }
        collection->Release();
        factory->Release();
        return count > 0;
    }

    const std::vector<std::wstring>& GetInstalledFamilies()
    {
        static std::vector<std::wstring> cached;
        if (!cached.empty())
        {
            return cached;
        }
        std::unordered_set<std::wstring> set;
        for (const auto& name : FallbackFamilies())
        {
            set.insert(name);
        }
        if (!CollectFromDirectWrite(set))
        {
            // Fallback: registry based enumeration (may miss per-user fonts).
            CollectFromRegistry(set, L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts");
            CollectFromRegistry(set, L"SOFTWARE\\WOW6432Node\\Microsoft\\Windows NT\\CurrentVersion\\Fonts");
        }
        std::vector<std::wstring> ordered;
        for (const auto& name : set)
        {
            if (!util::Trim(name).empty()) ordered.push_back(name);
        }
        std::sort(ordered.begin(), ordered.end(), [](const std::wstring& a, const std::wstring& b) {
            return _wcsicmp(a.c_str(), b.c_str()) < 0;
        });
        cached = std::move(ordered);
        return cached;
    }

    std::wstring ResolveFamily(const std::wstring& name)
    {
        std::wstring trimmed = util::Trim(name);
        if (trimmed.empty()) return L"";
        for (const auto& pair : ChineseNames())
        {
            if (util::IEquals(pair.second, trimmed)) return pair.first;
        }
        return trimmed;
    }

    std::wstring GetDisplayName(const std::wstring& family)
    {
        std::wstring trimmed = util::Trim(family);
        if (trimmed.empty()) return L"";
        std::wstring resolved = ResolveFamily(trimmed);
        if (loc::IsZh())
        {
            for (const auto& pair : ChineseNames())
            {
                if (util::IEquals(pair.first, resolved)) return pair.second;
            }
        }
        return resolved;
    }

    std::vector<FontItem> GetEntries()
    {
        const auto& families = GetInstalledFamilies();
        std::vector<FontItem> entries;
        entries.reserve(families.size());
        for (const auto& family : families)
        {
            entries.push_back({ family, GetDisplayName(family) });
        }
        std::sort(entries.begin(), entries.end(), [](const FontItem& a, const FontItem& b) {
            int c = _wcsicmp(a.displayName.c_str(), b.displayName.c_str());
            if (c != 0) return c < 0;
            return _wcsicmp(a.family.c_str(), b.family.c_str()) < 0;
        });
        return entries;
    }

    std::vector<std::wstring> Filter(const std::wstring& query)
    {
        const auto& all = GetInstalledFamilies();
        std::wstring q = util::Trim(query);
        if (q.empty()) return all;
        std::vector<std::wstring> result;
        for (const auto& family : all)
        {
            if (_wcsicmp(family.c_str(), q.c_str()) == 0 ||
                family.find(q) != std::wstring::npos ||
                GetDisplayName(family).find(q) != std::wstring::npos)
            {
                result.push_back(family);
            }
        }
        return result;
    }
}
