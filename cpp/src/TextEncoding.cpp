#include "common.h"
#include "TextEncoding.h"
#include "Util.h"

namespace textfile
{
    static bool StartsWith(const std::vector<uint8_t>& bytes, std::initializer_list<uint8_t> prefix)
    {
        if (bytes.size() < prefix.size()) return false;
        size_t i = 0;
        for (uint8_t b : prefix)
        {
            if (bytes[i++] != b) return false;
        }
        return true;
    }

    static std::wstring DecodeUtf8(const std::vector<uint8_t>& bytes, size_t offset, bool strict, bool& ok)
    {
        ok = true;
        if (offset >= bytes.size()) return L"";
        const char* src = (const char*)bytes.data() + offset;
        int len = (int)(bytes.size() - offset);
        DWORD flags = strict ? MB_ERR_INVALID_CHARS : 0;
        int n = ::MultiByteToWideChar(CP_UTF8, flags, src, len, nullptr, 0);
        if (n <= 0)
        {
            ok = false;
            return L"";
        }
        std::wstring out((size_t)n, L'\0');
        ::MultiByteToWideChar(CP_UTF8, flags, src, len, out.data(), n);
        return out;
    }

    static std::wstring DecodeCodePage(const std::vector<uint8_t>& bytes, size_t offset, UINT cp)
    {
        if (offset >= bytes.size()) return L"";
        const char* src = (const char*)bytes.data() + offset;
        int len = (int)(bytes.size() - offset);
        int n = ::MultiByteToWideChar(cp, 0, src, len, nullptr, 0);
        if (n <= 0) return L"";
        std::wstring out((size_t)n, L'\0');
        ::MultiByteToWideChar(cp, 0, src, len, out.data(), n);
        return out;
    }

    static std::wstring DecodeUtf16(const std::vector<uint8_t>& bytes, size_t offset, bool bigEndian)
    {
        size_t count = (bytes.size() > offset) ? (bytes.size() - offset) / 2 : 0;
        std::wstring out(count, L'\0');
        for (size_t i = 0; i < count; ++i)
        {
            uint8_t lo = bytes[offset + i * 2];
            uint8_t hi = bytes[offset + i * 2 + 1];
            wchar_t ch = bigEndian ? (wchar_t)((uint16_t(hi) << 8) | lo) : (wchar_t)((uint16_t(lo) << 8) | hi);
            out[i] = ch;
        }
        return out;
    }

    static void AppendUtf8(std::wstring& out, uint32_t cp)
    {
        if (cp <= 0xFFFF)
        {
            out.push_back((wchar_t)cp);
        }
        else
        {
            cp -= 0x10000;
            out.push_back((wchar_t)(0xD800 + (cp >> 10)));
            out.push_back((wchar_t)(0xDC00 + (cp & 0x3FF)));
        }
    }

    static std::wstring DecodeUtf32(const std::vector<uint8_t>& bytes, size_t offset, bool bigEndian)
    {
        std::wstring out;
        size_t count = (bytes.size() > offset) ? (bytes.size() - offset) / 4 : 0;
        for (size_t i = 0; i < count; ++i)
        {
            uint8_t b0 = bytes[offset + i * 4];
            uint8_t b1 = bytes[offset + i * 4 + 1];
            uint8_t b2 = bytes[offset + i * 4 + 2];
            uint8_t b3 = bytes[offset + i * 4 + 3];
            uint32_t cp = bigEndian
                ? ((uint32_t(b0) << 24) | (uint32_t(b1) << 16) | (uint32_t(b2) << 8) | b3)
                : ((uint32_t(b3) << 24) | (uint32_t(b2) << 16) | (uint32_t(b1) << 8) | b0);
            if (cp > 0x10FFFF) cp = 0xFFFD;
            AppendUtf8(out, cp);
        }
        return out;
    }

    static bool LooksLikeUtf16(const std::vector<uint8_t>& bytes, bool& bigEndian)
    {
        bigEndian = false;
        if (bytes.size() < 4 || (bytes.size() & 1) != 0) return false;
        size_t sample = std::min<size_t>(bytes.size(), 4096);
        int zeroEven = 0, zeroOdd = 0;
        for (size_t i = 0; i < sample; ++i)
        {
            if (bytes[i] == 0)
            {
                if ((i & 1) == 0) ++zeroEven; else ++zeroOdd;
            }
        }
        size_t half = sample / 2;
        if (half == 0) return false;
        if (zeroOdd > (int)(half * 3 / 4) && zeroEven == 0)
        {
            bigEndian = false;
            return true;
        }
        if (zeroEven > (int)(half * 3 / 4) && zeroOdd == 0)
        {
            bigEndian = true;
            return true;
        }
        return false;
    }

