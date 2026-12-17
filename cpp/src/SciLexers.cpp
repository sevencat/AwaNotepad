#include "common.h"
#include "SciLexers.h"
#include "App.h"
#include "SciLexer.h"
#include "Theme.h"
#include "Util.h"

#include <cmath>
#include <cstring>

HANDLE g_hScintilla = nullptr;

namespace scilexer
{
    namespace
    {
        const int kLineNumberMargin = 0;
        const int kFoldMargin = 1;
        const int kStyleIndentGuide = 37; // Scintilla::StylesCommon::IndentGuide

        struct Palette
        {
            COLORREF def, kw, kw2, str, num, comment, type, func, var, op, pre, err, esc, tag, attr, constant;
        };

        Palette MakePalette()
        {
            if (theme::IsDark())
            {
                return {
                    RGB(0xcd, 0xd6, 0xf4), RGB(0xcb, 0xa6, 0xf7), RGB(0x89, 0xb4, 0xfa), RGB(0xa6, 0xe3, 0xa1),
                    RGB(0xfa, 0xb3, 0x87), RGB(0x6c, 0x70, 0x86), RGB(0xf9, 0xe2, 0xaf), RGB(0x89, 0xb4, 0xfa),
                    RGB(0xcd, 0xd6, 0xf4), RGB(0x89, 0xdc, 0xeb), RGB(0xf5, 0xc2, 0xe7), RGB(0xf3, 0x8b, 0xa8),
                    RGB(0xfa, 0xb3, 0x87), RGB(0xf3, 0x8b, 0xa8), RGB(0x89, 0xb4, 0xfa), RGB(0xcb, 0xa6, 0xf7)
                };
            }
            return {
                RGB(0x1f, 0x1f, 0x1f), RGB(0x00, 0x00, 0xff), RGB(0x04, 0x51, 0xa5), RGB(0xa3, 0x15, 0x15),
                RGB(0x09, 0x86, 0x58), RGB(0x00, 0x80, 0x00), RGB(0x26, 0x7f, 0x99), RGB(0x79, 0x5e, 0x26),
                RGB(0x00, 0x10, 0x80), RGB(0x33, 0x33, 0x33), RGB(0x80, 0x80, 0x80), RGB(0xe5, 0x14, 0x00),
                RGB(0x09, 0x86, 0x58), RGB(0xa3, 0x15, 0x15), RGB(0x79, 0x5e, 0x26), RGB(0x00, 0x00, 0xff)
            };
        }

        void Style(int style, COLORREF fore, bool bold = false, bool italic = false)
        {
            SciCall_StyleSetFore(style, fore);
            if (bold) SciCall_StyleSetWeight(style, SC_WEIGHT_BOLD);
            if (italic) SciCall_StyleSetItalic(style, true);
        }

        const char* kCppKeywords =
            "auto break case char const continue default do double else enum extern float for goto if inline int long "
            "register return short signed sizeof static struct switch typedef union unsigned void volatile while class "
            "namespace template typename public private protected virtual override new delete this nullptr true false "
            "using bool constexpr decltype noexcept operator friend mutable explicit final static_cast reinterpret_cast "
            "const_cast dynamic_cast throw try catch";
        const char* kCppTypes =
            "int char float double void bool size_t uint32_t uint64_t int32_t int64_t wchar_t uint8_t int8_t uint16_t "
            "int16_t HWND HINSTANCE LRESULT WPARAM LPARAM DWORD BOOL UINT std string vector wstring";

        void ApplyCpp(const Palette& p)
        {
            Style(SCE_C_DEFAULT, p.def);
            Style(SCE_C_COMMENT, p.comment, false, true);
            Style(SCE_C_COMMENTLINE, p.comment, false, true);
            Style(SCE_C_COMMENTDOC, p.comment, false, true);
            Style(SCE_C_COMMENTLINEDOC, p.comment, false, true);
            Style(SCE_C_IDENTIFIER, p.var);
            Style(SCE_C_WORD, p.kw);
            Style(SCE_C_WORD2, p.type);
            Style(SCE_C_PREPROCESSOR, p.pre);
            Style(SCE_C_DIRECTIVE, p.pre);
            Style(SCE_C_OPERATOR, p.op);
            Style(SCE_C_CHARACTER, p.str);
            Style(SCE_C_STRING, p.str);
            Style(SCE_C_STRINGRAW, p.str);
            Style(SCE_C_STRINGEOL, p.err);
            Style(SCE_C_ESCAPECHAR, p.esc);
            Style(SCE_C_NUMBER, p.num);
            Style(SCE_C_CLASS, p.type);
            Style(SCE_C_STRUCT, p.type);
            Style(SCE_C_INTERFACE, p.type);
            Style(SCE_C_ENUMERATION, p.type);
            Style(SCE_C_CONSTANT, p.constant);
            Style(SCE_C_FUNCTION, p.func);
            Style(SCE_C_ATTRIBUTE, p.attr);
            SciCall_SetKeywords(0, kCppKeywords);
            SciCall_SetKeywords(1, kCppTypes);
        }

