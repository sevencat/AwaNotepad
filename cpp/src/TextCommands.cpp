#include "common.h"
#include "TextCommands.h"
#include "TextEncoding.h"
#include "Util.h"

#include <ctime>
#include <cwctype>

namespace textcmd
{
    struct DocState
    {
        std::wstring text;
        std::vector<std::wstring> lines;
        monac_selection_t selection{};
        uint32_t startLine = 0, startCol = 0, endLine = 0, endCol = 0;
        bool hasSelection = false;

        uint32_t CaretLine() const { return selection.active.line; }
        uint32_t CaretCol() const { return selection.active.col; }
    };

    std::wstring GetText(monac_editor_t* ed)
    {
        size_t required = monac_get_text(ed, nullptr, 0);
        if (required == 0) return L"";
        std::wstring buf(required + 1, L'\0');
        size_t written = monac_get_text(ed, buf.data(), required + 1);
        if (written > buf.size()) written = buf.size();
        buf.resize(written);
        return buf;
    }

    std::wstring GetLine(monac_editor_t* ed, uint32_t line)
    {
        size_t required = monac_get_line(ed, line, nullptr, 0);
        if (required == 0) return L"";
        std::wstring buf(required + 1, L'\0');
        size_t written = monac_get_line(ed, line, buf.data(), required + 1);
        if (written > buf.size()) written = buf.size();
        buf.resize(written);
        return buf;
    }

    monac_pos_t PrimaryCaret(monac_editor_t* ed)
    {
        monac_selection_t sel{};
        size_t count = monac_get_selections(ed, &sel, 1);
        if (count == 0) return { 0, 0 };
        return sel.active;
    }

    static std::vector<std::wstring> SplitLines(const std::wstring& text)
    {
        return util::Split(text, L'\n', false);
    }

    static int ComparePos(monac_pos_t a, monac_pos_t b)
    {
        if (a.line != b.line) return a.line < b.line ? -1 : 1;
        if (a.col != b.col) return a.col < b.col ? -1 : 1;
        return 0;
    }

    static monac_pos_t ClampPos(monac_pos_t pos, const std::vector<std::wstring>& lines)
    {
        if (lines.empty()) return { 0, 0 };
        uint32_t line = std::min<uint32_t>(pos.line, (uint32_t)(lines.size() - 1));
        uint32_t col = std::min<uint32_t>(pos.col, (uint32_t)lines[line].size());
        return { line, col };
    }

    static DocState GetState(monac_editor_t* ed)
    {
        DocState s;
        s.text = textfile::NormalizeToLf(GetText(ed));
        s.lines = SplitLines(s.text);
        if (s.lines.empty()) s.lines.push_back(L"");
        monac_selection_t primary{};
        size_t count = monac_get_selections(ed, &primary, 1);
        if (count == 0)
        {
            primary.anchor = { 0, 0 };
            primary.active = { 0, 0 };
        }
        monac_pos_t a = ClampPos(primary.anchor, s.lines);
        monac_pos_t b = ClampPos(primary.active, s.lines);
        monac_pos_t start = ComparePos(a, b) <= 0 ? a : b;
        monac_pos_t end = ComparePos(a, b) <= 0 ? b : a;
        s.hasSelection = (start.line != end.line || start.col != end.col);
        s.selection.anchor = start;
        s.selection.active = end;
        s.startLine = start.line;
        s.startCol = start.col;
        s.endLine = end.line;
        s.endCol = end.col;
        return s;
    }

    static void SetSingleSelection(monac_editor_t* ed, monac_pos_t anchor, monac_pos_t active)
    {
        monac_selection_t sel{};
        sel.anchor = anchor;
        sel.active = active;
        monac_set_selections(ed, &sel, 1);
    }

