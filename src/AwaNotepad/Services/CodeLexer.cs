using System;
using System.Collections.Generic;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using Monac.Interop;

namespace AwaNotepad.Services;

/// <summary>
/// Managed custom lexers passed to monac's custom lexer API. All callbacks are static
/// [UnmanagedCallersOnly] function pointers, so there are no GC delegates to collect.
/// </summary>
public static unsafe class CodeLexer
{
    private const uint StyleDefault = 0;
    private const uint StyleString = 2;
    private const uint StyleNumber = 3;
    private const uint StylePunct = 6;
    private const uint StyleComment = 7;
    private const uint StyleKeyword = 9;
    private const uint StyleType = 10;
    private const uint StyleFunction = 11;
    private const uint StyleVariable = 12;
    private const uint StyleOperator = 14;
    private const uint StylePreproc = 15;

    private const uint StateNormal = 0;
    private const uint StateBlockComment = 1;
    private const uint StateTripleString = 2;

    private sealed record LexerConfig
    {
        public string Id = string.Empty;
        public HashSet<string> Keywords = new(StringComparer.Ordinal);
        public HashSet<string> Types = new(StringComparer.Ordinal);
        public string LineComment = "//";
        public bool HashLineComment;
        public bool SemicolonLineComment;
        public bool BlockComments = true;
        public bool DoubleQuoteString = true;
        public bool SingleQuoteString = true;
        public bool BacktickString;
        public bool AtPreproc = true;
        public bool XmlStyle;
        public bool IniStyle;
        public bool MarkdownStyle;
    }