        const char* kCSharpKeywords =
            "abstract as async await base bool break byte case catch char checked class const continue decimal default "
            "delegate do double else enum event explicit extern false finally fixed float for foreach goto if implicit "
            "in int interface internal is lock long namespace new null object operator out override params private "
            "protected public readonly ref return sbyte sealed short sizeof stackalloc static string struct switch this "
            "throw true try typeof uint ulong unchecked unsafe ushort using var virtual void volatile while yield record "
            "init with get set partial global where select from let orderby nameof not and or";
        const char* kCSharpTypes =
            "Task List Dictionary String Object Console Exception Guid DateTime State Window Component";

        void ApplyCSharp(const Palette& p)
        {
            Style(SCE_CSHARP_DEFAULT, p.def);
            Style(SCE_CSHARP_COMMENTLINE, p.comment, false, true);
            Style(SCE_CSHARP_COMMENTLINEDOC, p.comment, false, true);
            Style(SCE_CSHARP_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_CSHARP_COMMENTBLOCKDOC, p.comment, false, true);
            Style(SCE_CSHARP_COMMENTTAG_XML, p.comment);
            Style(SCE_CSHARP_NUMBER, p.num);
            Style(SCE_CSHARP_OPERATOR, p.op);
            Style(SCE_CSHARP_OPERATOR2, p.op);
            Style(SCE_CSHARP_CHARACTER, p.str);
            Style(SCE_CSHARP_STRING, p.str);
            Style(SCE_CSHARP_INTERPOLATED_STRING, p.str);
            Style(SCE_CSHARP_RAWSTRING_SL, p.str);
            Style(SCE_CSHARP_INTERPOLATED_RAWSTRING_SL, p.str);
            Style(SCE_CSHARP_RAWSTRING_ML, p.str);
            Style(SCE_CSHARP_INTERPOLATED_RAWSTRING_ML, p.str);
            Style(SCE_CSHARP_VERBATIM_STRING, p.str);
            Style(SCE_CSHARP_INTERPOLATED_VERBATIM_STRING, p.str);
            Style(SCE_CSHARP_ESCAPECHAR, p.esc);
            Style(SCE_CSHARP_ATTRIBUTE, p.attr);
            Style(SCE_CSHARP_IDENTIFIER, p.var);
            Style(SCE_CSHARP_PREPROCESSOR, p.pre);
            Style(SCE_CSHARP_PREPROCESSOR_WORD, p.pre);
            Style(SCE_CSHARP_WORD, p.kw);
            Style(SCE_CSHARP_WORD2, p.type);
            Style(SCE_CSHARP_CLASS, p.type);
            Style(SCE_CSHARP_INTERFACE, p.type);
            Style(SCE_CSHARP_STRUCT, p.type);
            Style(SCE_CSHARP_ENUM, p.type);
            Style(SCE_CSHARP_RECORD, p.type);
            Style(SCE_CSHARP_CONSTANT, p.constant);
            Style(SCE_CSHARP_FUNCTION, p.func);
            Style(SCE_CSHARP_FUNCTION_DEFINITION, p.func);
            SciCall_SetKeywords(0, kCSharpKeywords);
            SciCall_SetKeywords(1, kCSharpTypes);
        }

        const char* kJavaKeywords =
            "abstract assert boolean break byte case catch char class const continue default do double else enum "
            "extends final finally float for goto if implements import instanceof int interface long native new package "
            "private protected public return short static strictfp super switch synchronized this throw throws transient "
            "try void volatile while var record sealed permits yield true false null";
        const char* kJavaTypes = "String Integer Long Double Boolean Object List Map Set Exception System";

        void ApplyJava(const Palette& p)
        {
            Style(SCE_JAVA_DEFAULT, p.def);
            Style(SCE_JAVA_COMMENTLINE, p.comment, false, true);
            Style(SCE_JAVA_COMMENTLINEDOC, p.comment, false, true);
            Style(SCE_JAVA_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_JAVA_COMMENTBLOCKDOC, p.comment, false, true);
            Style(SCE_JAVA_OPERATOR, p.op);
            Style(SCE_JAVA_OPERATOR2, p.op);
            Style(SCE_JAVA_STRING, p.str);
            Style(SCE_JAVA_TEMPLATE, p.str);
            Style(SCE_JAVA_TRIPLE_STRING, p.str);
            Style(SCE_JAVA_TRIPLE_TEMPLATE, p.str);
            Style(SCE_JAVA_ESCAPECHAR, p.esc);
            Style(SCE_JAVA_CHARACTER, p.str);
            Style(SCE_JAVA_NUMBER, p.num);
            Style(SCE_JAVA_ANNOTATION, p.attr);
            Style(SCE_JAVA_IDENTIFIER, p.var);
            Style(SCE_JAVA_WORD, p.kw);
            Style(SCE_JAVA_WORD2, p.type);
            Style(SCE_JAVA_RECORD, p.type);
            Style(SCE_JAVA_CLASS, p.type);
            Style(SCE_JAVA_INTERFACE, p.type);
            Style(SCE_JAVA_ENUM, p.type);
            Style(SCE_JAVA_FUNCTION, p.func);
            Style(SCE_JAVA_FUNCTION_DEFINITION, p.func);
            Style(SCE_JAVA_CONSTANT, p.constant);
            SciCall_SetKeywords(0, kJavaKeywords);
            SciCall_SetKeywords(1, kJavaTypes);
        }

        const char* kJsKeywords =
            "break case catch class const continue debugger default delete do else export extends false finally for "
            "function if import in instanceof let new null return super switch this throw true try typeof var void "
            "while with yield async await of interface type enum namespace public private protected readonly static as";
        const char* kJsTypes = "string number boolean any unknown never void object Array Promise Record Partial";

