#include "common.h"
#include "CodeLexer.h"
#include "Util.h"

namespace codelexer
{
    static const uint32_t StyleDefault = 0;
    static const uint32_t StyleString = 2;
    static const uint32_t StyleNumber = 3;
    static const uint32_t StylePunct = 6;
    static const uint32_t StyleComment = 7;
    static const uint32_t StyleKeyword = 9;
    static const uint32_t StyleType = 10;
    static const uint32_t StyleFunction = 11;
    static const uint32_t StyleVariable = 12;
    static const uint32_t StyleOperator = 14;
    static const uint32_t StylePreproc = 15;
    static const uint32_t StyleProperty = 13;

    static const uint32_t StateNormal = 0;
    static const uint32_t StateBlockComment = 1;
    static const uint32_t StateTripleString = 2;

    struct LexerConfig
    {
        std::wstring id;
        std::unordered_set<std::wstring> keywords;
        std::unordered_set<std::wstring> types;
        std::wstring lineComment = L"//";
        bool hashLineComment = false;
        bool semicolonLineComment = false;
        bool blockComments = true;
        bool doubleQuoteString = true;
        bool singleQuoteString = true;
        bool backtickString = false;
        bool atPreproc = true;
        bool xmlStyle = false;
        bool iniStyle = false;
        bool markdownStyle = false;
    };

    static LexerConfig MakeConfig(const wchar_t* id, std::initializer_list<const wchar_t*> keywords)
    {
        LexerConfig c;
        c.id = id;
        for (const wchar_t* k : keywords) c.keywords.insert(k);
        return c;
    }

    static void AddTypes(LexerConfig& c, std::initializer_list<const wchar_t*> types)
    {
        for (const wchar_t* t : types) c.types.insert(t);
    }

