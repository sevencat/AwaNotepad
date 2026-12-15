#pragma once

#include <string>
#include <vector>
#include <cstdint>

enum class TextEncodingKind
{
    Utf8,
    Utf8Bom,
    Utf16Le,
    Utf16Be,
    Utf32Le,
    Utf32Be,
    Ansi,
    Oem,
};

enum class LineEnding
{
    CrLf,
    Lf,
    Cr,
};

struct LoadedText
{
    std::wstring text;
    TextEncodingKind encoding = TextEncodingKind::Utf8;
    LineEnding lineEnding = LineEnding::CrLf;
    size_t byteCount = 0;
};

namespace textfile
{
    std::wstring EncodingLabel(TextEncodingKind kind);
    std::wstring EolLabel(LineEnding eol);
    std::wstring NormalizeToLf(const std::wstring& text);
    std::wstring FromLf(const std::wstring& text, LineEnding eol);
    LineEnding DetectLineEnding(const std::wstring& text);
    LoadedText Decode(const std::vector<uint8_t>& bytes);
    LoadedText LoadFile(const std::wstring& path);
    std::vector<uint8_t> Encode(const std::wstring& textLf, TextEncodingKind encoding, LineEnding eol);
    void SaveFile(const std::wstring& path, const std::wstring& textLf, TextEncodingKind encoding, LineEnding eol);
}
