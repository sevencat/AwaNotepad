#include "common.h"
#include "Preferences.h"
#include "Localization.h"
#include "Util.h"

#include <cstdio>

static bool ParseBoolValue(const std::wstring& value, bool fallback)
{
    if (value == L"1" || util::IEquals(value, L"true") || util::IEquals(value, L"yes")) return true;
    if (value == L"0" || util::IEquals(value, L"false") || util::IEquals(value, L"no")) return false;
    return fallback;
}

std::wstring EditorPreferences::SettingsDirectory()
{
    return util::GetAppDataDir() + L"\\NotepadCpp";
}

std::wstring EditorPreferences::SettingsPath()
{
    return SettingsDirectory() + L"\\NotepadCpp.ini";
}

EditorPreferences EditorPreferences::Load()
{
    EditorPreferences prefs;
    std::vector<uint8_t> bytes;
    std::wstring error;
    if (!util::ReadAllBytes(SettingsPath(), bytes, error))
    {
        return prefs;
    }
    size_t offset = 0;
    if (bytes.size() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF) offset = 3;
    std::wstring text = util::Utf8ToWide(std::string((const char*)bytes.data() + offset, bytes.size() - offset));
    size_t start = 0;
    while (start <= text.size())
    {
        size_t eol = text.find(L'\n', start);
        std::wstring line = (eol == std::wstring::npos) ? text.substr(start) : text.substr(start, eol - start);
        if (!line.empty() && line.back() == L'\r') line.pop_back();
        line = util::Trim(line);
        if (!line.empty() && line[0] != L';' && line[0] != L'#' && line[0] != L'[')
        {
            size_t eq = line.find(L'=');
            if (eq != std::wstring::npos && eq > 0)
            {
                std::wstring key = util::Trim(line.substr(0, eq));
                std::wstring value = util::Trim(line.substr(eq + 1));
                prefs.Apply(key, value);
            }
        }
        if (eol == std::wstring::npos) break;
        start = eol + 1;
    }
    return prefs;
}

void EditorPreferences::Apply(const std::wstring& key, const std::wstring& value)
{
    std::wstring k = util::ToLower(key);
    if (k == L"fontfamily")
    {
        if (!util::Trim(value).empty()) fontFamily = value;
    }
    else if (k == L"uifontfamily")
    {
        if (!util::Trim(value).empty()) uiFontFamily = value;
    }
    else if (k == L"language")
    {
        if (!util::Trim(value).empty()) language = loc::NormalizeCode(value);
    }
    else if (k == L"fontsize")
    {
        bool ok = false;
        float v = util::ParseFloat(value, ok);
        if (ok && v >= 6.0f && v <= 72.0f) fontSize = v;
    }
    else if (k == L"tabsize")
    {
        bool ok = false;
        int v = util::ParseInt(value, ok);
        if (ok && v >= 1 && v <= 16) tabSize = v;
    }
    else if (k == L"insertspaces") insertSpaces = ParseBoolValue(value, insertSpaces);
    else if (k == L"darktheme") darkTheme = ParseBoolValue(value, darkTheme);
    else if (k == L"wordwrap") wordWrap = ParseBoolValue(value, wordWrap);
    else if (k == L"showlinenumbers") showLineNumbers = ParseBoolValue(value, showLineNumbers);
    else if (k == L"showindentguides") showIndentGuides = ParseBoolValue(value, showIndentGuides);
    else if (k == L"showtoolbar") showToolbar = ParseBoolValue(value, showToolbar);
    else if (k == L"showsidebar") showSidebar = ParseBoolValue(value, showSidebar);
    else if (k == L"singleinstance") singleInstance = ParseBoolValue(value, singleInstance);
    else if (k == L"sidebarroot") sidebarRoot = value;
    else if (k == L"recent")
    {
        recentFiles.clear();
        for (const auto& item : util::Split(value, L'|', true))
        {
            std::wstring trimmed = util::Trim(item);
            if (!trimmed.empty())
            {
                bool exists = false;
                for (const auto& existing : recentFiles)
                {
                    if (util::IEquals(existing, trimmed)) { exists = true; break; }
                }
                if (!exists) recentFiles.push_back(trimmed);
            }
        }
    }
}

void EditorPreferences::AddRecentFile(const std::wstring& path)
{
    if (util::Trim(path).empty()) return;
    recentFiles.erase(std::remove_if(recentFiles.begin(), recentFiles.end(),
        [&](const std::wstring& p) { return util::IEquals(p, path); }), recentFiles.end());
    recentFiles.insert(recentFiles.begin(), path);
    if (recentFiles.size() > 10)
    {
        recentFiles.resize(10);
    }
}

void EditorPreferences::ClearRecentFiles()
{
    recentFiles.clear();
}

void EditorPreferences::Save() const
{
    wchar_t sizeBuf[32];
    swprintf_s(sizeBuf, L"%.2f", fontSize);
    std::wstring text;
    text += L"; NotepadCpp settings (Notepad4.ini style)\r\n";
    text += L"FontFamily=" + fontFamily + L"\r\n";
    text += L"UiFontFamily=" + uiFontFamily + L"\r\n";
    text += L"Language=" + loc::NormalizeCode(language) + L"\r\n";
    text += L"FontSize=" + std::wstring(sizeBuf) + L"\r\n";
    text += L"TabSize=" + std::to_wstring(tabSize) + L"\r\n";
    text += L"InsertSpaces=" + std::wstring(insertSpaces ? L"1" : L"0") + L"\r\n";
    text += L"DarkTheme=" + std::wstring(darkTheme ? L"1" : L"0") + L"\r\n";
    text += L"WordWrap=" + std::wstring(wordWrap ? L"1" : L"0") + L"\r\n";
    text += L"ShowLineNumbers=" + std::wstring(showLineNumbers ? L"1" : L"0") + L"\r\n";
    text += L"ShowIndentGuides=" + std::wstring(showIndentGuides ? L"1" : L"0") + L"\r\n";
    text += L"ShowToolbar=" + std::wstring(showToolbar ? L"1" : L"0") + L"\r\n";
    text += L"ShowSidebar=" + std::wstring(showSidebar ? L"1" : L"0") + L"\r\n";
    text += L"SingleInstance=" + std::wstring(singleInstance ? L"1" : L"0") + L"\r\n";
    text += L"SidebarRoot=" + sidebarRoot + L"\r\n";
    text += L"Recent=" + util::Join(recentFiles, L"|") + L"\r\n";

    std::wstring dir = SettingsDirectory();
    ::CreateDirectoryW(dir.c_str(), nullptr);

    std::string utf8 = util::WideToUtf8(text);
    std::vector<uint8_t> data(utf8.begin(), utf8.end());
    std::wstring error;
    util::WriteAllBytes(SettingsPath(), data, error);
}
