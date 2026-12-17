#include "common.h"
#include "TextCommands.h"
#include "TextEncoding.h"
#include "Util.h"

#include <ctime>
#include <cwctype>

namespace textcmd
{
    struct Pos
    {
        uint32_t line = 0;
        uint32_t col = 0;
    };

    struct DocState
    {
        std::wstring text;
        std::vector<std::wstring> lines;
        uint32_t startLine = 0, startCol = 0, endLine = 0, endCol = 0;
        uint32_t caretLine = 0, caretCol = 0;
        bool hasSelection = false;

        uint32_t CaretLine() const { return caretLine; }
        uint32_t CaretCol() const { return caretCol; }
    };

    static void Bind(HWND sci)
    {
        if (sci != nullptr) InitScintillaHandle(sci);
    }

    std::wstring GetText(HWND sci)
    {
        if (sci == nullptr) return L"";
        Bind(sci);
        Sci_Position len = SciCall_GetLength();
        if (len <= 0) return L"";
        std::string buf((size_t)len + 1, '\0');
        SciCall_GetText(len + 1, buf.data());
        buf.resize((size_t)len);
        return textfile::NormalizeToLf(util::Utf8ToWide(buf));
    }

    std::wstring GetLine(HWND sci, uint32_t line)
    {
        if (sci == nullptr) return L"";
        Bind(sci);
        Sci_Line count = SciCall_GetLineCount();
        if (count <= 0 || (Sci_Line)line >= count) return L"";
        Sci_Position len = SciCall_GetLineLength((Sci_Line)line);
        if (len <= 0) return L"";
        std::string buf((size_t)len + 1, '\0');
        SciCall_GetLine((Sci_Line)line, buf.data());
        buf.resize((size_t)len);
        while (!buf.empty() && (buf.back() == '\n' || buf.back() == '\r')) buf.pop_back();
        return util::Utf8ToWide(buf);
    }

    CaretPos PrimaryCaret(HWND sci)
    {
        CaretPos result{};
        if (sci == nullptr) return result;
        Bind(sci);
        Sci_Position pos = SciCall_GetCurrentPos();
        result.line = (int)SciCall_LineFromPosition(pos);
        result.col = (int)SciCall_GetColumn(pos);
        return result;
    }

    static std::vector<std::wstring> SplitLines(const std::wstring& text)
    {
        std::vector<std::wstring> lines = util::Split(text, L'\n', false);
        if (lines.empty()) lines.push_back(L"");
        return lines;
    }

    static int ComparePos(Pos a, Pos b)
    {
        if (a.line != b.line) return a.line < b.line ? -1 : 1;
        if (a.col != b.col) return a.col < b.col ? -1 : 1;
        return 0;
    }

    static Pos ClampPos(Pos pos, const std::vector<std::wstring>& lines)
    {
        if (lines.empty()) return { 0, 0 };
        uint32_t line = std::min<uint32_t>(pos.line, (uint32_t)(lines.size() - 1));
        uint32_t col = std::min<uint32_t>(pos.col, (uint32_t)lines[line].size());
        return { line, col };
    }

    static size_t OffsetOf(const std::vector<std::wstring>& lines, Pos pos)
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

    static Sci_Position ByteOffsetOfPos(const std::wstring& text, Pos pos)
    {
        std::vector<std::wstring> lines = SplitLines(text);
        Pos clamped = ClampPos(pos, lines);
        size_t offset = OffsetOf(lines, clamped);
        if (offset > text.size()) offset = text.size();
        return (Sci_Position)util::WideToUtf8(text.substr(0, offset)).size();
    }

    static void SetSelectionByPos(HWND sci, const std::wstring& text, Pos anchor, Pos active)
    {
        if (sci == nullptr) return;
        Bind(sci);
        Sci_Position anchorByte = ByteOffsetOfPos(text, anchor);
        Sci_Position activeByte = ByteOffsetOfPos(text, active);
        SciCall_SetSel(anchorByte, activeByte);
        SciCall_ScrollCaret();
    }