    static uint32_t OldLineCount(monac_editor_t* ed, uint32_t& lastLen)
    {
        size_t count = monac_get_line_count(ed);
        if (count == 0)
        {
            lastLen = 0;
            return 1;
        }
        uint32_t last = (uint32_t)(count - 1);
        lastLen = (uint32_t)GetLine(ed, last).size();
        return (uint32_t)count;
    }

    // Convert a character offset (in LF-normalized text) to a monac line/column position.
    static monac_pos_t PosAtOffset(const std::wstring& text, size_t offset)
    {
        uint32_t line = 0, col = 0;
        size_t limit = std::min(offset, text.size());
        for (size_t i = 0; i < limit; ++i)
        {
            if (text[i] == L'\n') { ++line; col = 0; }
            else ++col;
        }
        return { line, col };
    }

    static void ApplySingleEdit(monac_editor_t* ed, monac_pos_t start, monac_pos_t end, const std::wstring& text)
    {
        monac_text_edit_t edit{};
        edit.range.start = start;
        edit.range.end = end;
        edit.text = text.empty() ? L"" : text.c_str();
        edit.len = text.size();
        monac_apply_edits(ed, &edit, 1);
    }

    static void ReplaceDocument(monac_editor_t* ed, const std::wstring& newTextLf,
        uint32_t anchorLine, uint32_t anchorCol, uint32_t activeLine, uint32_t activeCol,
        uint32_t oldLineCount, uint32_t oldLastLen)
    {
        (void)oldLineCount; (void)oldLastLen;
        // monac invalidates projection lines based on each edit's offset (delta observer).
        // Replacing the whole document with a single edit at (0,0) only marks the first line
        // stale, so apply localized edits instead, mirroring how monac's own key input edits work.
        std::wstring oldText = textfile::NormalizeToLf(GetText(ed));
        if (oldText != newTextLf)
        {
            std::vector<std::wstring> oldLines = SplitLines(oldText);
            std::vector<std::wstring> newLines = SplitLines(newTextLf);
            if (oldLines.size() == newLines.size())
            {
                for (size_t i = 0; i < oldLines.size(); ++i)
                {
                    if (oldLines[i] != newLines[i])
                    {
                        ApplySingleEdit(ed, { (uint32_t)i, 0 }, { (uint32_t)i, (uint32_t)oldLines[i].size() }, newLines[i]);
                    }
                }
            }
            else
            {
                size_t prefix = 0;
                size_t oldEnd = oldText.size();
                size_t newEnd = newTextLf.size();
                while (prefix < oldEnd && prefix < newEnd && oldText[prefix] == newTextLf[prefix]) ++prefix;
                while (oldEnd > prefix && newEnd > prefix && oldText[oldEnd - 1] == newTextLf[newEnd - 1])
                {
                    --oldEnd;
                    --newEnd;
                }
                monac_pos_t startPos = PosAtOffset(oldText, prefix);
                monac_pos_t endPos = PosAtOffset(oldText, oldEnd);
                std::wstring middle = newTextLf.substr(prefix, newEnd - prefix);
                ApplySingleEdit(ed, startPos, endPos, middle);
            }
        }

        std::vector<std::wstring> targetLines = SplitLines(newTextLf);
        monac_pos_t anchor = ClampPos({ anchorLine, anchorCol }, targetLines);
        monac_pos_t active = ClampPos({ activeLine, activeCol }, targetLines);
        SetSingleSelection(ed, anchor, active);
    }

    static void ReplaceWithLines(monac_editor_t* ed, const std::vector<std::wstring>& lines,
        uint32_t anchorLine, uint32_t anchorCol, uint32_t activeLine, uint32_t activeCol,
        uint32_t oldLineCount, uint32_t oldLastLen)
    {
        ReplaceDocument(ed, util::Join(lines, L"\n"), anchorLine, anchorCol, activeLine, activeCol, oldLineCount, oldLastLen);
    }

