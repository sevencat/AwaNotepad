using System;
using System.Collections.Generic;
using AwAUI.UI;

namespace AwaNotepad.Services;

public enum UiLanguage
{
    ZhCn,
    EnUs,
}

/// <summary>
/// UI localization service. Default language is Simplified Chinese (zh-CN);
/// English (en-US) is also supported.
/// </summary>
public static class Localization
{
    public const string ZhCnCode = "zh-CN";
    public const string EnUsCode = "en-US";

    private static readonly Dictionary<string, string> Zh = new(StringComparer.Ordinal)
    {
        ["app.name"] = "AwaNotepad",
        ["tab.untitled"] = "无标题-{0}",
        ["menu.file"] = "文件(&F)",
        ["menu.edit"] = "编辑(&E)",
        ["menu.search"] = "搜索(&S)",
        ["menu.view"] = "视图(&V)",
        ["menu.encoding"] = "编码(&N)",
        ["menu.lineEndings"] = "行尾(E)",
        ["menu.syntax"] = "语法(&L)",
        ["menu.help"] = "帮助(&H)",

        ["menu.file.newTab"] = "新建标签页(&N)\tCtrl+N",
        ["menu.file.open"] = "打开(&O)...\tCtrl+O",
        ["menu.file.openFolder"] = "打开文件夹(&F)...\tCtrl+Shift+O",
        ["menu.file.save"] = "保存(&S)\tCtrl+S",
        ["menu.file.saveAs"] = "另存为(&A)...\tF6",
        ["menu.file.revert"] = "重新加载(&R)\tF5",
        ["menu.file.recent"] = "最近打开(&R)",
        ["menu.file.recentEmpty"] = "（空）",
        ["menu.file.closeTab"] = "关闭标签页(&C)\tCtrl+W",
        ["menu.file.exit"] = "退出(&X)\tAlt+F4",

        ["menu.edit.undo"] = "撤销(&U)\tCtrl+Z",
        ["menu.edit.redo"] = "重做(&R)\tCtrl+Y",
        ["menu.edit.cut"] = "剪切(&T)\tCtrl+X",
        ["menu.edit.copy"] = "复制(&C)\tCtrl+C",
        ["menu.edit.paste"] = "粘贴(&P)\tCtrl+V",
        ["menu.edit.selectAll"] = "全选(&A)\tCtrl+A",
        ["menu.edit.duplicateLine"] = "复制当前行(&D)\tCtrl+D",
        ["menu.edit.deleteLine"] = "删除当前行(&L)\tCtrl+Shift+D",
        ["menu.edit.moveLineUp"] = "上移当前行(&U)\tAlt+Up",
        ["menu.edit.moveLineDown"] = "下移当前行(&W)\tAlt+Down",
        ["menu.edit.joinLines"] = "合并行(&J)\tCtrl+J",
        ["menu.edit.transposeLines"] = "交换相邻行(&T)\tAlt+S",
        ["menu.edit.trimTrailing"] = "清除行尾空白(&B)\tAlt+T",
        ["menu.edit.removeBlankLines"] = "删除空行(&B)\tAlt+R",
        ["menu.edit.mergeBlankLines"] = "合并多余空行(&M)\tAlt+B",
        ["menu.edit.sortAsc"] = "行升序排序(&A)\tAlt+O",
        ["menu.edit.sortDesc"] = "行降序排序(&D)",
        ["menu.edit.upperCase"] = "转为大写(&U)\tCtrl+Shift+U",
        ["menu.edit.lowerCase"] = "转为小写(&L)\tCtrl+U",
        ["menu.edit.invertCase"] = "反转大小写(&I)\tCtrl+Alt+U",
        ["menu.edit.titleCase"] = "转为标题大小写(&T)",
        ["menu.edit.sentenceCase"] = "转为句首大小写(&S)",
        ["menu.edit.insertDateTime"] = "插入日期时间(&D)\tCtrl+F5",
        ["menu.edit.insertShortDate"] = "插入短日期(&S)",
        ["menu.edit.insertUtcDateTime"] = "插入 UTC 日期时间(&U)",
        ["menu.edit.insertUnixTimestamp"] = "插入 Unix 时间戳(&U)",
        ["menu.edit.insertGuid"] = "插入 GUID(&G)",

        ["menu.search.find"] = "查找(&F)...\tCtrl+F",
        ["menu.search.replace"] = "替换(&R)...\tCtrl+H",
        ["menu.search.goToLine"] = "转到行(&G)...\tCtrl+G",

        ["menu.view.wordWrap"] = "自动换行(&W)\tCtrl+Shift+W",
        ["menu.view.lineNumbers"] = "显示行号(&N)\tCtrl+Shift+N",
        ["menu.view.indentGuides"] = "显示缩进参考线(&G)\tCtrl+Shift+G",
        ["menu.view.showToolbar"] = "显示工具栏(&T)\tCtrl+F11",
        ["menu.view.showSidebar"] = "显示侧边栏(&S)\tCtrl+Shift+B",
        ["menu.view.zoomIn"] = "放大(&I)\tCtrl++",
        ["menu.view.zoomOut"] = "缩小(&O)\tCtrl+-",
        ["menu.view.resetZoom"] = "重置缩放(&R)\tCtrl+0",
        ["menu.view.darkMode"] = "深色模式(&D)",
        ["menu.view.settings"] = "设置(&S)...\tCtrl+F12",
        ["menu.view.uiLanguage"] = "界面语言(&U)",
        ["menu.view.languageZh"] = "中文",
        ["menu.view.languageEn"] = "English",

        ["menu.encoding.ansi"] = "ANSI(&A)",
        ["menu.encoding.utf8"] = "UTF-8(&8)",
        ["menu.encoding.utf8Bom"] = "UTF-8 BOM(&B)",
        ["menu.encoding.utf16Le"] = "UTF-16 LE BOM(&L)",
        ["menu.encoding.utf16Be"] = "UTF-16 BE BOM(&B)",
        ["menu.encoding.oem"] = "OEM(&O)",

        ["menu.eol.crlf"] = "Windows (CR+LF)(&W)",
        ["menu.eol.lf"] = "Unix/macOS (LF)(&U)",
        ["menu.eol.cr"] = "Classic Mac OS (CR)(&M)",

        ["menu.help.about"] = "关于 AwaNotepad(&A)...",

        ["toolbar.newTab"] = "新建标签页",
        ["toolbar.open"] = "打开文件",
        ["toolbar.openFolder"] = "打开文件夹",
        ["toolbar.sidebar"] = "切换侧边栏",
        ["toolbar.save"] = "保存",
        ["toolbar.undo"] = "撤销",
        ["toolbar.redo"] = "重做",
        ["toolbar.cut"] = "剪切",
        ["toolbar.copy"] = "复制",
        ["toolbar.paste"] = "粘贴",
        ["toolbar.find"] = "查找",
        ["toolbar.replace"] = "替换",
        ["toolbar.wordWrap"] = "自动换行",
        ["toolbar.goToLine"] = "转到行",
        ["toolbar.toggleTheme"] = "切换深色/浅色主题",
        ["toolbar.settings"] = "设置",
        ["toolbar.markdownPreview"] = "Markdown 预览",
        ["preview.title"] = "Markdown 预览",
        ["preview.close"] = "关闭预览",

        ["status.position"] = "行 {0}，列 {1}",
        ["status.wrap"] = "自动换行",
        ["status.noWrap"] = "不换行",
        ["status.readOnly"] = "只读",
        ["status.largeFile"] = "大文件",
        ["status.mode"] = "{0} | {1}",

        ["lang.plainText"] = "纯文本",
        ["lang.json"] = "JSON",
        ["lang.jsonc"] = "JSONC",
        ["lang.ini"] = "INI / 配置",
        ["lang.yaml"] = "YAML",
        ["lang.xml"] = "XML / 标记",
        ["lang.markdown"] = "Markdown",
        ["lang.sql"] = "SQL",
        ["lang.csharp"] = "C#",
        ["lang.c"] = "C / C++",
        ["lang.javascript"] = "JavaScript / TypeScript",
        ["lang.python"] = "Python",
        ["lang.css"] = "CSS / SCSS",
        ["lang.batch"] = "批处理",
        ["lang.powershell"] = "PowerShell",
        ["lang.java"] = "Java",
        ["lang.go"] = "Go",
        ["lang.rust"] = "Rust",

        ["dialog.ok"] = "确定",
        ["dialog.cancel"] = "取消",
        ["dialog.apply"] = "应用",
        ["dialog.close"] = "关闭",
        ["dialog.go"] = "转到",

        ["about.title"] = "关于 AwaNotepad",
        ["about.version"] = "AwaNotepad 1.0",
        ["about.description"] = "一款面向 Windows 的轻量级多标签文本与代码编辑器，基于 AwAUI 界面框架与 monac 编辑器引擎构建。",
        ["about.modeledAfter"] = "界面与功能设置参照 Notepad4 (Notepad2++)。",
        ["about.engine"] = "编辑器引擎：monac（C17 / Direct2D / DirectWrite）",
        ["about.settings"] = "配置文件：{0}",

        ["settings.title"] = "设置",
        ["settings.uiFont"] = "界面字体：",
        ["settings.editorFont"] = "编辑器字体：",
        ["settings.fontSize"] = "编辑器字号：",
        ["settings.tabSize"] = "制表符宽度：",
        ["settings.insertSpaces"] = "缩进使用空格而不是制表符",
        ["settings.wordWrap"] = "自动换行",
        ["settings.lineNumbers"] = "显示行号",
        ["settings.indentGuides"] = "显示缩进参考线",
        ["settings.showToolbar"] = "显示工具栏",
        ["settings.darkTheme"] = "深色主题",
        ["settings.language"] = "界面语言：",
        ["settings.fontFilter"] = "筛选字体...",
        ["settings.languageZh"] = "中文",
        ["settings.languageEn"] = "English",
        ["settings.error.fontFamily"] = "字体名称不能为空。",
        ["settings.error.fontSize"] = "编辑器字号必须在 6 到 72 之间。",
        ["settings.error.tabSize"] = "制表符宽度必须在 1 到 16 之间。",
        ["settings.shellSection"] = "Windows 资源管理器右键菜单",
        ["settings.fileContextMenu"] = "添加到文件右键菜单",
        ["settings.folderContextMenu"] = "添加到文件夹右键菜单",
        ["settings.shellError"] = "更新右键菜单失败：",

        ["sidebar.title"] = "资源管理器",
        ["sidebar.empty"] = "尚未打开文件夹",
        ["sidebar.openFolder"] = "打开文件夹",

        ["goto.title"] = "转到行",
        ["goto.lineLabel"] = "行号（1 - {0}）：",
        ["goto.colLabel"] = "列号：",
        ["goto.linePlaceholder"] = "输入行号",
        ["goto.colPlaceholder"] = "列号（可选）",
        ["goto.error.line"] = "请输入 1 到 {0} 之间的行号。",
        ["goto.error.col"] = "请输入有效的列号。",

        ["message.saveChanges"] = "是否保存对“{0}”的更改？",
        ["message.revert"] = "确定将“{0}”还原为上次保存的版本吗？",
        ["message.fileDialogUnavailable"] = "文件对话框服务不可用。",

        ["error.title"] = "AwaNotepad",
    };