    std::wstring EncodingLabel(TextEncodingKind kind)
    {
        switch (kind)
        {
        case TextEncodingKind::Utf8: return L"UTF-8";
        case TextEncodingKind::Utf8Bom: return L"UTF-8 BOM";
        case TextEncodingKind::Utf16Le: return L"UTF-16 LE";
        case TextEncodingKind::Utf16Be: return L"UTF-16 BE";
        case TextEncodingKind::Utf32Le: return L"UTF-32 LE";
        case TextEncodingKind::Utf32Be: return L"UTF-32 BE";
        case TextEncodingKind::Ansi: return L"ANSI";
        case TextEncodingKind::Oem: return L"OEM";
        }
        return L"UTF-8";
    }

    std::wstring EolLabel(LineEnding eol)
    {
        switch (eol)
        {
        case LineEnding::CrLf: return L"CRLF";
        case LineEnding::Lf: return L"LF";
        case LineEnding::Cr: return L"CR";
        }
        return L"CRLF";
    }

    std::wstring NormalizeToLf(const std::wstring& text)
    {
        if (text.empty() || text.find(L'\r') == std::wstring::npos) return text;
        std::wstring out;
        out.reserve(text.size());
        for (size_t i = 0; i < text.size(); ++i)
        {
            wchar_t c = text[i];
            if (c == L'\r')
            {
                out.push_back(L'\n');
                if (i + 1 < text.size() && text[i + 1] == L'\n') ++i;
            }
            else
            {
                out.push_back(c);
            }
        }
        return out;
    }

    std::wstring FromLf(const std::wstring& text, LineEnding eol)
    {
        if (eol == LineEnding::Lf) return text;
        const wchar_t* repl = (eol == LineEnding::Cr) ? L"\r" : L"\r\n";
        std::wstring out;
        out.reserve(text.size() + text.size() / 16);
        for (wchar_t c : text)
        {
            if (c == L'\n') out += repl;
            else out.push_back(c);
        }
        return out;
    }

    LineEnding DetectLineEnding(const std::wstring& text)
    {
        int crlf = 0, lf = 0, cr = 0;
        for (size_t i = 0; i < text.size(); ++i)
        {
            wchar_t c = text[i];
            if (c == L'\r')
            {
                if (i + 1 < text.size() && text[i + 1] == L'\n')
                {
                    ++crlf;
                    ++i;
                }
                else
                {
                    ++cr;
                }
            }
            else if (c == L'\n')
            {
                ++lf;
            }
        }
        if (crlf == 0 && lf == 0 && cr == 0) return LineEnding::CrLf;
        if (crlf >= lf && crlf >= cr) return LineEnding::CrLf;
        if (lf >= cr) return LineEnding::Lf;
        return LineEnding::Cr;
    }

    LoadedText Decode(const std::vector<uint8_t>& bytes)
    {
        LoadedText result;
        result.byteCount = bytes.size();
        std::wstring text;
        if (StartsWith(bytes, { 0xEF, 0xBB, 0xBF }))
        {
            result.encoding = TextEncodingKind::Utf8Bom;
            bool ok = true;
            text = DecodeUtf8(bytes, 3, false, ok);
        }
        else if (StartsWith(bytes, { 0xFF, 0xFE, 0x00, 0x00 }))
        {
            result.encoding = TextEncodingKind::Utf32Le;
            text = DecodeUtf32(bytes, 4, false);
        }
        else if (StartsWith(bytes, { 0x00, 0x00, 0xFE, 0xFF }))
        {
            result.encoding = TextEncodingKind::Utf32Be;
            text = DecodeUtf32(bytes, 4, true);
        }
        else if (StartsWith(bytes, { 0xFF, 0xFE }))
        {
            result.encoding = TextEncodingKind::Utf16Le;
            text = DecodeUtf16(bytes, 2, false);
        }
        else if (StartsWith(bytes, { 0xFE, 0xFF }))
        {
            result.encoding = TextEncodingKind::Utf16Be;
            text = DecodeUtf16(bytes, 2, true);
        }
        else
        {
            bool bigEndian = false;
            if (LooksLikeUtf16(bytes, bigEndian))
            {
                result.encoding = bigEndian ? TextEncodingKind::Utf16Be : TextEncodingKind::Utf16Le;
                text = DecodeUtf16(bytes, 0, bigEndian);
            }
            else
            {
                bool ok = false;
                text = DecodeUtf8(bytes, 0, true, ok);
                if (ok)
                {
                    result.encoding = TextEncodingKind::Utf8;
                }
                else
                {
                    result.encoding = TextEncodingKind::Ansi;
                    text = DecodeCodePage(bytes, 0, ::GetACP());
                }
            }
        }
        result.lineEnding = DetectLineEnding(text);
        result.text = std::move(text);
        return result;
    }