    static size_t OffsetOf(const std::vector<std::wstring>& lines, monac_pos_t pos)
    {
        size_t offset = 0;
        for (uint32_t i = 0; i < pos.line && i < lines.size(); ++i)
        {
            offset += lines[i].size() + 1;
        }
        if (pos.line < lines.size())
        {
            offset += std::min<size_t>(pos.col, lines[pos.line].size());
        }
        return offset;
    }

    static void ReplaceSpan(monac_editor_t* ed, const DocState& state, monac_pos_t start, monac_pos_t end,
        const std::wstring& replacement, bool selectReplacement)
    {
        (void)state;
        std::wstring text = textfile::NormalizeToLf(replacement);
        ApplySingleEdit(ed, start, end, text);
        int newlines = 0;
        int lastNl = -1;
        for (int i = 0; i < (int)text.size(); ++i)
        {
            if (text[i] == L'\n')
            {
                ++newlines;
                lastNl = i;
            }
        }
        uint32_t endLine = newlines == 0 ? start.line : start.line + (uint32_t)newlines;
        uint32_t endCol = newlines == 0 ? start.col + (uint32_t)text.size() : (uint32_t)(text.size() - lastNl - 1);
        if (selectReplacement)
        {
            SetSingleSelection(ed, start, { endLine, endCol });
        }
        else
        {
            SetSingleSelection(ed, start, start);
        }
    }

    static std::pair<int, int> SelectedLineRange(const DocState& state)
    {
        int first = (int)state.startLine;
        int last = (int)state.endLine;
        if (state.hasSelection && state.endCol == 0 && last > first)
        {
            --last;
        }
        int count = (int)state.lines.size();
        first = std::clamp(first, 0, std::max(0, count - 1));
        last = std::clamp(last, first, std::max(first, count - 1));
        return { first, last };
    }

    static std::pair<int, int> DocumentOrSelectionLines(const DocState& state)
    {
        if (state.hasSelection) return SelectedLineRange(state);
        return { 0, (int)state.lines.size() - 1 };
    }

    static void ApplyRangeEdit(monac_editor_t* ed, const DocState& s, const std::vector<std::wstring>& newLines, int first, int last)
    {
        (void)first; (void)last;
        uint32_t anchorLine = (uint32_t)std::clamp((int)s.startLine, 0, (int)newLines.size() - 1);
        uint32_t activeLine = (uint32_t)std::clamp((int)s.endLine, 0, (int)newLines.size() - 1);
        uint32_t anchorCol = (uint32_t)std::min<size_t>(s.startCol, newLines[anchorLine].size());
        uint32_t activeCol = (uint32_t)std::min<size_t>(s.endCol, newLines[activeLine].size());
        uint32_t oldLineCount = (uint32_t)s.lines.size();
        uint32_t oldLastLen = (uint32_t)s.lines.back().size();
        ReplaceWithLines(ed, newLines, anchorLine, anchorCol, activeLine, activeCol, oldLineCount, oldLastLen);
    }

    void DuplicateLine(monac_editor_t* ed)
    {
        DocState s = GetState(ed);
        auto [first, last] = SelectedLineRange(s);
        std::vector<std::wstring> lines = s.lines;
        std::vector<std::wstring> copy(lines.begin() + first, lines.begin() + last + 1);
        lines.insert(lines.begin() + last + 1, copy.begin(), copy.end());
        int newCaretLine = last + 1;
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        ReplaceWithLines(ed, lines, (uint32_t)newCaretLine, s.CaretCol(), (uint32_t)newCaretLine, s.CaretCol(), oldCount, oldLast);
    }