        void ApplyJs(const Palette& p)
        {
            Style(SCE_JS_DEFAULT, p.def);
            Style(SCE_JS_COMMENTLINE, p.comment, false, true);
            Style(SCE_JS_COMMENTLINEDOC, p.comment, false, true);
            Style(SCE_JS_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_JS_COMMENTBLOCKDOC, p.comment, false, true);
            Style(SCE_JS_NUMBER, p.num);
            Style(SCE_JS_TEMPLATELITERAL, p.str);
            Style(SCE_JS_REGEX, p.str);
            Style(SCE_JS_STRING_SQ, p.str);
            Style(SCE_JS_STRING_DQ, p.str);
            Style(SCE_JS_ESCAPECHAR, p.esc);
            Style(SCE_JS_OPERATOR, p.op);
            Style(SCE_JS_OPERATOR2, p.op);
            Style(SCE_JS_IDENTIFIER, p.var);
            Style(SCE_JS_FUNCTION, p.func);
            Style(SCE_JS_FUNCTION_DEFINITION, p.func);
            Style(SCE_JS_WORD, p.kw);
            Style(SCE_JS_WORD2, p.type);
            Style(SCE_JS_CLASS, p.type);
            Style(SCE_JS_INTERFACE, p.type);
            Style(SCE_JS_ENUM, p.type);
            Style(SCE_JS_CONSTANT, p.constant);
            Style(SCE_JS_KEY, p.kw2);
            SciCall_SetKeywords(0, kJsKeywords);
            SciCall_SetKeywords(1, kJsTypes);
        }

        const char* kPythonKeywords =
            "False None True and as assert async await break class continue def del elif else except finally for from "
            "global if import in is lambda nonlocal not or pass raise return try while with yield match case";
        const char* kPythonTypes =
            "int float str bool list dict set tuple bytes bytearray complex frozenset object range slice type";

        void ApplyPython(const Palette& p)
        {
            Style(SCE_PY_DEFAULT, p.def);
            Style(SCE_PY_COMMENTLINE, p.comment, false, true);
            Style(SCE_PY_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_PY_NUMBER, p.num);
            Style(SCE_PY_WORD, p.kw);
            Style(SCE_PY_WORD2, p.type);
            Style(SCE_PY_CLASS, p.type);
            Style(SCE_PY_FUNCTION_DEFINITION, p.func);
            Style(SCE_PY_FUNCTION, p.func);
            Style(SCE_PY_BUILTIN_FUNCTION, p.func);
            Style(SCE_PY_OPERATOR, p.op);
            Style(SCE_PY_OPERATOR2, p.op);
            Style(SCE_PY_IDENTIFIER, p.var);
            Style(SCE_PY_DECORATOR, p.attr);
            Style(SCE_PY_ATTRIBUTE, p.attr);
            Style(SCE_PY_ESCAPECHAR, p.esc);
            Style(SCE_PY_KEY, p.kw2);
            Style(SCE_PY_BUILTIN_CONSTANT, p.constant);
            static const int kStringStyles[] = {
                SCE_PY_STRING_SQ, SCE_PY_STRING_DQ, SCE_PY_TRIPLE_STRING_SQ, SCE_PY_TRIPLE_STRING_DQ,
                SCE_PY_RAWSTRING_SQ, SCE_PY_RAWSTRING_DQ, SCE_PY_TRIPLE_RAWSTRING_SQ, SCE_PY_TRIPLE_RAWSTRING_DQ,
                SCE_PY_FMTSTRING_SQ, SCE_PY_FMTSTRING_DQ, SCE_PY_TRIPLE_FMTSTRING_SQ, SCE_PY_TRIPLE_FMTSTRING_DQ,
                SCE_PY_RAWFMTSTRING_SQ, SCE_PY_RAWFMTSTRING_DQ, SCE_PY_TRIPLE_RAWFMTSTRING_SQ, SCE_PY_TRIPLE_RAWFMTSTRING_DQ,
                SCE_PY_BYTES_SQ, SCE_PY_BYTES_DQ, SCE_PY_TRIPLE_BYTES_SQ, SCE_PY_TRIPLE_BYTES_DQ,
                SCE_PY_RAWBYTES_SQ, SCE_PY_RAWBYTES_DQ, SCE_PY_TRIPLE_RAWBYTES_SQ, SCE_PY_TRIPLE_RAWBYTES_DQ
            };
            for (int s : kStringStyles) Style(s, p.str);
            SciCall_SetKeywords(0, kPythonKeywords);
            SciCall_SetKeywords(1, kPythonTypes);
        }

