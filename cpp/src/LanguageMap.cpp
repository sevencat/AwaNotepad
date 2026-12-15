#include "common.h"
#include "LanguageMap.h"
#include "Util.h"

namespace langmap
{
    static const std::vector<LanguageInfo>& Languages()
    {
        static const std::vector<LanguageInfo> list = {
            { L"json", L"JSON", { L".json" }, true },
            { L"jsonc", L"JSONC", { L".jsonc", L".code-workspace" }, true },
            { L"ini", L"INI / Config", { L".ini", L".cfg", L".conf", L".properties", L".inf", L".editorconfig" }, false },
            { L"yaml", L"YAML", { L".yml", L".yaml" }, false },
            { L"xml", L"XML / Markup", { L".xml", L".xaml", L".csproj", L".props", L".targets", L".config", L".svg", L".resx", L".manifest" }, false },
            { L"markdown", L"Markdown", { L".md", L".markdown" }, false },
            { L"sql", L"SQL", { L".sql" }, false },
            { L"csharp", L"C#", { L".cs", L".csx" }, false },
            { L"c", L"C / C++", { L".c", L".h", L".cpp", L".hpp", L".cc", L".hh", L".cxx", L".hxx" }, false },
            { L"javascript", L"JavaScript / TypeScript", { L".js", L".mjs", L".cjs", L".jsx", L".ts", L".tsx" }, false },
            { L"python", L"Python", { L".py", L".pyw", L".pyi" }, false },
            { L"css", L"CSS / SCSS", { L".css", L".scss", L".less", L".sass" }, false },
            { L"batch", L"Batch", { L".bat", L".cmd" }, false },
            { L"powershell", L"PowerShell", { L".ps1", L".psm1", L".psd1" }, false },
            { L"java", L"Java", { L".java" }, false },
            { L"go", L"Go", { L".go" }, false },
            { L"rust", L"Rust", { L".rs" }, false },
        };
        return list;
    }

    const std::wstring& PlainTextId()
    {
        static const std::wstring id;
        return id;
    }

    const LanguageInfo& PlainText()
    {
        static const LanguageInfo plain{ L"", L"Plain Text", {}, true };
        return plain;
    }

    const std::vector<LanguageInfo>& All()
    {
        return Languages();
    }

    const LanguageInfo& FromPath(const std::wstring& path)
    {
        if (path.empty()) return PlainText();
        std::wstring ext = util::Extension(path);
        if (!ext.empty())
        {
            for (const auto& lang : Languages())
            {
                for (const auto& e : lang.extensions)
                {
                    if (util::IEquals(e, ext)) return lang;
                }
            }
        }
        return PlainText();
    }

    const LanguageInfo& FromLanguageId(const std::wstring& id)
    {
        if (id.empty()) return PlainText();
        for (const auto& lang : Languages())
        {
            if (util::IEquals(lang.id, id)) return lang;
        }
        return PlainText();
    }
}