    void DeleteLine(monac_editor_t* ed)
    {
        DocState s = GetState(ed);
        if (s.lines.size() <= 1)
        {
            uint32_t oldLast = 0;
            uint32_t oldCount = OldLineCount(ed, oldLast);
            ReplaceDocument(ed, L"", 0, 0, 0, 0, oldCount, oldLast);
            return;
        }
        auto [first, last] = SelectedLineRange(s);
        std::vector<std::wstring> lines = s.lines;
        lines.erase(lines.begin() + first, lines.begin() + last + 1);
        if (lines.empty()) lines.push_back(L"");
        int newLine = std::min(first, (int)lines.size() - 1);
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        ReplaceWithLines(ed, lines, (uint32_t)newLine, 0, (uint32_t)newLine, 0, oldCount, oldLast);
    }

    void MoveLine(monac_editor_t* ed, int delta)
    {
        DocState s = GetState(ed);
        auto [first, last] = SelectedLineRange(s);
        if (delta < 0 && first == 0) return;
        if (delta > 0 && last >= (int)s.lines.size() - 1) return;
        std::vector<std::wstring> lines = s.lines;
        std::vector<std::wstring> block(lines.begin() + first, lines.begin() + last + 1);
        lines.erase(lines.begin() + first, lines.begin() + last + 1);
        int insertAt = delta > 0 ? first + 1 : first - 1;
        lines.insert(lines.begin() + insertAt, block.begin(), block.end());
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        if (s.hasSelection)
        {
            int anchorLine = (int)s.startLine + delta;
            int activeLine = (int)s.endLine + delta;
            ReplaceWithLines(ed, lines,
                (uint32_t)std::clamp(anchorLine, 0, (int)lines.size() - 1), s.startCol,
                (uint32_t)std::clamp(activeLine, 0, (int)lines.size() - 1), s.endCol,
                oldCount, oldLast);
        }
        else
        {
            int newCaret = first + delta;
            ReplaceWithLines(ed, lines, (uint32_t)newCaret, s.CaretCol(), (uint32_t)newCaret, s.CaretCol(), oldCount, oldLast);
        }
    }

    void TrimTrailingBlanks(monac_editor_t* ed)
    {
        DocState s = GetState(ed);
        auto [first, last] = DocumentOrSelectionLines(s);
        std::vector<std::wstring> lines = s.lines;
        bool changed = false;
        for (int i = first; i <= last && i < (int)lines.size(); ++i)
        {
            std::wstring trimmed = lines[i];
            while (!trimmed.empty() && (trimmed.back() == L' ' || trimmed.back() == L'\t')) trimmed.pop_back();
            if (trimmed.size() != lines[i].size())
            {
                lines[i] = trimmed;
                changed = true;
            }
        }
        if (!changed) return;
        ApplyRangeEdit(ed, s, lines, first, last);
    }

    void RemoveBlankLines(monac_editor_t* ed)
    {
        DocState s = GetState(ed);
        auto [first, last] = DocumentOrSelectionLines(s);
        std::vector<std::wstring> lines = s.lines;
        std::vector<std::wstring> kept;
        for (int i = 0; i < first && i < (int)lines.size(); ++i) kept.push_back(lines[i]);
        for (int i = first; i <= last && i < (int)lines.size(); ++i)
        {
            if (!util::Trim(lines[i]).empty()) kept.push_back(lines[i]);
        }
        for (int i = last + 1; i < (int)lines.size(); ++i) kept.push_back(lines[i]);
        if (kept.size() == lines.size()) return;
        if (kept.empty()) kept.push_back(L"");
        int newLine = std::clamp(first, 0, (int)kept.size() - 1);
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        ReplaceWithLines(ed, kept, (uint32_t)newLine, 0, (uint32_t)newLine, 0, oldCount, oldLast);
    }