        const char* kCssKeywords = "important media import keyframes from to font-face supports charset";
        void ApplyCss(const Palette& p)
        {
            Style(SCE_CSS_DEFAULT, p.def);
            Style(SCE_CSS_COMMENTLINE, p.comment, false, true);
            Style(SCE_CSS_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_CSS_OPERATOR, p.op);
            Style(SCE_CSS_OPERATOR2, p.op);
            Style(SCE_CSS_NUMBER, p.num);
            Style(SCE_CSS_STRING_SQ, p.str);
            Style(SCE_CSS_STRING_DQ, p.str);
            Style(SCE_CSS_ESCAPECHAR, p.esc);
            Style(SCE_CSS_URL, p.str);
            Style(SCE_CSS_VALUE, p.def);
            Style(SCE_CSS_IMPORTANT, p.kw);
            Style(SCE_CSS_VARIABLE, p.var);
            Style(SCE_CSS_AT_RULE, p.kw);
            Style(SCE_CSS_IDENTIFIER, p.def);
            Style(SCE_CSS_PSEUDOCLASS, p.type);
            Style(SCE_CSS_PSEUDOELEMENT, p.type);
            Style(SCE_CSS_FUNCTION, p.func);
            Style(SCE_CSS_PROPERTY, p.kw2);
            Style(SCE_CSS_TAG, p.type);
            Style(SCE_CSS_ID, p.kw);
            Style(SCE_CSS_CLASS, p.kw);
            Style(SCE_CSS_ATTRIBUTE, p.attr);
            SciCall_SetKeywords(0, kCssKeywords);
        }

        const char* kBatchKeywords =
            "echo set if else for in do goto call exit rem setlocal endlocal shift pushd popd cd dir copy move del "
            "erase mkdir md rmdir rd type start title pause cls color ver find findstr more sort xcopy robocopy";

        void ApplyBatch(const Palette& p)
        {
            Style(SCE_BAT_DEFAULT, p.def);
            Style(SCE_BAT_COMMENT, p.comment, false, true);
            Style(SCE_BAT_IDENTIFIER, p.var);
            Style(SCE_BAT_WORD, p.kw);
            Style(SCE_BAT_COMMAND, p.func);
            Style(SCE_BAT_VARIABLE, p.var);
            Style(SCE_BAT_LABEL, p.type);
            Style(SCE_BAT_OPERATOR, p.op);
            Style(SCE_BAT_ESCAPECHAR, p.esc);
            Style(SCE_BAT_STRINGDQ, p.str);
            Style(SCE_BAT_STRINGSQ, p.str);
            SciCall_SetKeywords(0, kBatchKeywords);
        }

        const char* kPowerShellKeywords =
            "begin break catch class continue data do dynamicparam else elseif end enum exit filter finally for foreach "
            "from function if in param process return switch throw trap try until using while workflow true false null "
            "and or not";
        const char* kPowerShellTypes = "int string bool object array hashtable void byte char decimal double float long";

        void ApplyPowerShell(const Palette& p)
        {
            Style(SCE_POWERSHELL_DEFAULT, p.def);
            Style(SCE_POWERSHELL_COMMENTLINE, p.comment, false, true);
            Style(SCE_POWERSHELL_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_POWERSHELL_OPERATOR, p.op);
            Style(SCE_POWERSHELL_OPERATOR2, p.op);
            Style(SCE_POWERSHELL_ESCAPECHAR, p.esc);
            Style(SCE_POWERSHELL_STRING_SQ, p.str);
            Style(SCE_POWERSHELL_HERE_STRING_SQ, p.str);
            Style(SCE_POWERSHELL_STRING_DQ, p.str);
            Style(SCE_POWERSHELL_HERE_STRING_DQ, p.str);
            Style(SCE_POWERSHELL_VARIABLE, p.var);
            Style(SCE_POWERSHELL_NUMBER, p.num);
            Style(SCE_POWERSHELL_IDENTIFIER, p.var);
            Style(SCE_POWERSHELL_PARAMETER, p.attr);
            Style(SCE_POWERSHELL_KEYWORD, p.kw);
            Style(SCE_POWERSHELL_CMDLET, p.func);
            Style(SCE_POWERSHELL_ALIAS, p.func);
            Style(SCE_POWERSHELL_CLASS, p.type);
            Style(SCE_POWERSHELL_ENUM, p.type);
            Style(SCE_POWERSHELL_TYPE, p.type);
            Style(SCE_POWERSHELL_ATTRIBUTE, p.attr);
            Style(SCE_POWERSHELL_FUNCTION, p.func);
            Style(SCE_POWERSHELL_FUNCTION_DEFINITION, p.func);
            SciCall_SetKeywords(0, kPowerShellKeywords);
            SciCall_SetKeywords(1, kPowerShellTypes);
        }

        const char* kSqlKeywords =
            "select from where insert into values update set delete create table alter drop index view join inner left "
            "right outer on as and or not null is in like between order by group having limit offset distinct union all "
            "case when then else end primary key foreign references default constraint unique exists if begin commit "
            "rollback int integer bigint varchar char text date datetime decimal float double boolean bool count sum avg "
            "min max";

        void ApplySql(const Palette& p)
        {
            Style(SCE_SQL_DEFAULT, p.def);
            Style(SCE_SQL_COMMENT, p.comment, false, true);
            Style(SCE_SQL_COMMENTLINE, p.comment, false, true);
            Style(SCE_SQL_COMMENTDOC, p.comment, false, true);
            Style(SCE_SQL_COMMENTLINEDOC, p.comment, false, true);
            Style(SCE_SQL_NUMBER, p.num);
            Style(SCE_SQL_STRING_DQ, p.str);
            Style(SCE_SQL_STRING_SQ, p.str);
            Style(SCE_SQL_ESCAPECHAR, p.esc);
            Style(SCE_SQL_OPERATOR, p.op);
            Style(SCE_SQL_IDENTIFIER, p.var);
            Style(SCE_SQL_QUOTEDIDENTIFIER, p.var);
            Style(SCE_SQL_VARIABLE, p.var);
            Style(SCE_SQL_WORD, p.kw);
            Style(SCE_SQL_WORD2, p.type);
            SciCall_SetKeywords(0, kSqlKeywords);
        }

