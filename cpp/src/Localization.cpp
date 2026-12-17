#include "common.h"
#include "Localization.h"
#include "Util.h"

namespace loc
{
    const wchar_t* const ZhCnCode = L"zh-CN";
    const wchar_t* const EnUsCode = L"en-US";

    static Lang g_lang = Lang::ZhCn;

    static const std::unordered_map<std::wstring, std::wstring>& ZhTable()
    {
        static const std::unordered_map<std::wstring, std::wstring> table = {
            { L"app.name", L"NotepadCpp" },
            { L"tab.untitled", L"无标题-{0}" },
            { L"menu.file", L"文件(&F)" },
            { L"menu.edit", L"编辑(&E)" },
            { L"menu.search", L"搜索(&S)" },
            { L"menu.view", L"视图(&V)" },
            { L"menu.encoding", L"编码(&N)" },
            { L"menu.lineEndings", L"行尾(E)" },
            { L"menu.syntax", L"语法(&L)" },
            { L"menu.help", L"帮助(&H)" },

            { L"menu.file.newTab", L"新建标签页(&N)\tCtrl+N" },
            { L"menu.file.open", L"打开(&O)...\tCtrl+O" },
            { L"menu.file.openFolder", L"打开文件夹(&F)...\tCtrl+Shift+O" },
            { L"menu.file.save", L"保存(&S)\tCtrl+S" },
            { L"menu.file.saveAs", L"另存为(&A)...\tF6" },
            { L"menu.file.revert", L"重新加载(&R)\tF5" },
            { L"menu.file.recent", L"最近打开(&R)" },
            { L"menu.file.recentEmpty", L"（空）" },
            { L"menu.file.closeTab", L"关闭标签页(&C)\tCtrl+W" },
            { L"menu.file.exit", L"退出(&X)\tAlt+F4" },

            { L"menu.edit.undo", L"撤销(&U)\tCtrl+Z" },
            { L"menu.edit.redo", L"重做(&R)\tCtrl+Y" },
            { L"menu.edit.cut", L"剪切(&T)\tCtrl+X" },
            { L"menu.edit.copy", L"复制(&C)\tCtrl+C" },
            { L"menu.edit.paste", L"粘贴(&P)\tCtrl+V" },
            { L"menu.edit.selectAll", L"全选(&A)\tCtrl+A" },
            { L"menu.edit.duplicateLine", L"复制当前行(&D)\tCtrl+D" },
            { L"menu.edit.deleteLine", L"删除当前行(&L)\tCtrl+Shift+D" },
            { L"menu.edit.moveLineUp", L"上移当前行(&U)\tAlt+Up" },
            { L"menu.edit.moveLineDown", L"下移当前行(&W)\tAlt+Down" },
            { L"menu.edit.joinLines", L"合并行(&J)\tCtrl+J" },
            { L"menu.edit.transposeLines", L"交换相邻行(&T)\tAlt+S" },
            { L"menu.edit.trimTrailing", L"清除行尾空白(&B)\tAlt+T" },
            { L"menu.edit.removeBlankLines", L"删除空行(&B)\tAlt+R" },
            { L"menu.edit.mergeBlankLines", L"合并多余空行(&M)\tAlt+B" },
            { L"menu.edit.sortAsc", L"行升序排序(&A)\tAlt+O" },
            { L"menu.edit.sortDesc", L"行降序排序(&D)" },
            { L"menu.edit.upperCase", L"转为大写(&U)\tCtrl+Shift+U" },
            { L"menu.edit.lowerCase", L"转为小写(&L)\tCtrl+U" },
            { L"menu.edit.invertCase", L"反转大小写(&I)\tCtrl+Alt+U" },
            { L"menu.edit.titleCase", L"转为标题大小写(&T)" },
            { L"menu.edit.sentenceCase", L"转为句首大小写(&S)" },
            { L"menu.edit.insertDateTime", L"插入日期时间(&D)\tCtrl+F5" },
            { L"menu.edit.insertShortDate", L"插入短日期(&S)" },
            { L"menu.edit.insertUtcDateTime", L"插入 UTC 日期时间(&U)" },
            { L"menu.edit.insertUnixTimestamp", L"插入 Unix 时间戳(&U)" },
            { L"menu.edit.insertGuid", L"插入 GUID(&G)" },

            { L"menu.search.find", L"查找(&F)...\tCtrl+F" },
            { L"menu.search.replace", L"替换(&R)...\tCtrl+H" },
            { L"menu.search.goToLine", L"转到行(&G)...\tCtrl+G" },

            { L"menu.view.wordWrap", L"自动换行(&W)\tCtrl+Shift+W" },
            { L"menu.view.lineNumbers", L"显示行号(&N)\tCtrl+Shift+N" },
            { L"menu.view.indentGuides", L"显示缩进参考线(&G)\tCtrl+Shift+G" },
            { L"menu.view.showToolbar", L"显示工具栏(&T)\tCtrl+F11" },
            { L"menu.view.showSidebar", L"显示侧边栏(&S)\tCtrl+Shift+B" },
            { L"menu.view.zoomIn", L"放大(&I)\tCtrl++" },
            { L"menu.view.zoomOut", L"缩小(&O)\tCtrl+-" },
            { L"menu.view.resetZoom", L"重置缩放(&R)\tCtrl+0" },
            { L"menu.view.darkMode", L"深色模式(&D)" },
            { L"menu.view.settings", L"设置(&S)...\tCtrl+F12" },
            { L"menu.view.uiLanguage", L"界面语言(&U)" },
            { L"menu.view.languageZh", L"中文" },
            { L"menu.view.languageEn", L"English" },

            { L"menu.encoding.ansi", L"ANSI(&A)" },
            { L"menu.encoding.utf8", L"UTF-8(&8)" },
            { L"menu.encoding.utf8Bom", L"UTF-8 BOM(&B)" },
            { L"menu.encoding.utf16Le", L"UTF-16 LE BOM(&L)" },
            { L"menu.encoding.utf16Be", L"UTF-16 BE BOM(&B)" },
            { L"menu.encoding.oem", L"OEM(&O)" },

            { L"menu.eol.crlf", L"Windows (CR+LF)(&W)" },
            { L"menu.eol.lf", L"Unix/macOS (LF)(&U)" },
            { L"menu.eol.cr", L"Classic Mac OS (CR)(&M)" },

            { L"menu.help.about", L"关于 NotepadCpp(&A)..." },

            { L"toolbar.newTab", L"新建标签页" },
            { L"toolbar.open", L"打开文件" },
            { L"toolbar.openFolder", L"打开文件夹" },
            { L"toolbar.sidebar", L"切换侧边栏" },
            { L"toolbar.save", L"保存" },
            { L"toolbar.undo", L"撤销" },
            { L"toolbar.redo", L"重做" },
            { L"toolbar.cut", L"剪切" },
            { L"toolbar.copy", L"复制" },
            { L"toolbar.paste", L"粘贴" },
            { L"toolbar.find", L"查找" },
            { L"toolbar.replace", L"替换" },
            { L"toolbar.wordWrap", L"自动换行" },
            { L"toolbar.goToLine", L"转到行" },
            { L"toolbar.toggleTheme", L"切换深色/浅色主题" },
            { L"toolbar.settings", L"设置" },

            { L"status.position", L"行 {0}，列 {1}" },
            { L"status.wrap", L"自动换行" },
            { L"status.noWrap", L"不换行" },
            { L"status.readOnly", L"只读" },
            { L"status.largeFile", L"大文件" },
            { L"status.mode", L"{0} | {1}" },

            { L"lang.plainText", L"纯文本" },
            { L"lang.json", L"JSON" },
            { L"lang.jsonc", L"JSONC" },
            { L"lang.ini", L"INI / 配置" },
            { L"lang.yaml", L"YAML" },
            { L"lang.xml", L"XML / 标记" },
            { L"lang.markdown", L"Markdown" },
            { L"lang.sql", L"SQL" },
            { L"lang.csharp", L"C#" },
            { L"lang.c", L"C / C++" },
            { L"lang.javascript", L"JavaScript / TypeScript" },
            { L"lang.python", L"Python" },
            { L"lang.css", L"CSS / SCSS" },
            { L"lang.batch", L"批处理" },
            { L"lang.powershell", L"PowerShell" },
            { L"lang.java", L"Java" },
            { L"lang.go", L"Go" },
            { L"lang.rust", L"Rust" },

            { L"dialog.ok", L"确定" },
            { L"dialog.cancel", L"取消" },
            { L"dialog.apply", L"应用" },
            { L"dialog.close", L"关闭" },
            { L"dialog.go", L"转到" },

            { L"about.title", L"关于 NotepadCpp" },
            { L"about.version", L"NotepadCpp 1.0" },
            { L"about.description", L"一款面向 Windows 的轻量级多标签文本与代码编辑器，基于 WTL 界面与 Notepad4 的 Scintilla 编辑器引擎构建。" },
            { L"about.modeledAfter", L"界面与功能设置参照 Notepad4 (Notepad2++)。" },
            { L"about.engine", L"编辑器引擎：Scintilla（Notepad4 定制版，Direct2D / DirectWrite 渲染）" },
            { L"about.settings", L"配置文件：{0}" },

            { L"settings.title", L"设置" },
            { L"settings.uiFont", L"界面字体：" },
            { L"settings.editorFont", L"编辑器字体：" },
            { L"settings.fontSize", L"编辑器字号：" },
            { L"settings.tabSize", L"制表符宽度：" },
            { L"settings.insertSpaces", L"缩进使用空格而不是制表符" },
            { L"settings.wordWrap", L"自动换行" },
            { L"settings.lineNumbers", L"显示行号" },
            { L"settings.indentGuides", L"显示缩进参考线" },
            { L"settings.showToolbar", L"显示工具栏" },
            { L"settings.darkTheme", L"深色主题" },
            { L"settings.language", L"界面语言：" },
            { L"settings.fontFilter", L"筛选字体..." },
            { L"settings.languageZh", L"中文" },
            { L"settings.languageEn", L"English" },
            { L"settings.error.fontFamily", L"字体名称不能为空。" },
            { L"settings.error.fontSize", L"编辑器字号必须在 6 到 72 之间。" },
            { L"settings.error.tabSize", L"制表符宽度必须在 1 到 16 之间。" },
            { L"settings.singleInstance", L"打开文件时使用现有实例（取消则在新实例中打开）" },
            { L"settings.shellSection", L"Windows 资源管理器右键菜单" },
            { L"settings.fileContextMenu", L"添加到文件右键菜单" },
            { L"settings.folderContextMenu", L"添加到文件夹右键菜单" },
            { L"settings.shellError", L"更新右键菜单失败：" },

            { L"sidebar.title", L"资源管理器" },
            { L"sidebar.empty", L"尚未打开文件夹" },
            { L"sidebar.openFolder", L"打开文件夹" },

            { L"goto.title", L"转到行" },
            { L"goto.lineLabel", L"行号（1 - {0}）：" },
            { L"goto.colLabel", L"列号：" },
            { L"goto.linePlaceholder", L"输入行号" },
            { L"goto.colPlaceholder", L"列号（可选）" },
            { L"goto.error.line", L"请输入 1 到 {0} 之间的行号。" },
            { L"goto.error.col", L"请输入有效的列号。" },

            { L"message.saveChanges", L"是否保存对“{0}”的更改？" },
            { L"message.revert", L"确定将“{0}”还原为上次保存的版本吗？" },
            { L"message.fileDialogUnavailable", L"文件对话框服务不可用。" },

            { L"error.title", L"NotepadCpp" },
        };
        return table;
    }