    void MergeBlankLines(monac_editor_t* ed)
    {
        DocState s = GetState(ed);
        auto [first, last] = DocumentOrSelectionLines(s);
        const auto& lines = s.lines;
        std::vector<std::wstring> result;
        bool changed = false;
        for (int i = 0; i < (int)lines.size(); ++i)
        {
            bool inRange = i >= first && i <= last;
            bool blank = util::Trim(lines[i]).empty();
            if (inRange && blank && !result.empty() && util::Trim(result.back()).empty())
            {
                changed = true;
                continue;
            }
            result.push_back(lines[i]);
        }
        if (!changed) return;
        if (result.empty()) result.push_back(L"");
        int newLine = std::clamp(first, 0, (int)result.size() - 1);
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        ReplaceWithLines(ed, result, (uint32_t)newLine, 0, (uint32_t)newLine, 0, oldCount, oldLast);
    }

    void SortLines(monac_editor_t* ed, bool descending, bool ignoreCase)
    {
        DocState s = GetState(ed);
        auto [first, last] = DocumentOrSelectionLines(s);
        if (last <= first) return;
        std::vector<std::wstring> lines = s.lines;
        std::vector<std::wstring> slice(lines.begin() + first, lines.begin() + last + 1);
        auto cmp = [ignoreCase](const std::wstring& a, const std::wstring& b) {
            return ignoreCase ? (_wcsicmp(a.c_str(), b.c_str()) < 0) : (a < b);
        };
        std::stable_sort(slice.begin(), slice.end(), cmp);
        if (descending) std::reverse(slice.begin(), slice.end());
        // Compare to decide whether to apply.
        bool same = true;
        for (size_t i = 0; i < slice.size(); ++i)
        {
            if (lines[first + (int)i] != slice[i]) { same = false; break; }
        }
        if (same) return;
        for (size_t i = 0; i < slice.size(); ++i) lines[first + (int)i] = slice[i];
        ApplyRangeEdit(ed, s, lines, first, last);
    }

    void JoinLines(monac_editor_t* ed)
    {
        DocState s = GetState(ed);
        auto [first, last] = SelectedLineRange(s);
        if (last >= (int)s.lines.size() - 1) return;
        std::vector<std::wstring> lines = s.lines;
        int caret = (int)lines[first].size() + (first == (int)s.endLine ? (int)s.endCol : 0);
        std::wstring joined;
        for (int i = first; i <= last + 1 && i < (int)lines.size(); ++i) joined += lines[i];
        lines.erase(lines.begin() + first, lines.begin() + std::min((int)lines.size(), last + 2));
        lines.insert(lines.begin() + first, joined);
        int lineLen = (int)joined.size();
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        int caretPos = std::min(caret, lineLen);
        ReplaceWithLines(ed, lines, (uint32_t)first, (uint32_t)caretPos, (uint32_t)first, (uint32_t)caretPos, oldCount, oldLast);
    }

    void TransposeLines(monac_editor_t* ed)
    {
        DocState s = GetState(ed);
        auto [first, last] = SelectedLineRange(s);
        if (first <= 0) return;
        std::vector<std::wstring> lines = s.lines;
        std::wstring above = lines[first - 1];
        std::vector<std::wstring> block(lines.begin() + first, lines.begin() + last + 1);
        lines.erase(lines.begin() + (first - 1), lines.begin() + last + 1);
        lines.insert(lines.begin() + (first - 1), block.begin(), block.end());
        lines.insert(lines.begin() + (first - 1 + (int)block.size()), above);
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        if (s.hasSelection)
        {
            ReplaceWithLines(ed, lines, (uint32_t)(s.startLine - 1), s.startCol, (uint32_t)(s.endLine - 1), s.endCol, oldCount, oldLast);
        }
        else
        {
            ReplaceWithLines(ed, lines, s.startLine - 1, s.startCol, s.startLine - 1, s.startCol, oldCount, oldLast);
        }
    }

    static std::wstring MapCase(const std::wstring& s, DWORD flags)
    {
        if (s.empty()) return s;
        // "!x!" is the documented invariant-locale name (LOCALE_NAME_INV_FRAG).
        const wchar_t* invLocale = L"!x!";
        int need = ::LCMapStringEx(invLocale, flags, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr, 0);
        if (need <= 0) return s;
        std::wstring out((size_t)need, L'\0');
        int got = ::LCMapStringEx(invLocale, flags, s.c_str(), (int)s.size(), out.data(), need, nullptr, nullptr, 0);
        out.resize(got > 0 ? (size_t)got : 0);
        return out;
    }

