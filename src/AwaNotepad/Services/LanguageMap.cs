using System;
using System.Collections.Generic;
using System.IO;

namespace AwaNotepad.Services;

public sealed record LanguageInfo(string Id, string DisplayName, string[] Extensions, bool BuiltIn = false)
{
    public bool HasLexer => !string.IsNullOrEmpty(Id);
}

public static class LanguageMap
{
    public const string PlainTextId = "";
    public const string PlainTextDisplay = "Plain Text";

    private static readonly LanguageInfo[] Languages =
    {
        new("json", "JSON", new[] { ".json" }, BuiltIn: true),
        new("jsonc", "JSONC", new[] { ".jsonc", ".code-workspace" }, BuiltIn: true),
        new("ini", "INI / Config", new[] { ".ini", ".cfg", ".conf", ".properties", ".inf", ".editorconfig" }),
        new("yaml", "YAML", new[] { ".yml", ".yaml" }),
        new("xml", "XML / Markup", new[] { ".xml", ".xaml", ".csproj", ".props", ".targets", ".config", ".svg", ".resx", ".manifest" }),
        new("markdown", "Markdown", new[] { ".md", ".markdown" }),
        new("sql", "SQL", new[] { ".sql" }),
        new("csharp", "C#", new[] { ".cs", ".csx" }),
        new("c", "C / C++", new[] { ".c", ".h", ".cpp", ".hpp", ".cc", ".hh", ".cxx", ".hxx" }),
        new("javascript", "JavaScript / TypeScript", new[] { ".js", ".mjs", ".cjs", ".jsx", ".ts", ".tsx" }),
        new("python", "Python", new[] { ".py", ".pyw", ".pyi" }),
        new("css", "CSS / SCSS", new[] { ".css", ".scss", ".less", ".sass" }),
        new("batch", "Batch", new[] { ".bat", ".cmd" }),
        new("powershell", "PowerShell", new[] { ".ps1", ".psm1", ".psd1" }),
        new("java", "Java", new[] { ".java" }),
        new("go", "Go", new[] { ".go" }),
        new("rust", "Rust", new[] { ".rs" }),
    };

    private static readonly Dictionary<string, LanguageInfo> ByExtension = BuildMap();
    private static readonly Dictionary<string, LanguageInfo> ById = BuildIdMap();

    private static Dictionary<string, LanguageInfo> BuildMap()
    {
        var map = new Dictionary<string, LanguageInfo>(StringComparer.OrdinalIgnoreCase);
        foreach (LanguageInfo lang in Languages)
        {
            foreach (string ext in lang.Extensions)
            {
                map[ext] = lang;
            }
        }
        return map;
    }

    private static Dictionary<string, LanguageInfo> BuildIdMap()
    {
        var map = new Dictionary<string, LanguageInfo>(StringComparer.OrdinalIgnoreCase);
        foreach (LanguageInfo lang in Languages)
        {
            map[lang.Id] = lang;
        }
        return map;
    }

    public static LanguageInfo FromPath(string? path)
    {
        if (string.IsNullOrEmpty(path))
        {
            return PlainText;
        }
        string ext = Path.GetExtension(path);
        if (!string.IsNullOrEmpty(ext) && ByExtension.TryGetValue(ext, out LanguageInfo? info))
        {
            return info;
        }
        return PlainText;
    }

    public static LanguageInfo FromLanguageId(string? id)
    {
        if (string.IsNullOrEmpty(id))
        {
            return PlainText;
        }
        return ById.TryGetValue(id, out LanguageInfo? info) ? info : PlainText;
    }

    public static LanguageInfo PlainText => new(PlainTextId, PlainTextDisplay, Array.Empty<string>(), BuiltIn: true);

    public static IReadOnlyList<LanguageInfo> All => Languages;
}
