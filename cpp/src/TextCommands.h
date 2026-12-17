#pragma once

#include <string>

namespace textcmd
{
    enum class CaseStyle
    {
        Upper,
        Lower,
        Title,
        Sentence,
        Invert,
    };

    enum class DateTimeKind
    {
        ShortDate,
        LongDate,
        UtcDateTime,
        UnixTimestamp,
    };

    struct CaretPos
    {
        int line = 0;
        int col = 0;
    };

    CaretPos PrimaryCaret(HWND sci);
    std::wstring GetText(HWND sci);
    std::wstring GetLine(HWND sci, uint32_t line);

    void DuplicateLine(HWND sci);
    void DeleteLine(HWND sci);
    void MoveLine(HWND sci, int delta);
    void TrimTrailingBlanks(HWND sci);
    void RemoveBlankLines(HWND sci);
    void MergeBlankLines(HWND sci);
    void SortLines(HWND sci, bool descending, bool ignoreCase);
    void JoinLines(HWND sci);
    void TransposeLines(HWND sci);
    void ConvertCase(HWND sci, CaseStyle style);
    void InsertAtCaret(HWND sci, const std::wstring& textLf);
    void InsertDateTime(HWND sci, DateTimeKind kind);
    void GoToLine(HWND sci, int line1Based, int col1Based);
    void SelectAll(HWND sci);
}
