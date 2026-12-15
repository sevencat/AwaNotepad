using System;
using System.Collections.Generic;
using System.Linq;
using Microsoft.Win32;

namespace AwaNotepad.Services;

/// <summary>A font family as shown in the UI: DisplayName is localized, Family is the canonical name used by the renderers.</summary>
public sealed record FontItem(string Family, string DisplayName);

/// <summary>Enumerates installed font families for the font dropdowns in Settings.</summary>
public static class FontCatalog
{
    private static readonly string[] FallbackFamilies =
    {
        "Segoe UI", "Microsoft YaHei UI", "Microsoft YaHei", "SimSun", "NSimSun", "YouYuan", "Consolas",
        "Cascadia Mono", "Cascadia Code", "Courier New", "Lucida Console", "Arial", "Calibri",
        "Segoe UI Variable", "DengXian", "KaiTi", "FangSong", "SimHei", "Microsoft JhengHei",
    };

    // Localized family names shown in Chinese UI. Keys are the canonical (usually English) family names
    // written in the Windows font registry.
    private static readonly Dictionary<string, string> ChineseNames = new(StringComparer.OrdinalIgnoreCase)
    {
        ["SimSun"] = "宋体",
        ["NSimSun"] = "新宋体",
        ["SimSun-ExtB"] = "宋体-ExtB",
        ["SimSun-ExtG"] = "宋体-ExtG",
        ["SimHei"] = "黑体",
        ["Microsoft YaHei"] = "微软雅黑",
        ["Microsoft YaHei UI"] = "微软雅黑 UI",
        ["YouYuan"] = "幼圆",
        ["KaiTi"] = "楷体",
        ["FangSong"] = "仿宋",
        ["DengXian"] = "等线",
        ["LiSu"] = "隶书",
        ["STSong"] = "华文宋体",
        ["STKaiti"] = "华文楷体",
        ["STFangsong"] = "华文仿宋",
        ["STHeiti"] = "华文黑体",
        ["STXihei"] = "华文细黑",
        ["STXingkai"] = "华文行楷",
        ["STZhongsong"] = "华文中宋",
        ["FZShuTi"] = "方正舒体",
        ["FZYaoTi"] = "方正姚体",
        ["Microsoft JhengHei"] = "微軟正黑體",
        ["Microsoft JhengHei UI"] = "微軟正黑體 UI",
        ["PMingLiU"] = "新細明體",
        ["MingLiU"] = "細明體",
        ["MingLiU-ExtB"] = "細明體-ExtB",
        ["PMingLiU-ExtB"] = "新細明體-ExtB",
        ["MingLiU_HKSCS"] = "香港增補字符集-細明體",
        ["MingLiU_HKSCS-ExtB"] = "香港增補字符集-細明體-ExtB",
    };

    private static readonly string[] StyleSuffixes =
    {
        " Bold Italic", " Bold", " Italic", " Regular", " Light", " Medium", " Semibold",
        " SemiBold", " ExtraLight", " ExtraBold", " Black", " Thin", " Condensed", " Heavy",
    };

    private static readonly object Sync = new();
    private static IReadOnlyList<string>? _cached;

    public static IReadOnlyList<string> GetInstalledFamilies()
    {
        lock (Sync)
        {
            if (_cached != null)
            {
                return _cached;
            }
            var set = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach (string fallback in FallbackFamilies)
            {
                set.Add(fallback);
            }
            try
            {
                CollectFromRegistry(set, @"SOFTWARE\Microsoft\Windows NT\CurrentVersion\Fonts");
                CollectFromRegistry(set, @"SOFTWARE\WOW6432Node\Microsoft\Windows NT\CurrentVersion\Fonts", optional: true);
            }
            catch
            {
                // Registry access may be unavailable; the fallback list still works.
            }

            var list = new List<string>();
            foreach (string name in set)
            {
                if (!string.IsNullOrWhiteSpace(name))
                {
                    list.Add(name);
                }
            }
            list.Sort(StringComparer.OrdinalIgnoreCase);
            _cached = list;
            return list;
        }
    }