    static const std::unordered_map<std::wstring, std::wstring>& EnTable()
    {
        static const std::unordered_map<std::wstring, std::wstring> table = {
            { L"app.name", L"NotepadCpp" },
            { L"tab.untitled", L"Untitled-{0}" },
            { L"menu.file", L"&File" },
            { L"menu.edit", L"&Edit" },
            { L"menu.search", L"&Search" },
            { L"menu.view", L"&View" },
            { L"menu.encoding", L"E&ncoding" },
            { L"menu.lineEndings", L"&Line Endings" },
            { L"menu.syntax", L"&Syntax" },
            { L"menu.help", L"&Help" },

            { L"menu.file.newTab", L"&New Tab\tCtrl+N" },
            { L"menu.file.open", L"&Open...\tCtrl+O" },
            { L"menu.file.openFolder", L"Open &Folder...\tCtrl+Shift+O" },
            { L"menu.file.save", L"&Save\tCtrl+S" },
            { L"menu.file.saveAs", L"Save &As...\tF6" },
            { L"menu.file.revert", L"Re&vert\tF5" },
            { L"menu.file.recent", L"&Recent" },
            { L"menu.file.recentEmpty", L"(Empty)" },
            { L"menu.file.closeTab", L"&Close Tab\tCtrl+W" },
            { L"menu.file.exit", L"E&xit\tAlt+F4" },

            { L"menu.edit.undo", L"&Undo\tCtrl+Z" },
            { L"menu.edit.redo", L"&Redo\tCtrl+Y" },
            { L"menu.edit.cut", L"Cu&t\tCtrl+X" },
            { L"menu.edit.copy", L"&Copy\tCtrl+C" },
            { L"menu.edit.paste", L"&Paste\tCtrl+V" },
            { L"menu.edit.selectAll", L"Select &All\tCtrl+A" },
            { L"menu.edit.duplicateLine", L"&Duplicate Line\tCtrl+D" },
            { L"menu.edit.deleteLine", L"De&lete Line\tCtrl+Shift+D" },
            { L"menu.edit.moveLineUp", L"Move Line &Up\tAlt+Up" },
            { L"menu.edit.moveLineDown", L"Move Line Do&wn\tAlt+Down" },
            { L"menu.edit.joinLines", L"&Join Lines\tCtrl+J" },
            { L"menu.edit.transposeLines", L"&Transpose Lines\tAlt+S" },
            { L"menu.edit.trimTrailing", L"Trim Trailing &Blanks\tAlt+T" },
            { L"menu.edit.removeBlankLines", L"Remove &Blank Lines\tAlt+R" },
            { L"menu.edit.mergeBlankLines", L"Merge Blank Lines\tAlt+B" },
            { L"menu.edit.sortAsc", L"Sort Lines &Ascending\tAlt+O" },
            { L"menu.edit.sortDesc", L"Sort Lines &Descending" },
            { L"menu.edit.upperCase", L"&Upper Case\tCtrl+Shift+U" },
            { L"menu.edit.lowerCase", L"&Lower Case\tCtrl+U" },
            { L"menu.edit.invertCase", L"&Invert Case\tCtrl+Alt+U" },
            { L"menu.edit.titleCase", L"&Title Case" },
            { L"menu.edit.sentenceCase", L"&Sentence Case" },
            { L"menu.edit.insertDateTime", L"Insert &Date Time\tCtrl+F5" },
            { L"menu.edit.insertShortDate", L"Insert Short &Date" },
            { L"menu.edit.insertUtcDateTime", L"Insert &UTC Date Time" },
            { L"menu.edit.insertUnixTimestamp", L"Insert Unix Time&stamp" },
            { L"menu.edit.insertGuid", L"Insert &GUID" },

            { L"menu.search.find", L"&Find...\tCtrl+F" },
            { L"menu.search.replace", L"&Replace...\tCtrl+H" },
            { L"menu.search.goToLine", L"&Go To Line...\tCtrl+G" },

            { L"menu.view.wordWrap", L"Word W&rap\tCtrl+Shift+W" },
            { L"menu.view.lineNumbers", L"Line &Numbers\tCtrl+Shift+N" },
            { L"menu.view.indentGuides", L"Indentation &Guides\tCtrl+Shift+G" },
            { L"menu.view.showToolbar", L"Show &Toolbar\tCtrl+F11" },
            { L"menu.view.showSidebar", L"Show &Sidebar\tCtrl+Shift+B" },
            { L"menu.view.zoomIn", L"Zoom &In\tCtrl++" },
            { L"menu.view.zoomOut", L"Zoom &Out\tCtrl+-" },
            { L"menu.view.resetZoom", L"Reset Zoom\tCtrl+0" },
            { L"menu.view.darkMode", L"&Dark Mode" },
            { L"menu.view.settings", L"&Settings...\tCtrl+F12" },
            { L"menu.view.uiLanguage", L"&UI Language" },
            { L"menu.view.languageZh", L"中文" },
            { L"menu.view.languageEn", L"English" },

            { L"menu.encoding.ansi", L"&ANSI" },
            { L"menu.encoding.utf8", L"UTF-&8" },
            { L"menu.encoding.utf8Bom", L"UTF-8 B&OM" },
            { L"menu.encoding.utf16Le", L"UTF-16&LE BOM" },
            { L"menu.encoding.utf16Be", L"UTF-16&BE BOM" },
            { L"menu.encoding.oem", L"&OEM" },

            { L"menu.eol.crlf", L"&Windows (CR+LF)" },
            { L"menu.eol.lf", L"&Unix/macOS (LF)" },
            { L"menu.eol.cr", L"Classic &Mac OS (CR)" },

            { L"menu.help.about", L"&About NotepadCpp..." },

            { L"toolbar.newTab", L"New tab" },
            { L"toolbar.open", L"Open file" },
            { L"toolbar.openFolder", L"Open folder" },
            { L"toolbar.sidebar", L"Toggle sidebar" },
            { L"toolbar.save", L"Save" },
            { L"toolbar.undo", L"Undo" },
            { L"toolbar.redo", L"Redo" },
            { L"toolbar.cut", L"Cut" },
            { L"toolbar.copy", L"Copy" },
            { L"toolbar.paste", L"Paste" },
            { L"toolbar.find", L"Find" },
            { L"toolbar.replace", L"Replace" },
            { L"toolbar.wordWrap", L"Word wrap" },
            { L"toolbar.goToLine", L"Go to line" },
            { L"toolbar.toggleTheme", L"Toggle dark/light theme" },
            { L"toolbar.settings", L"Settings" },

            { L"status.position", L"Ln {0}, Col {1}" },
            { L"status.wrap", L"Wrap" },
            { L"status.noWrap", L"NoWrap" },
            { L"status.readOnly", L"RO" },
            { L"status.largeFile", L"Large file" },
            { L"status.mode", L"{0} | {1}" },

            { L"lang.plainText", L"Plain Text" },
            { L"lang.json", L"JSON" },
            { L"lang.jsonc", L"JSONC" },
            { L"lang.ini", L"INI / Config" },
            { L"lang.yaml", L"YAML" },
            { L"lang.xml", L"XML / Markup" },
            { L"lang.markdown", L"Markdown" },
            { L"lang.sql", L"SQL" },
            { L"lang.csharp", L"C#" },
            { L"lang.c", L"C / C++" },
            { L"lang.javascript", L"JavaScript / TypeScript" },
            { L"lang.python", L"Python" },
            { L"lang.css", L"CSS / SCSS" },
            { L"lang.batch", L"Batch" },
            { L"lang.powershell", L"PowerShell" },
            { L"lang.java", L"Java" },
            { L"lang.go", L"Go" },
            { L"lang.rust", L"Rust" },

            { L"dialog.ok", L"OK" },
            { L"dialog.cancel", L"Cancel" },
            { L"dialog.apply", L"Apply" },
            { L"dialog.close", L"Close" },
            { L"dialog.go", L"Go" },

            { L"about.title", L"About NotepadCpp" },
            { L"about.version", L"NotepadCpp 1.0" },
            { L"about.description", L"A lightweight multi-tab text and code editor for Windows, built with WTL and the Scintilla editor engine from Notepad4." },
            { L"about.modeledAfter", L"Interface and feature set modeled after Notepad4 (Notepad2++)." },
            { L"about.engine", L"Editor engine: Scintilla (Notepad4 fork, Direct2D / DirectWrite rendering)" },
            { L"about.settings", L"Settings: {0}" },

            { L"settings.title", L"Settings" },
            { L"settings.uiFont", L"UI font:" },
            { L"settings.editorFont", L"Editor font:" },
            { L"settings.fontSize", L"Editor font size:" },
            { L"settings.tabSize", L"Tab size:" },
            { L"settings.insertSpaces", L"Insert spaces instead of tabs" },
            { L"settings.wordWrap", L"Word wrap" },
            { L"settings.lineNumbers", L"Show line numbers" },
            { L"settings.indentGuides", L"Show indentation guides" },
            { L"settings.showToolbar", L"Show toolbar" },
            { L"settings.darkTheme", L"Dark theme" },
            { L"settings.language", L"Language:" },
            { L"settings.fontFilter", L"Filter fonts..." },
            { L"settings.languageZh", L"中文" },
            { L"settings.languageEn", L"English" },
            { L"settings.error.fontFamily", L"Font family cannot be empty." },
            { L"settings.error.fontSize", L"Editor font size must be between 6 and 72." },
            { L"settings.error.tabSize", L"Tab size must be between 1 and 16." },
            { L"settings.singleInstance", L"Open files in the existing instance (uncheck to open a new instance)" },
            { L"settings.shellSection", L"Windows Explorer context menu" },
            { L"settings.fileContextMenu", L"Add to file context menu" },
            { L"settings.folderContextMenu", L"Add to folder context menu" },
            { L"settings.shellError", L"Failed to update context menu: " },

            { L"sidebar.title", L"Explorer" },
            { L"sidebar.empty", L"No folder opened" },
            { L"sidebar.openFolder", L"Open Folder" },

            { L"goto.title", L"Go To Line" },
            { L"goto.lineLabel", L"Line (1 - {0}):" },
            { L"goto.colLabel", L"Column:" },
            { L"goto.linePlaceholder", L"Line number" },
            { L"goto.colPlaceholder", L"Column (optional)" },
            { L"goto.error.line", L"Enter a line number between 1 and {0}." },
            { L"goto.error.col", L"Enter a valid column number." },

            { L"message.saveChanges", L"Do you want to save changes to \"{0}\"?" },
            { L"message.revert", L"Revert \"{0}\" to the last saved version?" },
            { L"message.fileDialogUnavailable", L"File dialog service is not available." },

            { L"error.title", L"NotepadCpp" },
        };
        return table;
    }