    private static readonly Dictionary<string, string> En = new(StringComparer.Ordinal)
    {
        ["app.name"] = "AwaNotepad",
        ["tab.untitled"] = "Untitled-{0}",
        ["menu.file"] = "&File",
        ["menu.edit"] = "&Edit",
        ["menu.search"] = "&Search",
        ["menu.view"] = "&View",
        ["menu.encoding"] = "E&ncoding",
        ["menu.lineEndings"] = "&Line Endings",
        ["menu.syntax"] = "&Syntax",
        ["menu.help"] = "&Help",

        ["menu.file.newTab"] = "&New Tab\tCtrl+N",
        ["menu.file.open"] = "&Open...\tCtrl+O",
        ["menu.file.openFolder"] = "Open &Folder...\tCtrl+Shift+O",
        ["menu.file.save"] = "&Save\tCtrl+S",
        ["menu.file.saveAs"] = "Save &As...\tF6",
        ["menu.file.revert"] = "Re&vert\tF5",
        ["menu.file.recent"] = "&Recent",
        ["menu.file.recentEmpty"] = "(Empty)",
        ["menu.file.closeTab"] = "&Close Tab\tCtrl+W",
        ["menu.file.exit"] = "E&xit\tAlt+F4",

        ["menu.edit.undo"] = "&Undo\tCtrl+Z",
        ["menu.edit.redo"] = "&Redo\tCtrl+Y",
        ["menu.edit.cut"] = "Cu&t\tCtrl+X",
        ["menu.edit.copy"] = "&Copy\tCtrl+C",
        ["menu.edit.paste"] = "&Paste\tCtrl+V",
        ["menu.edit.selectAll"] = "Select &All\tCtrl+A",
        ["menu.edit.duplicateLine"] = "&Duplicate Line\tCtrl+D",
        ["menu.edit.deleteLine"] = "De&lete Line\tCtrl+Shift+D",
        ["menu.edit.moveLineUp"] = "Move Line &Up\tAlt+Up",
        ["menu.edit.moveLineDown"] = "Move Line Do&wn\tAlt+Down",
        ["menu.edit.joinLines"] = "&Join Lines\tCtrl+J",
        ["menu.edit.transposeLines"] = "&Transpose Lines\tAlt+S",
        ["menu.edit.trimTrailing"] = "Trim Trailing &Blanks\tAlt+T",
        ["menu.edit.removeBlankLines"] = "Remove &Blank Lines\tAlt+R",
        ["menu.edit.mergeBlankLines"] = "Merge Blank Lines\tAlt+B",
        ["menu.edit.sortAsc"] = "Sort Lines &Ascending\tAlt+O",
        ["menu.edit.sortDesc"] = "Sort Lines &Descending",
        ["menu.edit.upperCase"] = "&Upper Case\tCtrl+Shift+U",
        ["menu.edit.lowerCase"] = "&Lower Case\tCtrl+U",
        ["menu.edit.invertCase"] = "&Invert Case\tCtrl+Alt+U",
        ["menu.edit.titleCase"] = "&Title Case",
        ["menu.edit.sentenceCase"] = "&Sentence Case",
        ["menu.edit.insertDateTime"] = "Insert &Date Time\tCtrl+F5",
        ["menu.edit.insertShortDate"] = "Insert Short &Date",
        ["menu.edit.insertUtcDateTime"] = "Insert &UTC Date Time",
        ["menu.edit.insertUnixTimestamp"] = "Insert Unix Time&stamp",
        ["menu.edit.insertGuid"] = "Insert &GUID",

        ["menu.search.find"] = "&Find...\tCtrl+F",
        ["menu.search.replace"] = "&Replace...\tCtrl+H",
        ["menu.search.goToLine"] = "&Go To Line...\tCtrl+G",

        ["menu.view.wordWrap"] = "Word W&rap\tCtrl+Shift+W",
        ["menu.view.lineNumbers"] = "Line &Numbers\tCtrl+Shift+N",
        ["menu.view.indentGuides"] = "Indentation &Guides\tCtrl+Shift+G",
        ["menu.view.showToolbar"] = "Show &Toolbar\tCtrl+F11",
        ["menu.view.showSidebar"] = "Show &Sidebar\tCtrl+Shift+B",
        ["menu.view.zoomIn"] = "Zoom &In\tCtrl++",
        ["menu.view.zoomOut"] = "Zoom &Out\tCtrl+-",
        ["menu.view.resetZoom"] = "Reset Zoom\tCtrl+0",
        ["menu.view.darkMode"] = "&Dark Mode",
        ["menu.view.settings"] = "&Settings...\tCtrl+F12",
        ["menu.view.uiLanguage"] = "&UI Language",
        ["menu.view.languageZh"] = "中文",
        ["menu.view.languageEn"] = "English",

        ["menu.encoding.ansi"] = "&ANSI",
        ["menu.encoding.utf8"] = "UTF-&8",
        ["menu.encoding.utf8Bom"] = "UTF-8 B&OM",
        ["menu.encoding.utf16Le"] = "UTF-16&LE BOM",
        ["menu.encoding.utf16Be"] = "UTF-16&BE BOM",
        ["menu.encoding.oem"] = "&OEM",

        ["menu.eol.crlf"] = "&Windows (CR+LF)",
        ["menu.eol.lf"] = "&Unix/macOS (LF)",
        ["menu.eol.cr"] = "Classic &Mac OS (CR)",

        ["menu.help.about"] = "&About AwaNotepad...",

        ["toolbar.newTab"] = "New tab",
        ["toolbar.open"] = "Open file",
        ["toolbar.openFolder"] = "Open folder",
        ["toolbar.sidebar"] = "Toggle sidebar",
        ["toolbar.save"] = "Save",
        ["toolbar.undo"] = "Undo",
        ["toolbar.redo"] = "Redo",
        ["toolbar.cut"] = "Cut",
        ["toolbar.copy"] = "Copy",
        ["toolbar.paste"] = "Paste",
        ["toolbar.find"] = "Find",
        ["toolbar.replace"] = "Replace",
        ["toolbar.wordWrap"] = "Word wrap",
        ["toolbar.goToLine"] = "Go to line",
        ["toolbar.toggleTheme"] = "Toggle dark/light theme",
        ["toolbar.settings"] = "Settings",
        ["toolbar.markdownPreview"] = "Markdown preview",
        ["preview.title"] = "Markdown Preview",
        ["preview.close"] = "Close preview",

        ["status.position"] = "Ln {0}, Col {1}",
        ["status.wrap"] = "Wrap",
        ["status.noWrap"] = "NoWrap",
        ["status.readOnly"] = "RO",
        ["status.largeFile"] = "Large file",
        ["status.mode"] = "{0} | {1}",

        ["lang.plainText"] = "Plain Text",
        ["lang.json"] = "JSON",
        ["lang.jsonc"] = "JSONC",
        ["lang.ini"] = "INI / Config",
        ["lang.yaml"] = "YAML",
        ["lang.xml"] = "XML / Markup",
        ["lang.markdown"] = "Markdown",
        ["lang.sql"] = "SQL",
        ["lang.csharp"] = "C#",
        ["lang.c"] = "C / C++",
        ["lang.javascript"] = "JavaScript / TypeScript",
        ["lang.python"] = "Python",
        ["lang.css"] = "CSS / SCSS",
        ["lang.batch"] = "Batch",
        ["lang.powershell"] = "PowerShell",
        ["lang.java"] = "Java",
        ["lang.go"] = "Go",
        ["lang.rust"] = "Rust",

        ["dialog.ok"] = "OK",
        ["dialog.cancel"] = "Cancel",
        ["dialog.apply"] = "Apply",
        ["dialog.close"] = "Close",
        ["dialog.go"] = "Go",

        ["about.title"] = "About AwaNotepad",
        ["about.version"] = "AwaNotepad 1.0",
        ["about.description"] = "A lightweight multi-tab text and code editor for Windows, built with the AwAUI interface toolkit and the monac editor engine.",
        ["about.modeledAfter"] = "Interface and feature set modeled after Notepad4 (Notepad2++).",
        ["about.engine"] = "Editor engine: monac (C17 / Direct2D / DirectWrite)",
        ["about.settings"] = "Settings: {0}",

        ["settings.title"] = "Settings",
        ["settings.uiFont"] = "UI font:",
        ["settings.editorFont"] = "Editor font:",
        ["settings.fontSize"] = "Editor font size:",
        ["settings.tabSize"] = "Tab size:",
        ["settings.insertSpaces"] = "Insert spaces instead of tabs",
        ["settings.wordWrap"] = "Word wrap",
        ["settings.lineNumbers"] = "Show line numbers",
        ["settings.indentGuides"] = "Show indentation guides",
        ["settings.showToolbar"] = "Show toolbar",
        ["settings.darkTheme"] = "Dark theme",
        ["settings.language"] = "Language:",
        ["settings.fontFilter"] = "Filter fonts...",
        ["settings.languageZh"] = "中文",
        ["settings.languageEn"] = "English",
        ["settings.error.fontFamily"] = "Font family cannot be empty.",
        ["settings.error.fontSize"] = "Editor font size must be between 6 and 72.",
        ["settings.error.tabSize"] = "Tab size must be between 1 and 16.",
        ["settings.shellSection"] = "Windows Explorer context menu",
        ["settings.fileContextMenu"] = "Add to file context menu",
        ["settings.folderContextMenu"] = "Add to folder context menu",
        ["settings.shellError"] = "Failed to update context menu: ",

        ["sidebar.title"] = "Explorer",
        ["sidebar.empty"] = "No folder opened",
        ["sidebar.openFolder"] = "Open Folder",

        ["goto.title"] = "Go To Line",
        ["goto.lineLabel"] = "Line (1 - {0}):",
        ["goto.colLabel"] = "Column:",
        ["goto.linePlaceholder"] = "Line number",
        ["goto.colPlaceholder"] = "Column (optional)",
        ["goto.error.line"] = "Enter a line number between 1 and {0}.",
        ["goto.error.col"] = "Enter a valid column number.",

        ["message.saveChanges"] = "Do you want to save changes to \"{0}\"?",
        ["message.revert"] = "Revert \"{0}\" to the last saved version?",
        ["message.fileDialogUnavailable"] = "File dialog service is not available.",

        ["error.title"] = "AwaNotepad",
    };

