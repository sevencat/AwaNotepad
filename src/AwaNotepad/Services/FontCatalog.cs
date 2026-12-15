using System;
using System.Collections.Generic;
using System.Linq;
using Microsoft.Win32;

namespace AwaNotepad.Services;

/// <summary>Enumerates installed font families for the font dropdowns in Settings.</summary>
public static class FontCatalog
{
    private static readonly string[] FallbackFamilies =
    {
        "Segoe UI", "Microsoft YaHei UI", "Microsoft YaHei", "SimSun", "NSimSun", "Consolas",
        "Cascadia Mono", "Cascadia Code", "Courier New", "Lucida Console", "Arial", "Calibri",
        "Segoe UI Variable", "DengXian", "KaiTi", "FangSong",
    };

    private static IReadOnlyList<string>? _cached;

    public static IReadOnlyList<string> GetInstalledFamilies()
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
            // Registry access may be unavailable; fallback list still works.
        }

        var list = set.Where(n => !string.IsNullOrWhiteSpace(n))
            .OrderBy(n => n, StringComparer.OrdinalIgnoreCase)
            .ToList();
        _cached = list;
        return list;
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
                string name = CleanFontName(raw);
                if (name.Length > 0)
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

    private static string CleanFontName(string raw)
    {
        string name = raw.Trim();
        int paren = name.LastIndexOf(" (", StringComparison.Ordinal);
        if (paren > 0)
        {
            name = name[..paren].Trim();
        }
        // "Arial Bold" / "Arial Bold Italic" entries show up as separate keys on some systems.
        bool stripped;
        do
        {
            stripped = false;
            foreach (string suffix in new[] { " Bold Italic", " Bold", " Italic", " Regular", " Light", " Medium", " Semibold", " Black", " Thin" })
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
            if (family.Contains(q, StringComparison.OrdinalIgnoreCase))
            {
                result.Add(family);
            }
        }
        return result;
    }
}