    static const std::unordered_map<std::wstring, std::wstring>& LanguageKeys()
    {
        static const std::unordered_map<std::wstring, std::wstring> map = {
            { L"plaintext", L"lang.plainText" },
            { L"json", L"lang.json" },
            { L"jsonc", L"lang.jsonc" },
            { L"ini", L"lang.ini" },
            { L"yaml", L"lang.yaml" },
            { L"xml", L"lang.xml" },
            { L"markdown", L"lang.markdown" },
            { L"sql", L"lang.sql" },
            { L"csharp", L"lang.csharp" },
            { L"c", L"lang.c" },
            { L"javascript", L"lang.javascript" },
            { L"python", L"lang.python" },
            { L"css", L"lang.css" },
            { L"batch", L"lang.batch" },
            { L"powershell", L"lang.powershell" },
            { L"java", L"lang.java" },
            { L"go", L"lang.go" },
            { L"rust", L"lang.rust" },
        };
        return map;
    }

    Lang CurrentLanguage()
    {
        return g_lang;
    }

    bool IsZh()
    {
        return g_lang == Lang::ZhCn;
    }

    std::wstring Code()
    {
        return g_lang == Lang::EnUs ? EnUsCode : ZhCnCode;
    }

    std::wstring NormalizeCode(const std::wstring& code)
    {
        std::wstring trimmed = util::Trim(code);
        if (trimmed.empty()) return ZhCnCode;
        if (util::IEquals(trimmed, EnUsCode) || util::IEquals(trimmed, L"en") || util::IStartsWith(trimmed, L"en-"))
        {
            return EnUsCode;
        }
        return ZhCnCode;
    }