    private static readonly LexerConfig[] Configs =
    {
        C("ini", new[] { "true", "false", "yes", "no", "on", "off" }) with { IniStyle = true, BlockComments = false, SingleQuoteString = false, DoubleQuoteString = false, AtPreproc = false },
        C("yaml", new[] { "true", "false", "null", "yes", "no", "on", "off", "~" }) with { HashLineComment = true, BlockComments = false, AtPreproc = false },
        C("xml", Array.Empty<string>()) with { XmlStyle = true, BlockComments = true, AtPreproc = false },
        C("markdown", Array.Empty<string>()) with { MarkdownStyle = true, BlockComments = false, SingleQuoteString = false, AtPreproc = false },
        C("sql", new[]
        {
            "select", "from", "where", "insert", "into", "values", "update", "set", "delete", "create", "table", "alter", "drop",
            "index", "view", "join", "inner", "left", "right", "outer", "on", "as", "and", "or", "not", "null", "is", "in",
            "like", "between", "order", "by", "group", "having", "limit", "offset", "distinct", "union", "all", "case", "when",
            "then", "else", "end", "primary", "key", "foreign", "references", "default", "constraint", "unique", "exists", "if",
            "begin", "commit", "rollback", "primary", "int", "integer", "bigint", "varchar", "char", "text", "date", "datetime",
            "decimal", "float", "double", "boolean", "bool", "count", "sum", "avg", "min", "max",
        }) with { SemicolonLineComment = true, LineComment = "--", AtPreproc = false },
        C("csharp", new[]
        {
            "abstract", "as", "async", "await", "base", "bool", "break", "byte", "case", "catch", "char", "checked", "class",
            "const", "continue", "decimal", "default", "delegate", "do", "double", "else", "enum", "event", "explicit", "extern",
            "false", "finally", "fixed", "float", "for", "foreach", "goto", "if", "implicit", "in", "int", "interface", "internal",
            "is", "lock", "long", "namespace", "new", "null", "object", "operator", "out", "override", "params", "private",
            "protected", "public", "readonly", "ref", "return", "sbyte", "sealed", "short", "sizeof", "stackalloc", "static",
            "string", "struct", "switch", "this", "throw", "true", "try", "typeof", "uint", "ulong", "unchecked", "unsafe",
            "ushort", "using", "var", "virtual", "void", "volatile", "while", "yield", "record", "init", "with", "get", "set",
            "partial", "global", "where", "select", "from", "let", "orderby", "nameof", "not", "and", "or", "is", "switch",
        }) with { Types = new HashSet<string>(StringComparer.Ordinal) { "Task", "List", "Dictionary", "String", "Object", "Console", "Exception", "Guid", "DateTime", "State", "Window", "Component" } },
        C("c", new[]
        {
            "auto", "break", "case", "char", "const", "continue", "default", "do", "double", "else", "enum", "extern", "float",
            "for", "goto", "if", "inline", "int", "long", "register", "return", "short", "signed", "sizeof", "static", "struct",
            "switch", "typedef", "union", "unsigned", "void", "volatile", "while", "class", "namespace", "template", "typename",
            "public", "private", "protected", "virtual", "override", "new", "delete", "this", "nullptr", "true", "false", "using",
            "bool", "constexpr", "decltype", "noexcept", "operator", "friend", "mutable", "explicit", "final", "static_cast",
            "reinterpret_cast", "const_cast", "dynamic_cast", "throw", "try", "catch", "sizeof",
        }) with
        {
            Types = new HashSet<string>(StringComparer.Ordinal)
            {
                "int", "char", "float", "double", "void", "bool", "size_t", "uint32_t", "uint64_t", "int32_t", "int64_t", "wchar_t",
                "uint8_t", "int8_t", "uint16_t", "int16_t", "HWND", "HINSTANCE", "LRESULT", "WPARAM", "LPARAM", "DWORD", "BOOL", "UINT",
                "std", "string", "vector", "wstring",
            },
        },
        C("javascript", new[]
        {
            "break", "case", "catch", "class", "const", "continue", "debugger", "default", "delete", "do", "else", "export",
            "extends", "false", "finally", "for", "function", "if", "import", "in", "instanceof", "let", "new", "null", "return",
            "super", "switch", "this", "throw", "true", "try", "typeof", "var", "void", "while", "with", "yield", "async", "await",
            "of", "interface", "type", "enum", "namespace", "public", "private", "protected", "readonly", "static", "as",
        }) with { BacktickString = true, Types = new HashSet<string>(StringComparer.Ordinal) { "string", "number", "boolean", "any", "unknown", "never", "void", "object", "Array", "Promise", "Record", "Partial" } },
        C("python", new[]
        {
            "False", "None", "True", "and", "as", "assert", "async", "await", "break", "class", "continue", "def", "del", "elif",
            "else", "except", "finally", "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal", "not", "or",
            "pass", "raise", "return", "try", "while", "with", "yield", "match", "case",
        }) with { HashLineComment = true, BlockComments = false, AtPreproc = false },
        C("css", new[] { "important", "media", "import", "keyframes", "from", "to", "font-face", "supports", "charset" }) with { BlockComments = true, SingleQuoteString = true, AtPreproc = false },
        C("batch", new[]
        {
            "echo", "set", "if", "else", "for", "in", "do", "goto", "call", "exit", "rem", "setlocal", "endlocal", "shift",
            "pushd", "popd", "cd", "dir", "copy", "move", "del", "erase", "mkdir", "md", "rmdir", "rd", "type", "start", "title",
            "pause", "cls", "color", "ver", "find", "findstr", "more", "sort", "xcopy", "robocopy",
        }) with { LineComment = "::", BlockComments = false, SingleQuoteString = false, AtPreproc = false },
        C("powershell", new[]
        {
            "begin", "break", "catch", "class", "continue", "data", "do", "dynamicparam", "else", "elseif", "end", "enum", "exit",
            "filter", "finally", "for", "foreach", "from", "function", "if", "in", "param", "process", "return", "switch", "throw",
            "trap", "try", "until", "using", "while", "workflow", "true", "false", "null", "and", "or", "not",
        }) with { HashLineComment = true, BlockComments = true, BacktickString = true, AtPreproc = false },
        C("java", new[]
        {
            "abstract", "assert", "boolean", "break", "byte", "case", "catch", "char", "class", "const", "continue", "default",
            "do", "double", "else", "enum", "extends", "final", "finally", "float", "for", "goto", "if", "implements", "import",
            "instanceof", "int", "interface", "long", "native", "new", "package", "private", "protected", "public", "return",
            "short", "static", "strictfp", "super", "switch", "synchronized", "this", "throw", "throws", "transient", "try",
            "void", "volatile", "while", "var", "record", "sealed", "permits", "yield", "true", "false", "null",
        }) with { Types = new HashSet<string>(StringComparer.Ordinal) { "String", "Integer", "Long", "Double", "Boolean", "Object", "List", "Map", "Set", "Exception", "System" } },
        C("go", new[]
        {
            "break", "case", "chan", "const", "continue", "default", "defer", "else", "fallthrough", "for", "func", "go", "goto",
            "if", "import", "interface", "map", "package", "range", "return", "select", "struct", "switch", "type", "var",
            "true", "false", "nil", "iota",
        }) with { BacktickString = true, Types = new HashSet<string>(StringComparer.Ordinal) { "string", "int", "int64", "uint", "uint64", "byte", "rune", "bool", "error", "float64", "any" } },
        C("rust", new[]
        {
            "as", "async", "await", "break", "const", "continue", "crate", "dyn", "else", "enum", "extern", "false", "fn", "for",
            "if", "impl", "in", "let", "loop", "match", "mod", "move", "mut", "pub", "ref", "return", "self", "Self", "static",
            "struct", "super", "trait", "true", "type", "unsafe", "use", "where", "while", "Some", "None", "Ok", "Err",
        }) with { Types = new HashSet<string>(StringComparer.Ordinal) { "i8", "i16", "i32", "i64", "u8", "u16", "u32", "u64", "usize", "isize", "f32", "f64", "bool", "char", "str", "String", "Vec", "Option", "Result", "Box" } },
    };