    LoadedText LoadFile(const std::wstring& path)
    {
        std::vector<uint8_t> bytes;
        std::wstring error;
        if (!util::ReadAllBytes(path, bytes, error))
        {
            throw util::AppError{ error };
        }
        return Decode(bytes);
    }

    static void AppendBytes(std::vector<uint8_t>& out, const void* data, size_t size)
    {
        const uint8_t* p = (const uint8_t*)data;
        out.insert(out.end(), p, p + size);
    }

    static void EncodeUtf32(const std::wstring& text, std::vector<uint8_t>& out, bool bigEndian)
    {
        for (size_t i = 0; i < text.size(); ++i)
        {
            uint32_t cp = (uint16_t)text[i];
            if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < text.size())
            {
                uint32_t low = (uint16_t)text[i + 1];
                if (low >= 0xDC00 && low <= 0xDFFF)
                {
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                    ++i;
                }
            }
            if (cp > 0x10FFFF) cp = 0xFFFD;
            uint8_t b[4];
            if (bigEndian)
            {
                b[0] = (uint8_t)(cp >> 24); b[1] = (uint8_t)(cp >> 16); b[2] = (uint8_t)(cp >> 8); b[3] = (uint8_t)cp;
            }
            else
            {
                b[0] = (uint8_t)cp; b[1] = (uint8_t)(cp >> 8); b[2] = (uint8_t)(cp >> 16); b[3] = (uint8_t)(cp >> 24);
            }
            out.insert(out.end(), b, b + 4);
        }
    }

    static std::vector<uint8_t> EncodeCodePage(const std::wstring& text, UINT cp)
    {
        std::vector<uint8_t> out;
        if (text.empty()) return out;
        int n = ::WideCharToMultiByte(cp, 0, text.data(), (int)text.size(), nullptr, 0, nullptr, nullptr);
        if (n <= 0) return out;
        out.resize((size_t)n);
        ::WideCharToMultiByte(cp, 0, text.data(), (int)text.size(), (char*)out.data(), n, nullptr, nullptr);
        return out;
    }

    std::vector<uint8_t> Encode(const std::wstring& textLf, TextEncodingKind encoding, LineEnding eol)
    {
        std::wstring text = FromLf(textLf, eol);
        std::vector<uint8_t> out;
        switch (encoding)
        {
        case TextEncodingKind::Utf8:
            out = EncodeCodePage(text, CP_UTF8);
            break;
        case TextEncodingKind::Utf8Bom:
            out = { 0xEF, 0xBB, 0xBF };
            {
                auto body = EncodeCodePage(text, CP_UTF8);
                out.insert(out.end(), body.begin(), body.end());
            }
            break;
        case TextEncodingKind::Utf16Le:
            out = { 0xFF, 0xFE };
            AppendBytes(out, text.data(), text.size() * sizeof(wchar_t));
            break;
        case TextEncodingKind::Utf16Be:
            out = { 0xFE, 0xFF };
            for (wchar_t c : text)
            {
                uint16_t v = (uint16_t)c;
                out.push_back((uint8_t)(v >> 8));
                out.push_back((uint8_t)v);
            }
            break;
        case TextEncodingKind::Utf32Le:
            out = { 0xFF, 0xFE, 0x00, 0x00 };
            EncodeUtf32(text, out, false);
            break;
        case TextEncodingKind::Utf32Be:
            out = { 0x00, 0x00, 0xFE, 0xFF };
            EncodeUtf32(text, out, true);
            break;
        case TextEncodingKind::Ansi:
            out = EncodeCodePage(text, ::GetACP());
            break;
        case TextEncodingKind::Oem:
            out = EncodeCodePage(text, ::GetOEMCP());
            break;
        }
        return out;
    }

    void SaveFile(const std::wstring& path, const std::wstring& textLf, TextEncodingKind encoding, LineEnding eol)
    {
        auto bytes = Encode(textLf, encoding, eol);
        std::wstring error;
        if (!util::WriteAllBytes(path, bytes, error))
        {
            throw util::AppError{ error };
        }
    }
}