    static bool IsUpperChar(wchar_t c)
    {
        if (c >= L'A' && c <= L'Z') return true;
        if (c < 0x80) return false;
        WORD t = 0;
        return ::GetStringTypeW(CT_CTYPE1, &c, 1, &t) && (t & C1_UPPER) != 0;
    }

    static bool IsLowerChar(wchar_t c)
    {
        if (c >= L'a' && c <= L'z') return true;
        if (c < 0x80) return false;
        WORD t = 0;
        return ::GetStringTypeW(CT_CTYPE1, &c, 1, &t) && (t & C1_LOWER) != 0;
    }

    static wchar_t UpperChar(wchar_t c)
    {
        wchar_t buf[1] = { c };
        ::CharUpperBuffW(buf, 1);
        return buf[0];
    }

    static wchar_t LowerChar(wchar_t c)
    {
        wchar_t buf[1] = { c };
        ::CharLowerBuffW(buf, 1);
        return buf[0];
    }

    static std::wstring TitleCaseText(const std::wstring& s)
    {
        std::wstring lower = MapCase(s, LCMAP_LOWERCASE);
        std::wstring out = lower;
        bool atWordStart = true;
        for (size_t i = 0; i < out.size(); ++i)
        {
            wchar_t c = out[i];
            bool letter = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || IsUpperChar(c) || IsLowerChar(c);
            if (letter)
            {
                if (atWordStart) out[i] = UpperChar(c);
                atWordStart = false;
            }
            else
            {
                atWordStart = (c != L'\'' && c != 0x2019);
            }
        }
        return out;
    }