    /// <summary>Returns installed fonts with display names localized for the current UI language.</summary>
    public static IReadOnlyList<FontItem> GetEntries()
    {
        IReadOnlyList<string> families = GetInstalledFamilies();
        var entries = new List<FontItem>(families.Count);
        foreach (string family in families)
        {
            entries.Add(new FontItem(family, GetDisplayName(family)));
        }
        entries.Sort((a, b) =>
        {
            int byDisplay = StringComparer.CurrentCultureIgnoreCase.Compare(a.DisplayName, b.DisplayName);
            return byDisplay != 0 ? byDisplay : StringComparer.OrdinalIgnoreCase.Compare(a.Family, b.Family);
        });
        return entries;
    }

    /// <summary>Maps a stored font name (which may be a localized alias) to the canonical family name.</summary>
    public static string ResolveFamily(string? name)
    {
        if (string.IsNullOrWhiteSpace(name))
        {
            return string.Empty;
        }
        string trimmed = name.Trim();
        foreach (KeyValuePair<string, string> pair in ChineseNames)
        {
            if (string.Equals(pair.Value, trimmed, StringComparison.OrdinalIgnoreCase))
            {
                return pair.Key;
            }
        }
        return trimmed;
    }

    public static string GetDisplayName(string? family)
    {
        if (string.IsNullOrWhiteSpace(family))
        {
            return string.Empty;
        }
        string resolved = ResolveFamily(family);
        if (Localization.CurrentLanguage == UiLanguage.ZhCn && ChineseNames.TryGetValue(resolved, out string? localized))
        {
            return localized;
        }
        return resolved;
    }

    private static void CollectFromRegistry(HashSet<string> set, string subKey, bool optional = false)
    {
        try
        {
            using RegistryKey? key = Registry.LocalMachine.OpenSubKey(subKey);
            if (key == null)
            {
                return;
            }
            foreach (string raw in key.GetValueNames())
            {
                foreach (string name in ParseRegistryName(raw))
                {
                    set.Add(name);
                }
            }
        }
        catch
        {
            if (!optional)
            {
                throw;
            }
        }
    }

    /// <summary>
    /// Splits combined registry keys such as "Microsoft YaHei &amp; Microsoft YaHei UI (TrueType)"
    /// and strips style suffixes like " Bold" / " Italic" / " Light".
    /// </summary>
    internal static IEnumerable<string> ParseRegistryName(string raw)
    {
        string name = raw.Trim();
        int paren = name.LastIndexOf(" (", StringComparison.Ordinal);
        if (paren > 0 && name.EndsWith(")", StringComparison.Ordinal))
        {
            name = name[..paren].Trim();
        }
        foreach (string piece in name.Split('&'))
        {
            string cleaned = StripStyleSuffix(piece.Trim());
            if (cleaned.Length > 0)
            {
                yield return cleaned;
            }
        }
    }

    private static string StripStyleSuffix(string name)
    {
        bool stripped;
        do
        {
            stripped = false;
            foreach (string suffix in StyleSuffixes)
            {
                if (name.EndsWith(suffix, StringComparison.OrdinalIgnoreCase) && name.Length > suffix.Length)
                {
                    name = name[..^suffix.Length].Trim();
                    stripped = true;
                    break;
                }
            }
        }
        while (stripped && name.Length > 0);
        return name;
    }

    public static IReadOnlyList<string> Filter(string query)
    {
        IReadOnlyList<string> all = GetInstalledFamilies();
        if (string.IsNullOrWhiteSpace(query))
        {
            return all;
        }
        string q = query.Trim();
        var result = new List<string>();
        foreach (string family in all)
        {
            if (family.Contains(q, StringComparison.OrdinalIgnoreCase) ||
                GetDisplayName(family).Contains(q, StringComparison.OrdinalIgnoreCase))
            {
                result.Add(family);
            }
        }
        return result;
    }
}