    static DocState GetState(HWND sci)
    {
        DocState s;
        s.text = GetText(sci);
        s.lines = SplitLines(s.text);
        Bind(sci);
        Sci_Position anchorByte = SciCall_GetAnchor();
        Sci_Position activeByte = SciCall_GetCurrentPos();
        Sci_Position totalBytes = (Sci_Position)util::WideToUtf8(s.text).size();
        auto toPos = [&](Sci_Position bytePos) -> Pos {
            if (bytePos < 0) bytePos = 0;
            if (bytePos > totalBytes) bytePos = totalBytes;
            Sci_Line line = SciCall_LineFromPosition(bytePos);
            Sci_Position col = SciCall_GetColumn(bytePos);
            return Pos{ (uint32_t)std::max<Sci_Line>(0, line), (uint32_t)std::max<Sci_Position>(0, col) };
        };
        Pos a = ClampPos(toPos(anchorByte), s.lines);
        Pos b = ClampPos(toPos(activeByte), s.lines);
        Pos start = ComparePos(a, b) <= 0 ? a : b;
        Pos end = ComparePos(a, b) <= 0 ? b : a;
        s.hasSelection = (start.line != end.line || start.col != end.col);
        s.startLine = start.line;
        s.startCol = start.col;
        s.endLine = end.line;
        s.endCol = end.col;
        s.caretLine = end.line;
        s.caretCol = end.col;
        return s;
    }

    static void ApplySingleEdit(HWND sci, Sci_Position startByte, Sci_Position endByte, const std::string& utf8)
    {
        if (sci == nullptr) return;
        Bind(sci);
        SciCall_BeginUndoAction();
        SciCall_SetTargetRange(startByte, endByte);
        SciCall_ReplaceTarget((Sci_Position)utf8.size(), utf8.c_str());
        SciCall_EndUndoAction();
    }