    static std::wstring SentenceCaseText(const std::wstring& s)
    {
        std::wstring lower = MapCase(s, LCMAP_LOWERCASE);
        std::wstring out = lower;
        bool startOfSentence = true;
        for (size_t i = 0; i < out.size(); ++i)
        {
            wchar_t c = out[i];
            bool letter = (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || IsUpperChar(c) || IsLowerChar(c);
            if (startOfSentence && letter)
            {
                out[i] = UpperChar(c);
                startOfSentence = false;
            }
            else
            {
                startOfSentence = (c == L'.' || c == L'!' || c == L'?' || c == L'\n');
            }
        }
        return out;
    }

    static std::wstring InvertCaseText(const std::wstring& s)
    {
        std::wstring out = s;
        for (size_t i = 0; i < out.size(); ++i)
        {
            wchar_t c = out[i];
            if (IsUpperChar(c)) out[i] = LowerChar(c);
            else if (IsLowerChar(c)) out[i] = UpperChar(c);
        }
        return out;
    }

    static std::wstring Transform(const std::wstring& s, CaseStyle style)
    {
        switch (style)
        {
        case CaseStyle::Upper: return MapCase(s, LCMAP_UPPERCASE);
        case CaseStyle::Lower: return MapCase(s, LCMAP_LOWERCASE);
        case CaseStyle::Title: return TitleCaseText(s);
        case CaseStyle::Sentence: return SentenceCaseText(s);
        case CaseStyle::Invert: return InvertCaseText(s);
        }
        return s;
    }

    void ConvertCase(monac_editor_t* ed, CaseStyle style)
    {
        DocState s = GetState(ed);
        if (s.hasSelection)
        {
            size_t startOffset = OffsetOf(s.lines, { s.startLine, s.startCol });
            size_t endOffset = OffsetOf(s.lines, { s.endLine, s.endCol });
            if (startOffset > s.text.size()) startOffset = s.text.size();
            if (endOffset > s.text.size()) endOffset = s.text.size();
            if (endOffset < startOffset) std::swap(startOffset, endOffset);
            std::wstring selected = s.text.substr(startOffset, endOffset - startOffset);
            std::wstring converted = Transform(selected, style);
            if (converted == selected) return;
            ReplaceSpan(ed, s, { s.startLine, s.startCol }, { s.endLine, s.endCol }, converted, true);
            return;
        }
        int line = (int)s.startLine;
        if (line < 0 || line >= (int)s.lines.size()) return;
        const std::wstring& source = s.lines[line];
        std::wstring result = Transform(source, style);
        if (result == source) return;
        std::vector<std::wstring> lines = s.lines;
        lines[line] = result;
        uint32_t oldLast = 0;
        uint32_t oldCount = OldLineCount(ed, oldLast);
        uint32_t col = (uint32_t)std::min<size_t>(s.CaretCol(), result.size());
        ReplaceWithLines(ed, lines, (uint32_t)line, col, (uint32_t)line, col, oldCount, oldLast);
    }

    void InsertAtCaret(monac_editor_t* ed, const std::wstring& textLf)
    {
        DocState s = GetState(ed);
        std::wstring inserted = textfile::NormalizeToLf(textLf);
        if (s.hasSelection)
        {
            ReplaceSpan(ed, s, { s.startLine, s.startCol }, { s.endLine, s.endCol }, inserted, false);
            return;
        }
        ReplaceSpan(ed, s, { s.startLine, s.startCol }, { s.startLine, s.startCol }, inserted, false);
        int newlines = 0;
        int lastNl = -1;
        for (int i = 0; i < (int)inserted.size(); ++i)
        {
            if (inserted[i] == L'\n') { ++newlines; lastNl = i; }
        }
        uint32_t endLine = s.startLine + (uint32_t)newlines;
        uint32_t endCol = newlines == 0 ? s.startCol + (uint32_t)inserted.size() : (uint32_t)(inserted.size() - lastNl - 1);
        SetSingleSelection(ed, { endLine, endCol }, { endLine, endCol });
    }

    void InsertDateTime(monac_editor_t* ed, DateTimeKind kind)
    {
        SYSTEMTIME st{};
        if (kind == DateTimeKind::UtcDateTime) ::GetSystemTime(&st);
        else ::GetLocalTime(&st);
        wchar_t buf[64];
        std::wstring text;
        switch (kind)
        {
        case DateTimeKind::ShortDate:
            swprintf_s(buf, L"%04u-%02u-%02u", st.wYear, st.wMonth, st.wDay);
            text = buf;
            break;
        case DateTimeKind::UnixTimestamp:
            text = std::to_wstring((long long)::_time64(nullptr));
            break;
        case DateTimeKind::UtcDateTime:
        case DateTimeKind::LongDate:
        default:
            swprintf_s(buf, L"%04u-%02u-%02u %02u:%02u:%02u", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
            text = buf;
            break;
        }
        InsertAtCaret(ed, text);
    }

    void GoToLine(monac_editor_t* ed, int line1Based, int col1Based)
    {
        int lineCount = (int)monac_get_line_count(ed);
        if (lineCount <= 0) return;
        int line = std::clamp(line1Based - 1, 0, lineCount - 1);
        std::wstring lineText = GetLine(ed, (uint32_t)line);
        int col = std::clamp(col1Based - 1, 0, (int)lineText.size());
        monac_pos_t pos{ (uint32_t)line, (uint32_t)col };
        SetSingleSelection(ed, pos, pos);
    }

    void SelectAll(monac_editor_t* ed)
    {
        int lines = (int)monac_get_line_count(ed);
        if (lines <= 0) return;
        uint32_t lastLine = (uint32_t)(lines - 1);
        uint32_t lastCol = (uint32_t)GetLine(ed, lastLine).size();
        SetSingleSelection(ed, { 0, 0 }, { lastLine, lastCol });
    }
}