        const char* kJsonKeywords = "Infinity NaN false null true";
        void ApplyJson(const Palette& p)
        {
            Style(SCE_JSON_DEFAULT, p.def);
            Style(SCE_JSON_LINECOMMENT, p.comment, false, true);
            Style(SCE_JSON_BLOCKCOMMENT, p.comment, false, true);
            Style(SCE_JSON_OPERATOR, p.op);
            Style(SCE_JSON_NUMBER, p.num);
            Style(SCE_JSON_IDENTIFIER, p.var);
            Style(SCE_JSON_STRING_DQ, p.str);
            Style(SCE_JSON_STRING_SQ, p.str);
            Style(SCE_JSON_ESCAPECHAR, p.esc);
            Style(SCE_JSON_PROPERTYNAME, p.kw2);
            Style(SCE_JSON_KEYWORD, p.kw);
            SciCall_SetKeywords(0, kJsonKeywords);
        }

        const char* kYamlKeywords = ".inf .nan Inf NaN None false inf nan no none null off on true yes";
        void ApplyYaml(const Palette& p)
        {
            Style(SCE_YAML_DEFAULT, p.def);
            Style(SCE_YAML_COMMENT, p.comment, false, true);
            Style(SCE_YAML_IDENTIFIER, p.var);
            Style(SCE_YAML_KEYWORD, p.kw);
            Style(SCE_YAML_NUMBER, p.num);
            Style(SCE_YAML_ANCHOR, p.kw2);
            Style(SCE_YAML_ALIAS, p.kw2);
            Style(SCE_YAML_TEXT, p.def);
            Style(SCE_YAML_ERROR, p.err);
            Style(SCE_YAML_OPERATOR, p.op);
            Style(SCE_YAML_DIRECTIVE, p.pre);
            Style(SCE_YAML_STRING_SQ, p.str);
            Style(SCE_YAML_STRING_DQ, p.str);
            Style(SCE_YAML_ESCAPECHAR, p.esc);
            Style(SCE_YAML_KEY, p.kw2);
            Style(SCE_YAML_BLOCK_SCALAR, p.str);
            Style(SCE_YAML_TAG, p.pre);
            Style(SCE_YAML_VERBATIM_TAG, p.pre);
            Style(SCE_YAML_DATETIME, p.num);
            Style(SCE_YAML_INDENTED_TEXT, p.str);
            Style(SCE_YAML_DOCUMENT, p.kw);
            SciCall_SetKeywords(0, kYamlKeywords);
        }

        void ApplyIni(const Palette& p)
        {
            Style(SCE_PROPS_DEFAULT, p.def);
            Style(SCE_PROPS_COMMENT, p.comment, false, true);
            Style(SCE_PROPS_SECTION, p.kw);
            Style(SCE_PROPS_ASSIGNMENT, p.op);
            Style(SCE_PROPS_DEFVAL, p.str);
            Style(SCE_PROPS_KEY, p.kw2);
        }

        void ApplyXml(const Palette& p)
        {
            Style(SCE_H_DEFAULT, p.def);
            Style(SCE_H_TAG, p.kw);
            Style(SCE_H_TAGUNKNOWN, p.kw);
            Style(SCE_H_TAGEND, p.kw);
            Style(SCE_H_ATTRIBUTE, p.attr);
            Style(SCE_H_ATTRIBUTEUNKNOWN, p.attr);
            Style(SCE_H_NUMBER, p.num);
            Style(SCE_H_DOUBLESTRING, p.str);
            Style(SCE_H_SINGLESTRING, p.str);
            Style(SCE_H_OTHER, p.def);
            Style(SCE_H_COMMENT, p.comment, false, true);
            Style(SCE_H_ENTITY, p.constant);
            Style(SCE_H_XMLSTART, p.kw);
            Style(SCE_H_XMLEND, p.kw);
            Style(SCE_H_CDATA, p.str);
            Style(SCE_H_VALUE, p.num);
        }

        const char* kGoKeywords =
            "break case chan const continue default defer else fallthrough for func go goto if import interface map "
            "package range return select struct switch type var true false nil iota";
        const char* kGoTypes = "string int int64 uint uint64 byte rune bool error float64 any";

        void ApplyGo(const Palette& p)
        {
            Style(SCE_GO_DEFAULT, p.def);
            Style(SCE_GO_COMMENTLINE, p.comment, false, true);
            Style(SCE_GO_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_GO_CHARACTER, p.str);
            Style(SCE_GO_STRING, p.str);
            Style(SCE_GO_RAW_STRING, p.str);
            Style(SCE_GO_ESCAPECHAR, p.esc);
            Style(SCE_GO_NUMBER, p.num);
            Style(SCE_GO_OPERATOR, p.op);
            Style(SCE_GO_OPERATOR2, p.op);
            Style(SCE_GO_IDENTIFIER, p.var);
            Style(SCE_GO_WORD, p.kw);
            Style(SCE_GO_WORD2, p.type);
            Style(SCE_GO_TYPE, p.type);
            Style(SCE_GO_STRUCT, p.type);
            Style(SCE_GO_INTERFACE, p.type);
            Style(SCE_GO_CONSTANT, p.constant);
            Style(SCE_GO_FUNCTION, p.func);
            Style(SCE_GO_FUNCTION_DEFINITION, p.func);
            SciCall_SetKeywords(0, kGoKeywords);
            SciCall_SetKeywords(1, kGoTypes);
        }