    static void ReplaceDocument(HWND sci, const std::wstring& newTextLf,
        uint32_t anchorLine, uint32_t anchorCol, uint32_t activeLine, uint32_t activeCol)
    {
        if (sci == nullptr) return;
        std::wstring oldText = GetText(sci);
        if (oldText != newTextLf)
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
            Sci_Position startByte = (Sci_Position)util::WideToUtf8(oldText.substr(0, prefix)).size();
            Sci_Position endByte = (Sci_Position)util::WideToUtf8(oldText.substr(0, oldEnd)).size();
            std::string middle = util::WideToUtf8(newTextLf.substr(prefix, newEnd - prefix));
            ApplySingleEdit(sci, startByte, endByte, middle);
        }
        std::vector<std::wstring> newLines = SplitLines(newTextLf);
        Pos anchor = ClampPos({ anchorLine, anchorCol }, newLines);
        Pos active = ClampPos({ activeLine, activeCol }, newLines);
        SetSelectionByPos(sci, newTextLf, anchor, active);
    }

    static void ReplaceWithLines(HWND sci, const std::vector<std::wstring>& lines,
        uint32_t anchorLine, uint32_t anchorCol, uint32_t activeLine, uint32_t activeCol)
    {
        ReplaceDocument(sci, util::Join(lines, L"\n"), anchorLine, anchorCol, activeLine, activeCol);
    }

    static void ReplaceSpan(HWND sci, const DocState& state, Pos start, Pos end,
        const std::wstring& replacement, bool selectReplacement)
    {
        size_t startOffset = OffsetOf(state.lines, start);
        size_t endOffset = OffsetOf(state.lines, end);
        if (startOffset > state.text.size()) startOffset = state.text.size();
        if (endOffset > state.text.size()) endOffset = state.text.size();
        if (endOffset < startOffset) std::swap(startOffset, endOffset);
        std::wstring text = textfile::NormalizeToLf(replacement);
        std::wstring updated = state.text.substr(0, startOffset) + text + state.text.substr(endOffset);
        std::vector<std::wstring> newLines = SplitLines(updated);
        if (selectReplacement)
        {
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
            ReplaceWithLines(sci, newLines, start.line, start.col, endLine, endCol);
        }
        else
        {
            ReplaceWithLines(sci, newLines, start.line, start.col, start.line, start.col);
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

    static void ApplyRangeEdit(HWND sci, const DocState& s, const std::vector<std::wstring>& newLines)
    {
        uint32_t anchorLine = (uint32_t)std::clamp((int)s.startLine, 0, (int)newLines.size() - 1);
        uint32_t activeLine = (uint32_t)std::clamp((int)s.endLine, 0, (int)newLines.size() - 1);
        uint32_t anchorCol = (uint32_t)std::min<size_t>(s.startCol, newLines[anchorLine].size());
        uint32_t activeCol = (uint32_t)std::min<size_t>(s.endCol, newLines[activeLine].size());
        ReplaceWithLines(sci, newLines, anchorLine, anchorCol, activeLine, activeCol);
    }

    void DuplicateLine(HWND sci)
    {
        DocState s = GetState(sci);
        auto [first, last] = SelectedLineRange(s);
        std::vector<std::wstring> lines = s.lines;
        std::vector<std::wstring> copy(lines.begin() + first, lines.begin() + last + 1);
        lines.insert(lines.begin() + last + 1, copy.begin(), copy.end());
        int newCaretLine = last + 1;
        ReplaceWithLines(sci, lines, (uint32_t)newCaretLine, s.CaretCol(), (uint32_t)newCaretLine, s.CaretCol());
    }

    void DeleteLine(HWND sci)
    {
        DocState s = GetState(sci);
        if (s.lines.size() <= 1)
        {
            ReplaceDocument(sci, L"", 0, 0, 0, 0);
            return;
        }
        auto [first, last] = SelectedLineRange(s);
        std::vector<std::wstring> lines = s.lines;
        lines.erase(lines.begin() + first, lines.begin() + last + 1);
        if (lines.empty()) lines.push_back(L"");
        int newLine = std::min(first, (int)lines.size() - 1);
        ReplaceWithLines(sci, lines, (uint32_t)newLine, 0, (uint32_t)newLine, 0);
    }

    void MoveLine(HWND sci, int delta)
    {
        DocState s = GetState(sci);
        auto [first, last] = SelectedLineRange(s);
        if (delta < 0 && first == 0) return;
        if (delta > 0 && last >= (int)s.lines.size() - 1) return;
        std::vector<std::wstring> lines = s.lines;
        std::vector<std::wstring> block(lines.begin() + first, lines.begin() + last + 1);
        lines.erase(lines.begin() + first, lines.begin() + last + 1);
        int insertAt = delta > 0 ? first + 1 : first - 1;
        lines.insert(lines.begin() + insertAt, block.begin(), block.end());
        if (s.hasSelection)
        {
            int anchorLine = (int)s.startLine + delta;
            int activeLine = (int)s.endLine + delta;
            ReplaceWithLines(sci, lines,
                (uint32_t)std::clamp(anchorLine, 0, (int)lines.size() - 1), s.startCol,
                (uint32_t)std::clamp(activeLine, 0, (int)lines.size() - 1), s.endCol);
        }
        else
        {
            int newCaret = first + delta;
            ReplaceWithLines(sci, lines, (uint32_t)newCaret, s.CaretCol(), (uint32_t)newCaret, s.CaretCol());
        }
    }

    void TrimTrailingBlanks(HWND sci)
    {
        DocState s = GetState(sci);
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
        ApplyRangeEdit(sci, s, lines);
    }

    void RemoveBlankLines(HWND sci)
    {
        DocState s = GetState(sci);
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
        ReplaceWithLines(sci, kept, (uint32_t)newLine, 0, (uint32_t)newLine, 0);
    }

    void MergeBlankLines(HWND sci)
    {
        DocState s = GetState(sci);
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
        ReplaceWithLines(sci, result, (uint32_t)newLine, 0, (uint32_t)newLine, 0);
    }

    void SortLines(HWND sci, bool descending, bool ignoreCase)
    {
        DocState s = GetState(sci);
        auto [first, last] = DocumentOrSelectionLines(s);
        if (last <= first) return;
        std::vector<std::wstring> lines = s.lines;
        std::vector<std::wstring> slice(lines.begin() + first, lines.begin() + last + 1);
        auto cmp = [ignoreCase](const std::wstring& a, const std::wstring& b) {
            return ignoreCase ? (_wcsicmp(a.c_str(), b.c_str()) < 0) : (a < b);
        };
        std::stable_sort(slice.begin(), slice.end(), cmp);
        if (descending) std::reverse(slice.begin(), slice.end());
        bool same = true;
        for (size_t i = 0; i < slice.size(); ++i)
        {
            if (lines[first + (int)i] != slice[i]) { same = false; break; }
        }
        if (same) return;
        for (size_t i = 0; i < slice.size(); ++i) lines[first + (int)i] = slice[i];
        ApplyRangeEdit(sci, s, lines);
    }

    void JoinLines(HWND sci)
    {
        DocState s = GetState(sci);
        auto [first, last] = SelectedLineRange(s);
        if (last >= (int)s.lines.size() - 1) return;
        std::vector<std::wstring> lines = s.lines;
        int caret = (int)lines[first].size() + (first == (int)s.endLine ? (int)s.endCol : 0);
        std::wstring joined;
        for (int i = first; i <= last + 1 && i < (int)lines.size(); ++i) joined += lines[i];
        lines.erase(lines.begin() + first, lines.begin() + std::min((int)lines.size(), last + 2));
        lines.insert(lines.begin() + first, joined);
        int lineLen = (int)joined.size();
        int caretPos = std::min(caret, lineLen);
        ReplaceWithLines(sci, lines, (uint32_t)first, (uint32_t)caretPos, (uint32_t)first, (uint32_t)caretPos);
    }

    void TransposeLines(HWND sci)
    {
        DocState s = GetState(sci);
        auto [first, last] = SelectedLineRange(s);
        if (first <= 0) return;
        std::vector<std::wstring> lines = s.lines;
        std::wstring above = lines[first - 1];
        std::vector<std::wstring> block(lines.begin() + first, lines.begin() + last + 1);
        lines.erase(lines.begin() + (first - 1), lines.begin() + last + 1);
        lines.insert(lines.begin() + (first - 1), block.begin(), block.end());
        lines.insert(lines.begin() + (first - 1 + (int)block.size()), above);
        if (s.hasSelection)
        {
            ReplaceWithLines(sci, lines, (uint32_t)(s.startLine - 1), s.startCol, (uint32_t)(s.endLine - 1), s.endCol);
        }
        else
        {
            ReplaceWithLines(sci, lines, s.startLine - 1, s.startCol, s.startLine - 1, s.startCol);
        }
    }

    static std::wstring MapCase(const std::wstring& s, DWORD flags)
    {
        if (s.empty()) return s;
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

    void ConvertCase(HWND sci, CaseStyle style)
    {
        DocState s = GetState(sci);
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
            ReplaceSpan(sci, s, { s.startLine, s.startCol }, { s.endLine, s.endCol }, converted, true);
            return;
        }
        int line = (int)s.startLine;
        if (line < 0 || line >= (int)s.lines.size()) return;
        const std::wstring& source = s.lines[line];
        std::wstring result = Transform(source, style);
        if (result == source) return;
        std::vector<std::wstring> lines = s.lines;
        lines[line] = result;
        uint32_t col = (uint32_t)std::min<size_t>(s.CaretCol(), result.size());
        ReplaceWithLines(sci, lines, (uint32_t)line, col, (uint32_t)line, col);
    }

    void InsertAtCaret(HWND sci, const std::wstring& textLf)
    {
        if (sci == nullptr) return;
        Bind(sci);
        std::wstring inserted = textfile::NormalizeToLf(textLf);
        std::string utf8 = util::WideToUtf8(inserted);
        SciCall_ReplaceSel(utf8.c_str());
        SciCall_ScrollCaret();
    }

    void InsertDateTime(HWND sci, DateTimeKind kind)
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
        InsertAtCaret(sci, text);
    }

    void GoToLine(HWND sci, int line1Based, int col1Based)
    {
        if (sci == nullptr) return;
        Bind(sci);
        int lineCount = (int)SciCall_GetLineCount();
        if (lineCount <= 0) return;
        int line = std::clamp(line1Based - 1, 0, lineCount - 1);
        std::wstring lineText = GetLine(sci, (uint32_t)line);
        int col = std::clamp(col1Based - 1, 0, (int)lineText.size());
        std::string prefix = util::WideToUtf8(lineText.substr(0, (size_t)col));
        Sci_Position pos = SciCall_PositionFromLine((Sci_Line)line) + (Sci_Position)prefix.size();
        SciCall_SetSel(pos, pos);
        SciCall_ScrollCaret();
    }

    void SelectAll(HWND sci)
    {
        if (sci == nullptr) return;
        Bind(sci);
        SciCall_SelectAll();
    }
}