    private static readonly Dictionary<string, int> IndexById = BuildIndex();

    private static Dictionary<string, int> BuildIndex()
    {
        var map = new Dictionary<string, int>(StringComparer.OrdinalIgnoreCase);
        for (int i = 0; i < Configs.Length; i++)
        {
            map[Configs[i].Id] = i;
        }
        return map;
    }

    private static LexerConfig C(string id, string[] keywords) => new()
    {
        Id = id,
        Keywords = new HashSet<string>(keywords, StringComparer.Ordinal),
    };

    public static bool TryGetLexer(string languageId, out MonacLexerVtable vtable, out nint userdata)
    {
        if (IndexById.TryGetValue(languageId ?? string.Empty, out int index))
        {
            vtable = new MonacLexerVtable
            {
                StructSize = (uint)MonacLexerVtable.NativeSize,
                InitialState = (nint)(delegate* unmanaged[Cdecl]<nint, uint>)&InitialState,
                TokenizeLine = (nint)(delegate* unmanaged[Cdecl]<nint, uint, char*, nuint, MonacToken*, nuint*, uint>)&TokenizeLine,
                FoldRanges = 0,
            };
            userdata = (nint)index;
            return true;
        }
        vtable = default;
        userdata = 0;
        return false;
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static uint InitialState(nint userdata) => StateNormal;

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static uint TokenizeLine(nint userdata, uint inState, char* linePtr, nuint len, MonacToken* outTokens, nuint* inoutCount)
    {
        try
        {
            int configIndex = (int)userdata;
            if (configIndex < 0 || configIndex >= Configs.Length)
            {
                if (inoutCount != null) *inoutCount = 0;
                return StateNormal;
            }
            LexerConfig config = Configs[configIndex];
            int length = (int)len;
            nuint cap = inoutCount != null ? *inoutCount : 0;
            nuint count = 0;
            uint state = inState;

            if (config.XmlStyle)
            {
                state = TokenizeXml(config, linePtr, length, outTokens, cap, ref count, state);
            }
            else if (config.MarkdownStyle)
            {
                state = TokenizeMarkdown(config, linePtr, length, outTokens, cap, ref count, state);
            }
            else if (config.IniStyle)
            {
                state = TokenizeIni(config, linePtr, length, outTokens, cap, ref count, state);
            }
            else
            {
                state = TokenizeCode(config, linePtr, length, outTokens, cap, ref count, state);
            }

            if (inoutCount != null) *inoutCount = count;
            return state;
        }
        catch
        {
            if (inoutCount != null) *inoutCount = 0;
            return StateNormal;
        }
    }

    private static void Emit(MonacToken* outTokens, nuint cap, ref nuint count, int start, int length, uint style)
    {
        if (length <= 0) return;
        if (outTokens != null && count < cap)
        {
            outTokens[count].StartCol = (uint)start;
            outTokens[count].Length = (uint)length;
            outTokens[count].StyleId = style;
        }
        count++;
    }

    private static bool IsIdentStart(char c) => char.IsLetter(c) || c == '_' || c == '$';
    private static bool IsIdentPart(char c) => char.IsLetterOrDigit(c) || c == '_' || c == '$';
    private static bool IsWs(char c) => c == ' ' || c == '\t' || c == '\r' || c == '\n';

    private static uint TokenizeCode(LexerConfig config, char* p, int len, MonacToken* outTokens, nuint cap, ref nuint count, uint state)
    {
        int i = 0;
        string lineComment = config.LineComment;

        if (state == StateBlockComment && config.BlockComments)
        {
            int start = 0;
            while (i < len)
            {
                if (i + 1 < len && p[i] == '*' && p[i + 1] == '/')
                {
                    i += 2;
                    state = StateNormal;
                    break;
                }
                i++;
            }
            Emit(outTokens, cap, ref count, start, i - start, StyleComment);
            if (state != StateNormal)
            {
                return state;
            }
        }
        else if (state == StateTripleString && config.Id == "python")
        {
            int start = 0;
            while (i + 2 < len)
            {
                if (p[i] == '"' && p[i + 1] == '"' && p[i + 2] == '"')
                {
                    i += 3;
                    state = StateNormal;
                    break;
                }
                i++;
            }
            if (i + 2 >= len) i = len;
            Emit(outTokens, cap, ref count, start, i - start, StyleString);
            if (state != StateNormal)
            {
                return state;
            }
        }

        while (i < len)
        {
            char c = p[i];

            if (IsWs(c))
            {
                i++;
                continue;
            }

            // Line comments
            if (!string.IsNullOrEmpty(lineComment) && i + lineComment.Length <= len)
            {
                bool match = true;
                for (int k = 0; k < lineComment.Length; k++)
                {
                    if (p[i + k] != lineComment[k])
                    {
                        match = false;
                        break;
                    }
                }
                if (match)
                {
                    Emit(outTokens, cap, ref count, i, len - i, StyleComment);
                    return state;
                }
            }
            if (config.HashLineComment && c == '#')
            {
                Emit(outTokens, cap, ref count, i, len - i, StyleComment);
                return state;
            }
            if (config.SemicolonLineComment && c == ';' && config.Id == "sql")
            {
                // SQL semicolon is a statement separator; '--' comments already handled above.
            }

            // Block comments
            if (config.BlockComments && c == '/' && i + 1 < len && p[i + 1] == '*')
            {
                int start = i;
                i += 2;
                state = StateBlockComment;
                while (i + 1 < len)
                {
                    if (p[i] == '*' && p[i + 1] == '/')
                    {
                        i += 2;
                        state = StateNormal;
                        break;
                    }
                    i++;
                }
                if (state != StateNormal)
                {
                    i = len;
                }
                Emit(outTokens, cap, ref count, start, i - start, StyleComment);
                continue;
            }

            // Preprocessor
            if (config.AtPreproc && c == '#' && (i == 0 || p[i - 1] == ' '))
            {
                if (config.Id is "c" or "csharp" or "javascript" or "css")
                {
                    Emit(outTokens, cap, ref count, i, len - i, StylePreproc);
                    return state;
                }
            }

            // Strings
            if (c == '"' && config.DoubleQuoteString)
            {
                if (config.Id == "python" && i + 2 < len && p[i + 1] == '"' && p[i + 2] == '"')
                {
                    int tripleStart = i;
                    i += 3;
                    state = StateTripleString;
                    while (i + 2 < len)
                    {
                        if (p[i] == '"' && p[i + 1] == '"' && p[i + 2] == '"')
                        {
                            i += 3;
                            state = StateNormal;
                            break;
                        }
                        i++;
                    }
                    if (state != StateNormal) i = len;
                    Emit(outTokens, cap, ref count, tripleStart, i - tripleStart, StyleString);
                    continue;
                }
                int start = i;
                i++;
                while (i < len)
                {
                    if (p[i] == '\\' && i + 1 < len)
                    {
                        i += 2;
                        continue;
                    }
                    if (p[i] == '"')
                    {
                        i++;
                        break;
                    }
                    i++;
                }
                Emit(outTokens, cap, ref count, start, i - start, StyleString);
                continue;
            }
            if (c == '\'' && config.SingleQuoteString)
            {
                int start = i;
                i++;
                if (config.Id is "c" or "csharp" or "java" or "go" or "rust")
                {
                    while (i < len)
                    {
                        if (p[i] == '\\' && i + 1 < len)
                        {
                            i += 2;
                            continue;
                        }
                        if (p[i] == '\'')
                        {
                            i++;
                            break;
                        }
                        i++;
                    }
                }
                else
                {
                    while (i < len)
                    {
                        if (p[i] == '\\' && i + 1 < len)
                        {
                            i += 2;
                            continue;
                        }
                        if (p[i] == '\'')
                        {
                            i++;
                            break;
                        }
                        i++;
                    }
                }
                Emit(outTokens, cap, ref count, start, i - start, StyleString);
                continue;
            }
            if (c == '`' && config.BacktickString)
            {
                int start = i;
                i++;
                while (i < len)
                {
                    if (p[i] == '`')
                    {
                        i++;
                        break;
                    }
                    i++;
                }
                Emit(outTokens, cap, ref count, start, i - start, StyleString);
                continue;
            }

            // Numbers
            if (char.IsDigit(c))
            {
                int start = i;
                i++;
                while (i < len && (char.IsLetterOrDigit(p[i]) || p[i] == '.' || p[i] == '_'))
                {
                    i++;
                }
                Emit(outTokens, cap, ref count, start, i - start, StyleNumber);
                continue;
            }

            // Identifiers
            if (IsIdentStart(c))
            {
                int start = i;
                i++;
                while (i < len && IsIdentPart(p[i]))
                {
                    i++;
                }
                int wordLen = i - start;
                uint style = StyleDefault;
                bool isFuncCall = false;
                int next = i;
                while (next < len && (p[next] == ' ' || p[next] == '\t'))
                {
                    next++;
                }
                if (next < len && p[next] == '(')
                {
                    isFuncCall = true;
                }

                string word = new string(p, start, wordLen);
                if (config.Keywords.Contains(word))
                {
                    style = StyleKeyword;
                }
                else if (config.Types.Contains(word))
                {
                    style = StyleType;
                }
                else if (isFuncCall)
                {
                    style = StyleFunction;
                }
                else if (char.IsUpper(p[start]))
                {
                    style = StyleType;
                }
                Emit(outTokens, cap, ref count, start, wordLen, style);
                continue;
            }

            // Punctuation / operators
            if (c is '(' or ')' or '[' or ']' or '{' or '}' or ',' or ';' or '.' or ':')
            {
                Emit(outTokens, cap, ref count, i, 1, StylePunct);
                i++;
                continue;
            }
            if (c is '+' or '-' or '*' or '/' or '%' or '=' or '<' or '>' or '!' or '&' or '|' or '^' or '~' or '?' or '@')
            {
                Emit(outTokens, cap, ref count, i, 1, StyleOperator);
                i++;
                continue;
            }

            Emit(outTokens, cap, ref count, i, 1, StyleDefault);
            i++;
        }
        return state;
    }

    private static uint TokenizeIni(LexerConfig config, char* p, int len, MonacToken* outTokens, nuint cap, ref nuint count, uint state)
    {
        int i = 0;
        while (i < len && IsWs(p[i])) i++;
        if (i >= len) return state;
        if (p[i] == ';' || p[i] == '#')
        {
            Emit(outTokens, cap, ref count, i, len - i, StyleComment);
            return state;
        }
        if (p[i] == '[')
        {
            Emit(outTokens, cap, ref count, i, len - i, StyleKeyword);
            return state;
        }
        int keyStart = i;
        while (i < len && p[i] != '=' && p[i] != ':' && !IsWs(p[i])) i++;
        int keyEnd = i;
        while (i < len && IsWs(p[i])) i++;
        Emit(outTokens, cap, ref count, keyStart, keyEnd - keyStart, StyleProperty);
        if (i < len && (p[i] == '=' || p[i] == ':'))
        {
            Emit(outTokens, cap, ref count, i, 1, StyleOperator);
            i++;
        }
        while (i < len && IsWs(p[i])) i++;
        if (i < len)
        {
            uint style = StyleString;
            if (p[i] == '"' || p[i] == '\'')
            {
                style = StyleString;
            }
            Emit(outTokens, cap, ref count, i, len - i, style);
        }
        return state;
    }

    private const uint StyleProperty = 13;

    private static uint TokenizeXml(LexerConfig config, char* p, int len, MonacToken* outTokens, nuint cap, ref nuint count, uint state)
    {
        int i = 0;
        if (state == StateBlockComment || state == 3)
        {
            int start = 0;
            while (i + 2 < len)
            {
                if (i + 3 < len && p[i] == '-' && p[i + 1] == '-' && p[i + 2] == '>')
                {
                    i += 3;
                    state = StateNormal;
                    break;
                }
                i++;
            }
            if (state != StateNormal) i = len;
            Emit(outTokens, cap, ref count, start, i - start, StyleComment);
            if (state != StateNormal) return state;
        }

        while (i < len)
        {
            char c = p[i];
            if (IsWs(c))
            {
                i++;
                continue;
            }
            if (i + 3 < len && p[i] == '<' && p[i + 1] == '!' && p[i + 2] == '-' && p[i + 3] == '-')
            {
                int start = i;
                i += 4;
                state = StateBlockComment;
                while (i + 2 < len)
                {
                    if (p[i] == '-' && p[i + 1] == '-' && p[i + 2] == '>')
                    {
                        i += 3;
                        state = StateNormal;
                        break;
                    }
                    i++;
                }
                if (state != StateNormal) i = len;
                Emit(outTokens, cap, ref count, start, i - start, StyleComment);
                continue;
            }
            if (c == '<')
            {
                int start = i;
                i++;
                if (i < len && (p[i] == '/' || p[i] == '?' || p[i] == '!'))
                {
                    Emit(outTokens, cap, ref count, start, i - start, StylePunct);
                    start = i;
                }
                else
                {
                    Emit(outTokens, cap, ref count, start, 1, StylePunct);
                    start = i;
                }
                int tagStart = i;
                while (i < len && (char.IsLetterOrDigit(p[i]) || p[i] == '_' || p[i] == '-' || p[i] == ':' || p[i] == '.')) i++;
                Emit(outTokens, cap, ref count, tagStart, i - tagStart, StyleKeyword);
                while (i < len && p[i] != '>')
                {
                    if (IsWs(p[i]))
                    {
                        i++;
                        continue;
                    }
                    if (p[i] == '"' || p[i] == '\'')
                    {
                        char quote = p[i];
                        int s = i;
                        i++;
                        while (i < len)
                        {
                            if (p[i] == quote)
                            {
                                i++;
                                break;
                            }
                            i++;
                        }
                        Emit(outTokens, cap, ref count, s, i - s, StyleString);
                        continue;
                    }
                    if (p[i] == '=' || p[i] == '/')
                    {
                        Emit(outTokens, cap, ref count, i, 1, StyleOperator);
                        i++;
                        continue;
                    }
                    int s2 = i;
                    while (i < len && !IsWs(p[i]) && p[i] != '=' && p[i] != '>' && p[i] != '/' && p[i] != '"' && p[i] != '\'') i++;
                    Emit(outTokens, cap, ref count, s2, i - s2, StyleDefault);
                }
                if (i < len && p[i] == '>')
                {
                    Emit(outTokens, cap, ref count, i, 1, StylePunct);
                    i++;
                }
                continue;
            }
            int textStart = i;
            while (i < len && p[i] != '<') i++;
            Emit(outTokens, cap, ref count, textStart, i - textStart, StyleDefault);
        }
        return state;
    }

    private static uint TokenizeMarkdown(LexerConfig config, char* p, int len, MonacToken* outTokens, nuint cap, ref nuint count, uint state)
    {
        int i = 0;
        if (len > 0 && p[0] == '#')
        {
            Emit(outTokens, cap, ref count, 0, len, StyleKeyword);
            return state;
        }
        if (len >= 2 && p[0] == '`' && p[1] == '`' && p[2] == '`')
        {
            Emit(outTokens, cap, ref count, 0, len, StyleString);
            return state;
        }
        while (i < len)
        {
            char c = p[i];
            if (c == '`')
            {
                int start = i;
                i++;
                while (i < len && p[i] != '`') i++;
                if (i < len) i++;
                Emit(outTokens, cap, ref count, start, i - start, StyleString);
                continue;
            }
            if (c == '[' || c == '(' || c == ')' || c == ']')
            {
                Emit(outTokens, cap, ref count, i, 1, StylePunct);
                i++;
                continue;
            }
            if (c == '!' || c == '#')
            {
                Emit(outTokens, cap, ref count, i, 1, StyleOperator);
                i++;
                continue;
            }
            Emit(outTokens, cap, ref count, i, 1, StyleDefault);
            i++;
        }
        return state;
    }
}