        const char* kRustKeywords =
            "as async await break const continue crate dyn else enum extern false fn for if impl in let loop match mod "
            "move mut pub ref return self Self static struct super trait true type unsafe use where while Some None Ok "
            "Err";
        const char* kRustTypes =
            "i8 i16 i32 i64 u8 u16 u32 u64 usize isize f32 f64 bool char str String Vec Option Result Box";

        void ApplyRust(const Palette& p)
        {
            Style(SCE_RUST_DEFAULT, p.def);
            Style(SCE_RUST_COMMENTLINE, p.comment, false, true);
            Style(SCE_RUST_COMMENTLINEDOC, p.comment, false, true);
            Style(SCE_RUST_COMMENTBLOCK, p.comment, false, true);
            Style(SCE_RUST_COMMENTBLOCKDOC, p.comment, false, true);
            Style(SCE_RUST_OPERATOR, p.op);
            Style(SCE_RUST_ATTRIBUTE, p.attr);
            Style(SCE_RUST_NUMBER, p.num);
            Style(SCE_RUST_CHARACTER, p.str);
            Style(SCE_RUST_STRING, p.str);
            Style(SCE_RUST_RAW_STRING, p.str);
            Style(SCE_RUST_ESCAPECHAR, p.esc);
            Style(SCE_RUST_IDENTIFIER, p.var);
            Style(SCE_RUST_VARIABLE, p.var);
            Style(SCE_RUST_WORD, p.kw);
            Style(SCE_RUST_WORD2, p.kw);
            Style(SCE_RUST_TYPE, p.type);
            Style(SCE_RUST_STRUCT, p.type);
            Style(SCE_RUST_TRAIT, p.type);
            Style(SCE_RUST_ENUMERATION, p.type);
            Style(SCE_RUST_UNION, p.type);
            Style(SCE_RUST_MACRO, p.func);
            Style(SCE_RUST_FUNCTION, p.func);
            Style(SCE_RUST_FUNCTION_DEFINITION, p.func);
            Style(SCE_RUST_CONSTANT, p.constant);
            SciCall_SetKeywords(0, kRustKeywords);
            SciCall_SetKeywords(2, kRustTypes);
        }

        void ApplyMarkdown(const Palette& p)
        {
            Style(SCE_MARKDOWN_DEFAULT, p.def);
            Style(SCE_MARKDOWN_HEADER1, p.kw, true);
            Style(SCE_MARKDOWN_HEADER2, p.kw, true);
            Style(SCE_MARKDOWN_HEADER3, p.kw, true);
            Style(SCE_MARKDOWN_HEADER4, p.kw, true);
            Style(SCE_MARKDOWN_HEADER5, p.kw, true);
            Style(SCE_MARKDOWN_HEADER6, p.kw, true);
            Style(SCE_MARKDOWN_BACKTICK_BLOCK, p.str);
            Style(SCE_MARKDOWN_TILDE_BLOCK, p.str);
            Style(SCE_MARKDOWN_CODE_SPAN, p.str);
            Style(SCE_MARKDOWN_BLOCKQUOTE, p.comment);
            Style(SCE_MARKDOWN_BULLET_LIST, p.kw);
            Style(SCE_MARKDOWN_ORDERED_LIST, p.kw);
            Style(SCE_MARKDOWN_LINK_TEXT, p.kw2);
            Style(SCE_MARKDOWN_ANGLE_LINK, p.kw2);
            Style(SCE_MARKDOWN_PLAIN_LINK, p.kw2);
            Style(SCE_MARKDOWN_PAREN_LINK, p.kw2);
            Style(SCE_MARKDOWN_EM_ASTERISK, p.def, false, true);
            Style(SCE_MARKDOWN_EM_UNDERSCORE, p.def, false, true);
            Style(SCE_MARKDOWN_STRONG_ASTERISK, p.def, true);
            Style(SCE_MARKDOWN_STRONG_UNDERSCORE, p.def, true);
            Style(SCE_MARKDOWN_DELIMITER, p.op);
        }

