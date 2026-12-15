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

    monac_pos_t PrimaryCaret(monac_editor_t* ed);
    std::wstring GetText(monac_editor_t* ed);
    std::wstring GetLine(monac_editor_t* ed, uint32_t line);

    void DuplicateLine(monac_editor_t* ed);
    void DeleteLine(monac_editor_t* ed);
    void MoveLine(monac_editor_t* ed, int delta);
    void TrimTrailingBlanks(monac_editor_t* ed);
    void RemoveBlankLines(monac_editor_t* ed);
    void MergeBlankLines(monac_editor_t* ed);
    void SortLines(monac_editor_t* ed, bool descending, bool ignoreCase);
    void JoinLines(monac_editor_t* ed);
    void TransposeLines(monac_editor_t* ed);
    void ConvertCase(monac_editor_t* ed, CaseStyle style);
    void InsertAtCaret(monac_editor_t* ed, const std::wstring& textLf);
    void InsertDateTime(monac_editor_t* ed, DateTimeKind kind);
    void GoToLine(monac_editor_t* ed, int line1Based, int col1Based);
    void SelectAll(monac_editor_t* ed);
}