    void SetLanguage(const std::wstring& code)
    {
        std::wstring normalized = NormalizeCode(code);
        g_lang = (normalized == EnUsCode) ? Lang::EnUs : Lang::ZhCn;
    }

    void SetLanguageCode(const std::string& code)
    {
        std::wstring wide;
        int n = ::MultiByteToWideChar(CP_UTF8, 0, code.c_str(), (int)code.size(), nullptr, 0);
        if (n > 0)
        {
            wide.resize((size_t)n);
            ::MultiByteToWideChar(CP_UTF8, 0, code.c_str(), (int)code.size(), wide.data(), n);
        }
        SetLanguage(wide);
    }

    const std::wstring& T(const std::wstring& key)
    {
        const auto& table = (g_lang == Lang::EnUs) ? EnTable() : ZhTable();
        auto it = table.find(key);
        if (it != table.end()) return it->second;
        // Return a stable reference to the key for missing entries.
        static std::unordered_map<std::wstring, std::wstring> missing;
        auto mit = missing.find(key);
        if (mit == missing.end()) mit = missing.emplace(key, key).first;
        return mit->second;
    }

    std::wstring Format(const std::wstring& key, std::initializer_list<std::wstring> args)
    {
        std::wstring fmt = T(key);
        size_t i = 0;
        for (const auto& arg : args)
        {
            std::wstring token = L"{" + std::to_wstring(i) + L"}";
            fmt = util::ReplaceAll(fmt, token, arg);
            ++i;
        }
        return fmt;
    }

    std::wstring LanguageDisplayName(const LanguageInfo& lang)
    {
        if (lang.id.empty())
        {
            return T(L"lang.plainText");
        }
        const auto& keys = LanguageKeys();
        auto it = keys.find(lang.id);
        if (it != keys.end())
        {
            return T(it->second);
        }
        return lang.displayName;
    }
}