        void ApplyLanguage(const std::wstring& languageId)
        {
            const Palette p = MakePalette();
            if (util::IEquals(languageId, L"json") || util::IEquals(languageId, L"jsonc"))
            {
                SciCall_SetLexer(SCLEX_JSON);
                ApplyJson(p);
            }
            else if (util::IEquals(languageId, L"ini"))
            {
                SciCall_SetLexer(SCLEX_PROPERTIES);
                ApplyIni(p);
            }
            else if (util::IEquals(languageId, L"yaml"))
            {
                SciCall_SetLexer(SCLEX_YAML);
                ApplyYaml(p);
            }
            else if (util::IEquals(languageId, L"xml"))
            {
                SciCall_SetLexer(SCLEX_HTML);
                {
                    // Notepad4's LexHTML reads the dialect from the binary "lexer.lang" property:
                    // HtmlOption_XmlDefault = HtmlOption_IsXML(1) | HtmlOption_JavaScript(1 << 12).
                    int dialect = 1 | (1 << 12);
                    char lang[4] = {};
                    std::memcpy(lang, &dialect, sizeof(int));
                    SciCall_SetProperty("lexer.lang", lang);
                }
                ApplyXml(p);
            }
            else if (util::IEquals(languageId, L"markdown"))
            {
                SciCall_SetLexer(SCLEX_MARKDOWN);
                ApplyMarkdown(p);
            }
            else if (util::IEquals(languageId, L"sql"))
            {
                SciCall_SetLexer(SCLEX_SQL);
                ApplySql(p);
            }
            else if (util::IEquals(languageId, L"csharp"))
            {
                SciCall_SetLexer(SCLEX_CSHARP);
                ApplyCSharp(p);
            }
            else if (util::IEquals(languageId, L"c"))
            {
                SciCall_SetLexer(SCLEX_CPP);
                ApplyCpp(p);
            }
            else if (util::IEquals(languageId, L"javascript"))
            {
                SciCall_SetLexer(SCLEX_JAVASCRIPT);
                ApplyJs(p);
            }
            else if (util::IEquals(languageId, L"python"))
            {
                SciCall_SetLexer(SCLEX_PYTHON);
                ApplyPython(p);
            }
            else if (util::IEquals(languageId, L"css"))
            {
                SciCall_SetLexer(SCLEX_CSS);
                ApplyCss(p);
            }
            else if (util::IEquals(languageId, L"batch"))
            {
                SciCall_SetLexer(SCLEX_BATCH);
                ApplyBatch(p);
            }
            else if (util::IEquals(languageId, L"powershell"))
            {
                SciCall_SetLexer(SCLEX_POWERSHELL);
                ApplyPowerShell(p);
            }
            else if (util::IEquals(languageId, L"java"))
            {
                SciCall_SetLexer(SCLEX_JAVA);
                ApplyJava(p);
            }
            else if (util::IEquals(languageId, L"go"))
            {
                SciCall_SetLexer(SCLEX_GO);
                ApplyGo(p);
            }
            else if (util::IEquals(languageId, L"rust"))
            {
                SciCall_SetLexer(SCLEX_RUST);
                ApplyRust(p);
            }
            else
            {
                SciCall_SetLexer(SCLEX_NULL);
            }
            // Code folding is driven by the lexers' fold functions (same switch as Notepad4).
            SciCall_SetProperty("fold", "1");
            SciCall_ColouriseAll();
        }
    }

    void UpdateLineNumberMargin(HWND hwnd, bool showLineNumbers)
    {
        if (hwnd == nullptr || !::IsWindow(hwnd)) return;
        InitScintillaHandle(hwnd);
        if (!showLineNumbers)
        {
            SciCall_SetMarginWidth(kLineNumberMargin, 0);
            return;
        }
        SciCall_SetMarginType(kLineNumberMargin, SC_MARGIN_NUMBER);
        int lineCount = (int)SciCall_GetLineCount();
        if (lineCount < 1) lineCount = 1;
        int digits = 1;
        for (int n = lineCount; n >= 10; n /= 10) ++digits;
        if (digits < 3) digits = 3;
        int charWidth = SciCall_TextWidth(STYLE_LINENUMBER, "0");
        if (charWidth <= 0) charWidth = 8;
        int width = (digits + 1) * charWidth + 8;
        SciCall_SetMarginWidth(kLineNumberMargin, width);
    }