    private static readonly Dictionary<string, string> LanguageKeys = new(StringComparer.OrdinalIgnoreCase)
    {
        ["plaintext"] = "lang.plainText",
        ["json"] = "lang.json",
        ["jsonc"] = "lang.jsonc",
        ["ini"] = "lang.ini",
        ["yaml"] = "lang.yaml",
        ["xml"] = "lang.xml",
        ["markdown"] = "lang.markdown",
        ["sql"] = "lang.sql",
        ["csharp"] = "lang.csharp",
        ["c"] = "lang.c",
        ["javascript"] = "lang.javascript",
        ["python"] = "lang.python",
        ["css"] = "lang.css",
        ["batch"] = "lang.batch",
        ["powershell"] = "lang.powershell",
        ["java"] = "lang.java",
        ["go"] = "lang.go",
        ["rust"] = "lang.rust",
    };

    /// <summary>Current UI language code. Defaults to Simplified Chinese.</summary>
    public static State<string> Current { get; } = new(ZhCnCode);

    public static event Action? Changed;

    public static UiLanguage CurrentLanguage =>
        string.Equals(Current.Value, EnUsCode, StringComparison.OrdinalIgnoreCase) ? UiLanguage.EnUs : UiLanguage.ZhCn;

    public static string NormalizeCode(string? code)
    {
        if (string.IsNullOrWhiteSpace(code))
        {
            return ZhCnCode;
        }
        string trimmed = code.Trim();
        if (trimmed.Equals(EnUsCode, StringComparison.OrdinalIgnoreCase) ||
            trimmed.Equals("en", StringComparison.OrdinalIgnoreCase) ||
            trimmed.StartsWith("en-", StringComparison.OrdinalIgnoreCase))
        {
            return EnUsCode;
        }
        return ZhCnCode;
    }

    public static void SetLanguage(string? code)
    {
        string normalized = NormalizeCode(code);
        if (string.Equals(Current.Value, normalized, StringComparison.Ordinal))
        {
            return;
        }
        Current.Value = normalized;
        Changed?.Invoke();
    }

    public static string T(string key)
    {
        Dictionary<string, string> table = Current.Value == EnUsCode ? En : Zh;
        if (table.TryGetValue(key, out string? value))
        {
            return value;
        }
        return key;
    }

    public static string Format(string key, params object[] args)
    {
        return string.Format(T(key), args);
    }

    public static string MenuLabel(string key)
    {
        // Native menu boxes render "\t" as a second column; keep "text\tgesture" for native menu items.
        return T(key);
    }

    public static string LanguageDisplayName(LanguageInfo language)
    {
        if (LanguageKeys.TryGetValue(language.Id, out string? key))
        {
            return T(key);
        }
        return string.IsNullOrEmpty(language.Id) ? T("lang.plainText") : language.DisplayName;
    }
}