    static const std::vector<LexerConfig>& Configs()
    {
        static std::vector<LexerConfig> configs;
        if (!configs.empty()) return configs;

        {
            LexerConfig c = MakeConfig(L"ini", { L"true", L"false", L"yes", L"no", L"on", L"off" });
            c.iniStyle = true; c.blockComments = false; c.singleQuoteString = false; c.doubleQuoteString = false; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"yaml", { L"true", L"false", L"null", L"yes", L"no", L"on", L"off", L"~" });
            c.hashLineComment = true; c.blockComments = false; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"xml", {});
            c.xmlStyle = true; c.blockComments = true; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"markdown", {});
            c.markdownStyle = true; c.blockComments = false; c.singleQuoteString = false; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"sql", {
                L"select", L"from", L"where", L"insert", L"into", L"values", L"update", L"set", L"delete", L"create", L"table", L"alter", L"drop",
                L"index", L"view", L"join", L"inner", L"left", L"right", L"outer", L"on", L"as", L"and", L"or", L"not", L"null", L"is", L"in",
                L"like", L"between", L"order", L"by", L"group", L"having", L"limit", L"offset", L"distinct", L"union", L"all", L"case", L"when",
                L"then", L"else", L"end", L"primary", L"key", L"foreign", L"references", L"default", L"constraint", L"unique", L"exists", L"if",
                L"begin", L"commit", L"rollback", L"primary", L"int", L"integer", L"bigint", L"varchar", L"char", L"text", L"date", L"datetime",
                L"decimal", L"float", L"double", L"boolean", L"bool", L"count", L"sum", L"avg", L"min", L"max" });
            c.semicolonLineComment = true; c.lineComment = L"--"; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"csharp", {
                L"abstract", L"as", L"async", L"await", L"base", L"bool", L"break", L"byte", L"case", L"catch", L"char", L"checked", L"class",
                L"const", L"continue", L"decimal", L"default", L"delegate", L"do", L"double", L"else", L"enum", L"event", L"explicit", L"extern",
                L"false", L"finally", L"fixed", L"float", L"for", L"foreach", L"goto", L"if", L"implicit", L"in", L"int", L"interface", L"internal",
                L"is", L"lock", L"long", L"namespace", L"new", L"null", L"object", L"operator", L"out", L"override", L"params", L"private",
                L"protected", L"public", L"readonly", L"ref", L"return", L"sbyte", L"sealed", L"short", L"sizeof", L"stackalloc", L"static",
                L"string", L"struct", L"switch", L"this", L"throw", L"true", L"try", L"typeof", L"uint", L"ulong", L"unchecked", L"unsafe",
                L"ushort", L"using", L"var", L"virtual", L"void", L"volatile", L"while", L"yield", L"record", L"init", L"with", L"get", L"set",
                L"partial", L"global", L"where", L"select", L"from", L"let", L"orderby", L"nameof", L"not", L"and", L"or", L"is", L"switch" });
            AddTypes(c, { L"Task", L"List", L"Dictionary", L"String", L"Object", L"Console", L"Exception", L"Guid", L"DateTime", L"State", L"Window", L"Component" });
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"c", {
                L"auto", L"break", L"case", L"char", L"const", L"continue", L"default", L"do", L"double", L"else", L"enum", L"extern", L"float",
                L"for", L"goto", L"if", L"inline", L"int", L"long", L"register", L"return", L"short", L"signed", L"sizeof", L"static", L"struct",
                L"switch", L"typedef", L"union", L"unsigned", L"void", L"volatile", L"while", L"class", L"namespace", L"template", L"typename",
                L"public", L"private", L"protected", L"virtual", L"override", L"new", L"delete", L"this", L"nullptr", L"true", L"false", L"using",
                L"bool", L"constexpr", L"decltype", L"noexcept", L"operator", L"friend", L"mutable", L"explicit", L"final", L"static_cast",
                L"reinterpret_cast", L"const_cast", L"dynamic_cast", L"throw", L"try", L"catch", L"sizeof" });
            AddTypes(c, { L"int", L"char", L"float", L"double", L"void", L"bool", L"size_t", L"uint32_t", L"uint64_t", L"int32_t", L"int64_t", L"wchar_t",
                L"uint8_t", L"int8_t", L"uint16_t", L"int16_t", L"HWND", L"HINSTANCE", L"LRESULT", L"WPARAM", L"LPARAM", L"DWORD", L"BOOL", L"UINT",
                L"std", L"string", L"vector", L"wstring" });
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"javascript", {
                L"break", L"case", L"catch", L"class", L"const", L"continue", L"debugger", L"default", L"delete", L"do", L"else", L"export",
                L"extends", L"false", L"finally", L"for", L"function", L"if", L"import", L"in", L"instanceof", L"let", L"new", L"null", L"return",
                L"super", L"switch", L"this", L"throw", L"true", L"try", L"typeof", L"var", L"void", L"while", L"with", L"yield", L"async", L"await",
                L"of", L"interface", L"type", L"enum", L"namespace", L"public", L"private", L"protected", L"readonly", L"static", L"as" });
            c.backtickString = true;
            AddTypes(c, { L"string", L"number", L"boolean", L"any", L"unknown", L"never", L"void", L"object", L"Array", L"Promise", L"Record", L"Partial" });
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"python", {
                L"False", L"None", L"True", L"and", L"as", L"assert", L"async", L"await", L"break", L"class", L"continue", L"def", L"del", L"elif",
                L"else", L"except", L"finally", L"for", L"from", L"global", L"if", L"import", L"in", L"is", L"lambda", L"nonlocal", L"not", L"or",
                L"pass", L"raise", L"return", L"try", L"while", L"with", L"yield", L"match", L"case" });
            c.hashLineComment = true; c.blockComments = false; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"css", { L"important", L"media", L"import", L"keyframes", L"from", L"to", L"font-face", L"supports", L"charset" });
            c.blockComments = true; c.singleQuoteString = true; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"batch", {
                L"echo", L"set", L"if", L"else", L"for", L"in", L"do", L"goto", L"call", L"exit", L"rem", L"setlocal", L"endlocal", L"shift",
                L"pushd", L"popd", L"cd", L"dir", L"copy", L"move", L"del", L"erase", L"mkdir", L"md", L"rmdir", L"rd", L"type", L"start", L"title",
                L"pause", L"cls", L"color", L"ver", L"find", L"findstr", L"more", L"sort", L"xcopy", L"robocopy" });
            c.lineComment = L"::"; c.blockComments = false; c.singleQuoteString = false; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"powershell", {
                L"begin", L"break", L"catch", L"class", L"continue", L"data", L"do", L"dynamicparam", L"else", L"elseif", L"end", L"enum", L"exit",
                L"filter", L"finally", L"for", L"foreach", L"from", L"function", L"if", L"in", L"param", L"process", L"return", L"switch", L"throw",
                L"trap", L"try", L"until", L"using", L"while", L"workflow", L"true", L"false", L"null", L"and", L"or", L"not" });
            c.hashLineComment = true; c.blockComments = true; c.backtickString = true; c.atPreproc = false;
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"java", {
                L"abstract", L"assert", L"boolean", L"break", L"byte", L"case", L"catch", L"char", L"class", L"const", L"continue", L"default",
                L"do", L"double", L"else", L"enum", L"extends", L"final", L"finally", L"float", L"for", L"goto", L"if", L"implements", L"import",
                L"instanceof", L"int", L"interface", L"long", L"native", L"new", L"package", L"private", L"protected", L"public", L"return",
                L"short", L"static", L"strictfp", L"super", L"switch", L"synchronized", L"this", L"throw", L"throws", L"transient", L"try",
                L"void", L"volatile", L"while", L"var", L"record", L"sealed", L"permits", L"yield", L"true", L"false", L"null" });
            AddTypes(c, { L"String", L"Integer", L"Long", L"Double", L"Boolean", L"Object", L"List", L"Map", L"Set", L"Exception", L"System" });
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"go", {
                L"break", L"case", L"chan", L"const", L"continue", L"default", L"defer", L"else", L"fallthrough", L"for", L"func", L"go", L"goto",
                L"if", L"import", L"interface", L"map", L"package", L"range", L"return", L"select", L"struct", L"switch", L"type", L"var",
                L"true", L"false", L"nil", L"iota" });
            c.backtickString = true;
            AddTypes(c, { L"string", L"int", L"int64", L"uint", L"uint64", L"byte", L"rune", L"bool", L"error", L"float64", L"any" });
            configs.push_back(std::move(c));
        }
        {
            LexerConfig c = MakeConfig(L"rust", {
                L"as", L"async", L"await", L"break", L"const", L"continue", L"crate", L"dyn", L"else", L"enum", L"extern", L"false", L"fn", L"for",
                L"if", L"impl", L"in", L"let", L"loop", L"match", L"mod", L"move", L"mut", L"pub", L"ref", L"return", L"self", L"Self", L"static",
                L"struct", L"super", L"trait", L"true", L"type", L"unsafe", L"use", L"where", L"while", L"Some", L"None", L"Ok", L"Err" });
            AddTypes(c, { L"i8", L"i16", L"i32", L"i64", L"u8", L"u16", L"u32", L"u64", L"usize", L"isize", L"f32", L"f64", L"bool", L"char", L"str", L"String", L"Vec", L"Option", L"Result", L"Box" });
            configs.push_back(std::move(c));
        }
        return configs;
    }

    static bool IsLetter(wchar_t c)
    {
        if ((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z')) return true;
        if (c < 0x80) return false;
        WORD t = 0;
        return ::GetStringTypeW(CT_CTYPE1, &c, 1, &t) && (t & C1_ALPHA) != 0;
    }

    static bool IsDigit(wchar_t c)
    {
        if (c >= L'0' && c <= L'9') return true;
        if (c < 0x80) return false;
        WORD t = 0;
        return ::GetStringTypeW(CT_CTYPE1, &c, 1, &t) && (t & C1_DIGIT) != 0;
    }

    static bool IsUpper(wchar_t c)
    {
        if (c >= L'A' && c <= L'Z') return true;
        if (c < 0x80) return false;
        WORD t = 0;
        return ::GetStringTypeW(CT_CTYPE1, &c, 1, &t) && (t & C1_UPPER) != 0;
    }

    static bool IsIdentStart(wchar_t c) { return IsLetter(c) || c == L'_' || c == L'$'; }
    static bool IsIdentPart(wchar_t c) { return IsLetter(c) || IsDigit(c) || c == L'_' || c == L'$'; }
    static bool IsWs(wchar_t c) { return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n'; }

    struct Emitter
    {
        monac_token_t* out;
        size_t cap;
        size_t count = 0;

        void Emit(int start, int length, uint32_t style)
        {
            if (length <= 0) return;
            if (out != nullptr && count < cap)
            {
                out[count].start_col = (uint32_t)start;
                out[count].length = (uint32_t)length;
                out[count].style_id = style;
            }
            ++count;
        }
    };

    static bool MatchAt(const wchar_t* p, int len, int i, const std::wstring& s)
    {
        if (s.empty() || i + (int)s.size() > len) return false;
        for (size_t k = 0; k < s.size(); ++k)
        {
            if (p[i + (int)k] != s[k]) return false;
        }
        return true;
    }

    static bool IsId(const LexerConfig& config, const wchar_t* id)
    {
        return config.id == id;
    }

    static uint32_t TokenizeCode(const LexerConfig& config, const wchar_t* p, int len, Emitter& em, uint32_t state)
    {
        int i = 0;
        if (state == StateBlockComment && config.blockComments)
        {
            int start = 0;
            while (i < len)
            {
                if (i + 1 < len && p[i] == L'*' && p[i + 1] == L'/')
                {
                    i += 2;
                    state = StateNormal;
                    break;
                }
                ++i;
            }
            em.Emit(start, i - start, StyleComment);
            if (state != StateNormal) return state;
        }
        else if (state == StateTripleString && IsId(config, L"python"))
        {
            int start = 0;
            while (i + 2 < len)
            {
                if (p[i] == L'"' && p[i + 1] == L'"' && p[i + 2] == L'"')
                {
                    i += 3;
                    state = StateNormal;
                    break;
                }
                ++i;
            }
            if (i + 2 >= len) i = len;
            em.Emit(start, i - start, StyleString);
            if (state != StateNormal) return state;
        }

        while (i < len)
        {
            wchar_t c = p[i];
            if (IsWs(c)) { ++i; continue; }

            if (!config.lineComment.empty() && i + (int)config.lineComment.size() <= len && MatchAt(p, len, i, config.lineComment))
            {
                em.Emit(i, len - i, StyleComment);
                return state;
            }
            if (config.hashLineComment && c == L'#')
            {
                em.Emit(i, len - i, StyleComment);
                return state;
            }

            if (config.blockComments && c == L'/' && i + 1 < len && p[i + 1] == L'*')
            {
                int start = i;
                i += 2;
                state = StateBlockComment;
                while (i + 1 < len)
                {
                    if (p[i] == L'*' && p[i + 1] == L'/')
                    {
                        i += 2;
                        state = StateNormal;
                        break;
                    }
                    ++i;
                }
                if (state != StateNormal) i = len;
                em.Emit(start, i - start, StyleComment);
                continue;
            }

            if (config.atPreproc && c == L'#' && (i == 0 || p[i - 1] == L' '))
            {
                if (IsId(config, L"c") || IsId(config, L"csharp") || IsId(config, L"javascript") || IsId(config, L"css"))
                {
                    em.Emit(i, len - i, StylePreproc);
                    return state;
                }
            }

            if (c == L'"' && config.doubleQuoteString)
            {
                if (IsId(config, L"python") && i + 2 < len && p[i + 1] == L'"' && p[i + 2] == L'"')
                {
                    int tripleStart = i;
                    i += 3;
                    state = StateTripleString;
                    while (i + 2 < len)
                    {
                        if (p[i] == L'"' && p[i + 1] == L'"' && p[i + 2] == L'"')
                        {
                            i += 3;
                            state = StateNormal;
                            break;
                        }
                        ++i;
                    }
                    if (state != StateNormal) i = len;
                    em.Emit(tripleStart, i - tripleStart, StyleString);
                    continue;
                }
                int start = i;
                ++i;
                while (i < len)
                {
                    if (p[i] == L'\\' && i + 1 < len) { i += 2; continue; }
                    if (p[i] == L'"') { ++i; break; }
                    ++i;
                }
                em.Emit(start, i - start, StyleString);
                continue;
            }
            if (c == L'\'' && config.singleQuoteString)
            {
                int start = i;
                ++i;
                while (i < len)
                {
                    if (p[i] == L'\\' && i + 1 < len) { i += 2; continue; }
                    if (p[i] == L'\'') { ++i; break; }
                    ++i;
                }
                em.Emit(start, i - start, StyleString);
                continue;
            }
            if (c == L'`' && config.backtickString)
            {
                int start = i;
                ++i;
                while (i < len)
                {
                    if (p[i] == L'`') { ++i; break; }
                    ++i;
                }
                em.Emit(start, i - start, StyleString);
                continue;
            }

            if (IsDigit(c))
            {
                int start = i;
                ++i;
                while (i < len && (IsLetter(p[i]) || IsDigit(p[i]) || p[i] == L'.' || p[i] == L'_')) ++i;
                em.Emit(start, i - start, StyleNumber);
                continue;
            }

            if (IsIdentStart(c))
            {
                int start = i;
                ++i;
                while (i < len && IsIdentPart(p[i])) ++i;
                int wordLen = i - start;
                uint32_t style = StyleDefault;
                int next = i;
                while (next < len && (p[next] == L' ' || p[next] == L'\t')) ++next;
                bool isFuncCall = (next < len && p[next] == L'(');
                std::wstring word(p + start, (size_t)wordLen);
                if (config.keywords.count(word)) style = StyleKeyword;
                else if (config.types.count(word)) style = StyleType;
                else if (isFuncCall) style = StyleFunction;
                else if (IsUpper(p[start])) style = StyleType;
                em.Emit(start, wordLen, style);
                continue;
            }

            if (c == L'(' || c == L')' || c == L'[' || c == L']' || c == L'{' || c == L'}' || c == L',' || c == L';' || c == L'.' || c == L':')
            {
                em.Emit(i, 1, StylePunct);
                ++i;
                continue;
            }
            if (c == L'+' || c == L'-' || c == L'*' || c == L'/' || c == L'%' || c == L'=' || c == L'<' || c == L'>' || c == L'!' ||
                c == L'&' || c == L'|' || c == L'^' || c == L'~' || c == L'?' || c == L'@')
            {
                em.Emit(i, 1, StyleOperator);
                ++i;
                continue;
            }
            em.Emit(i, 1, StyleDefault);
            ++i;
        }
        return state;
    }

    static uint32_t TokenizeIni(const LexerConfig&, const wchar_t* p, int len, Emitter& em, uint32_t state)
    {
        int i = 0;
        while (i < len && IsWs(p[i])) ++i;
        if (i >= len) return state;
        if (p[i] == L';' || p[i] == L'#')
        {
            em.Emit(i, len - i, StyleComment);
            return state;
        }
        if (p[i] == L'[')
        {
            em.Emit(i, len - i, StyleKeyword);
            return state;
        }
        int keyStart = i;
        while (i < len && p[i] != L'=' && p[i] != L':' && !IsWs(p[i])) ++i;
        int keyEnd = i;
        while (i < len && IsWs(p[i])) ++i;
        em.Emit(keyStart, keyEnd - keyStart, StyleProperty);
        if (i < len && (p[i] == L'=' || p[i] == L':'))
        {
            em.Emit(i, 1, StyleOperator);
            ++i;
        }
        while (i < len && IsWs(p[i])) ++i;
        if (i < len)
        {
            em.Emit(i, len - i, StyleString);
        }
        return state;
    }

    static uint32_t TokenizeXml(const LexerConfig&, const wchar_t* p, int len, Emitter& em, uint32_t state)
    {
        int i = 0;
        if (state == StateBlockComment || state == 3)
        {
            int start = 0;
            while (i + 2 < len)
            {
                if (i + 3 < len && p[i] == L'-' && p[i + 1] == L'-' && p[i + 2] == L'>')
                {
                    i += 3;
                    state = StateNormal;
                    break;
                }
                ++i;
            }
            if (state != StateNormal) i = len;
            em.Emit(start, i - start, StyleComment);
            if (state != StateNormal) return state;
        }

        while (i < len)
        {
            wchar_t c = p[i];
            if (IsWs(c)) { ++i; continue; }
            if (i + 3 < len && p[i] == L'<' && p[i + 1] == L'!' && p[i + 2] == L'-' && p[i + 3] == L'-')
            {
                int start = i;
                i += 4;
                state = StateBlockComment;
                while (i + 2 < len)
                {
                    if (p[i] == L'-' && p[i + 1] == L'-' && p[i + 2] == L'>')
                    {
                        i += 3;
                        state = StateNormal;
                        break;
                    }
                    ++i;
                }
                if (state != StateNormal) i = len;
                em.Emit(start, i - start, StyleComment);
                continue;
            }
            if (c == L'<')
            {
                int start = i;
                ++i;
                if (i < len && (p[i] == L'/' || p[i] == L'?' || p[i] == L'!'))
                {
                    em.Emit(start, i - start, StylePunct);
                    start = i;
                }
                else
                {
                    em.Emit(start, 1, StylePunct);
                    start = i;
                }
                int tagStart = i;
                while (i < len && (IsLetter(p[i]) || IsDigit(p[i]) || p[i] == L'_' || p[i] == L'-' || p[i] == L':' || p[i] == L'.')) ++i;
                em.Emit(tagStart, i - tagStart, StyleKeyword);
                while (i < len && p[i] != L'>')
                {
                    if (IsWs(p[i])) { ++i; continue; }
                    if (p[i] == L'"' || p[i] == L'\'')
                    {
                        wchar_t quote = p[i];
                        int s = i;
                        ++i;
                        while (i < len)
                        {
                            if (p[i] == quote) { ++i; break; }
                            ++i;
                        }
                        em.Emit(s, i - s, StyleString);
                        continue;
                    }
                    if (p[i] == L'=' || p[i] == L'/')
                    {
                        em.Emit(i, 1, StyleOperator);
                        ++i;
                        continue;
                    }
                    int s2 = i;
                    while (i < len && !IsWs(p[i]) && p[i] != L'=' && p[i] != L'>' && p[i] != L'/' && p[i] != L'"' && p[i] != L'\'') ++i;
                    em.Emit(s2, i - s2, StyleDefault);
                }
                if (i < len && p[i] == L'>')
                {
                    em.Emit(i, 1, StylePunct);
                    ++i;
                }
                continue;
            }
            int textStart = i;
            while (i < len && p[i] != L'<') ++i;
            em.Emit(textStart, i - textStart, StyleDefault);
        }
        return state;
    }

    static uint32_t TokenizeMarkdown(const LexerConfig&, const wchar_t* p, int len, Emitter& em, uint32_t state)
    {
        int i = 0;
        if (len > 0 && p[0] == L'#')
        {
            em.Emit(0, len, StyleKeyword);
            return state;
        }
        if (len >= 2 && p[0] == L'`' && p[1] == L'`')
        {
            em.Emit(0, len, StyleString);
            return state;
        }
        while (i < len)
        {
            wchar_t c = p[i];
            if (c == L'`')
            {
                int start = i;
                ++i;
                while (i < len && p[i] != L'`') ++i;
                if (i < len) ++i;
                em.Emit(start, i - start, StyleString);
                continue;
            }
            if (c == L'[' || c == L'(' || c == L')' || c == L']')
            {
                em.Emit(i, 1, StylePunct);
                ++i;
                continue;
            }
            if (c == L'!' || c == L'#')
            {
                em.Emit(i, 1, StyleOperator);
                ++i;
                continue;
            }
            em.Emit(i, 1, StyleDefault);
            ++i;
        }
        return state;
    }

    static uint32_t __cdecl LexerInitialState(void*)
    {
        return StateNormal;
    }

    static uint32_t __cdecl LexerTokenizeLine(void* userdata, uint32_t inState, const wchar_t* line, size_t len,
        monac_token_t* outTokens, size_t* inoutCount)
    {
        size_t configIndex = (size_t)(uintptr_t)userdata;
        const auto& configs = Configs();
        if (configIndex >= configs.size())
        {
            if (inoutCount) *inoutCount = 0;
            return StateNormal;
        }
        const LexerConfig& config = configs[configIndex];
        size_t cap = inoutCount ? *inoutCount : 0;
        Emitter em{ outTokens, cap, 0 };
        uint32_t state = inState;
        if (config.xmlStyle) state = TokenizeXml(config, line, (int)len, em, state);
        else if (config.markdownStyle) state = TokenizeMarkdown(config, line, (int)len, em, state);
        else if (config.iniStyle) state = TokenizeIni(config, line, (int)len, em, state);
        else state = TokenizeCode(config, line, (int)len, em, state);
        if (inoutCount) *inoutCount = em.count;
        return state;
    }

    bool TryGetLexer(const std::wstring& languageId, monac_lexer_vtable_t& outVtable, void*& outUserdata)
    {
        const auto& configs = Configs();
        for (size_t i = 0; i < configs.size(); ++i)
        {
            if (util::IEquals(configs[i].id, languageId))
            {
                outVtable = {};
                outVtable.struct_size = (uint32_t)sizeof(monac_lexer_vtable_t);
                outVtable.initial_state = &LexerInitialState;
                outVtable.tokenize_line = &LexerTokenizeLine;
                outVtable.fold_ranges = nullptr;
                outUserdata = (void*)(uintptr_t)i;
                return true;
            }
        }
        outVtable = {};
        outUserdata = nullptr;
        return false;
    }
}