    void Apply(HWND hwnd, const std::wstring& languageId, bool showLineNumbers, bool showIndentGuides)
    {
        if (hwnd == nullptr || !::IsWindow(hwnd)) return;
        InitScintillaHandle(hwnd);

        const theme::EditorColors ec = theme::EditorColorsForTheme();
        const EditorPreferences& prefs = App().prefs;
        std::wstring familyW = prefs.fontFamily.empty() ? L"Consolas" : prefs.fontFamily;
        std::string family = util::WideToUtf8(familyW);
        // prefs.fontSize behaves like a pixel size at 96 DPI; Scintilla wants 1/100 pt.
        int fontHundredths = (int)std::lround(prefs.fontSize * 75.0);
        if (fontHundredths < 100) fontHundredths = 100;

        SciCall_SetFontQuality(SC_EFF_QUALITY_LCD_OPTIMIZED);
        SciCall_StyleResetDefault();
        SciCall_StyleSetFont(STYLE_DEFAULT, family.c_str());
        SciCall_StyleSetSizeFractional(STYLE_DEFAULT, fontHundredths);
        SciCall_StyleSetFore(STYLE_DEFAULT, ec.fg);
        SciCall_StyleSetBack(STYLE_DEFAULT, ec.bg);
        SciCall_StyleClearAll();

        SciCall_StyleSetFont(STYLE_LINENUMBER, family.c_str());
        SciCall_StyleSetSizeFractional(STYLE_LINENUMBER, fontHundredths);
        SciCall_StyleSetFore(STYLE_LINENUMBER, ec.gutterFg);
        SciCall_StyleSetBack(STYLE_LINENUMBER, ec.gutterBg);
        SciCall_StyleSetFore(kStyleIndentGuide, ec.indentGuide);
        SciCall_StyleSetBack(kStyleIndentGuide, ec.bg);

        SciCall_SetMarginType(kLineNumberMargin, SC_MARGIN_NUMBER);
        UpdateLineNumberMargin(hwnd, showLineNumbers);

        // Code folding margin: same box-tree marker design as Notepad4
        // (SC_MARK_BOXMINUS/BOXPLUS with connecting vertical lines and L/T corners).
        SciCall_SetMarginType(kFoldMargin, SC_MARGIN_SYMBOL);
        SciCall_SetMarginMask(kFoldMargin, SC_MASK_FOLDERS);
        SciCall_SetMarginSensitive(kFoldMargin, true);
        SciCall_SetMarginCursor(kFoldMargin, SC_CURSORARROW);
        SciCall_SetMarginWidth(2, 0);
        {
            int foldWidth = SciCall_TextWidth(STYLE_LINENUMBER, "+_");
            if (foldWidth < 8) foldWidth = 8;
            SciCall_SetMarginWidth(kFoldMargin, foldWidth);
        }
        SciCall_SetFoldMarginColor(true, ec.bg);
        SciCall_SetFoldMarginHiColor(true, ec.bg);
        SciCall_MarkerDefine(SC_MARKNUM_FOLDEROPEN, SC_MARK_BOXMINUS);
        SciCall_MarkerDefine(SC_MARKNUM_FOLDER, SC_MARK_BOXPLUS);
        SciCall_MarkerDefine(SC_MARKNUM_FOLDERSUB, SC_MARK_VLINE);
        SciCall_MarkerDefine(SC_MARKNUM_FOLDERTAIL, SC_MARK_LCORNER);
        SciCall_MarkerDefine(SC_MARKNUM_FOLDEREND, SC_MARK_BOXPLUSCONNECTED);
        SciCall_MarkerDefine(SC_MARKNUM_FOLDEROPENMID, SC_MARK_BOXMINUSCONNECTED);
        SciCall_MarkerDefine(SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_TCORNER);
        {
            const COLORREF foldLine = ColorAlpha(ec.foldLine, SC_ALPHA_OPAQUE);
            const COLORREF foldBack = ColorAlpha(ec.bg, SC_ALPHA_OPAQUE);
            const COLORREF foldSelected = ColorAlpha(RGB(0xFF, 0x00, 0x00), SC_ALPHA_OPAQUE);
            const int kFoldMarkers[] = {
                SC_MARKNUM_FOLDEROPEN, SC_MARKNUM_FOLDER, SC_MARKNUM_FOLDERSUB,
                SC_MARKNUM_FOLDERTAIL, SC_MARKNUM_FOLDEREND, SC_MARKNUM_FOLDEROPENMID,
                SC_MARKNUM_FOLDERMIDTAIL
            };
            for (int marker : kFoldMarkers)
            {
                SciCall_MarkerSetStrokeWidth(marker, 100);
                SciCall_MarkerSetBackTranslucent(marker, foldLine);
                SciCall_MarkerSetForeTranslucent(marker, foldBack);
                SciCall_MarkerSetBackSelectedTranslucent(marker, foldSelected);
            }
        }
        SciCall_SetAutomaticFold(SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CLICK | SC_AUTOMATICFOLD_CHANGE);
        SciCall_SetFoldFlags(SC_FOLDFLAG_NONE);
        SciCall_MarkerEnableHighlight(true);
        SciCall_FoldDisplayTextSetStyle(SC_FOLDDISPLAYTEXT_BOXED);
        SciCall_SetDefaultFoldDisplayText("...");

        // Element colours are 0xAARRGGBB: a plain COLORREF (alpha 0) is fully transparent,
        // so always pass an opaque alpha. Do not set SelectionText — in Scintilla that enables
        // a separate text-colour path on selection; the selection is shown via its background.
        const COLORREF opaqueSelectionBg = ColorAlpha(ec.selectionBg, SC_ALPHA_OPAQUE);
        SciCall_SetElementColor(SC_ELEMENT_SELECTION_BACK, opaqueSelectionBg);
        SciCall_SetElementColor(SC_ELEMENT_SELECTION_ADDITIONAL_BACK, opaqueSelectionBg);
        SciCall_SetElementColor(SC_ELEMENT_SELECTION_INACTIVE_BACK, opaqueSelectionBg);
        SciCall_SetElementColor(SC_ELEMENT_CARET, ColorAlpha(ec.caret, SC_ALPHA_OPAQUE));
        SciCall_SetElementColor(SC_ELEMENT_CARET_ADDITIONAL, ColorAlpha(ec.caret, SC_ALPHA_OPAQUE));
        SciCall_SetElementColor(SC_ELEMENT_CARET_LINE_BACK, ColorAlpha(ec.currentLineBg, SC_ALPHA_OPAQUE));
        SciCall_SetSelectionLayer(SC_LAYER_UNDER_TEXT);
        SciCall_SetSelEOLFilled(false);
        // Setting Element::CaretLineBack is what enables the current-line highlight in this Scintilla.
        SciCall_SetCaretLineFrame(0);
        SciCall_SetCaretLineLayer(SC_LAYER_UNDER_TEXT);
        SciCall_SetIndentationGuides(showIndentGuides ? SC_IV_LOOKBOTH : SC_IV_NONE);
        SciCall_SetTabWidth(std::max(1, prefs.tabSize));
        SciCall_SetUseTabs(!prefs.insertSpaces);

        ApplyLanguage(languageId);
    }
}
