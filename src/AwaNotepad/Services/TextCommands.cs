using System;
using System.Collections.Generic;
using System.Globalization;
using System.Linq;
using System.Text;
using Monac.Interop;

namespace AwaNotepad.Services;

/// <summary>
/// Notepad4-style text transformations implemented on top of monac's document API.
/// Commands operate on the current selection when one exists and otherwise on the
/// current line (or the whole document for document-level cleanup commands).
/// </summary>
public static class TextCommands
{
    private readonly record struct DocState(string Text, List<string> Lines, MonacSelection Selection, uint StartLine, uint StartCol, uint EndLine, uint EndCol, bool HasSelection)
    {
        public uint CaretLine => Selection.Active.Line;
        public uint CaretCol => Selection.Active.Col;
    }

    public static MonacPos PrimaryCaret(MonacEditor editor)
    {
        MonacSelection[] selections = editor.GetSelections();
        if (selections.Length == 0)
        {
            return new MonacPos(0, 0);
        }
        return selections[0].Active;
    }

    private static DocState GetState(MonacEditor editor)
    {
        string text = TextFileService.NormalizeToLf(editor.GetText());
        List<string> lines = SplitLines(text);
        MonacSelection[] selections = editor.GetSelections();
        MonacSelection primary = selections.Length > 0
            ? selections[0]
            : new MonacSelection { Anchor = new MonacPos(0, 0), Active = new MonacPos(0, 0) };

        MonacPos a = ClampPos(primary.Anchor, lines);
        MonacPos b = ClampPos(primary.Active, lines);
        MonacPos start = Compare(a, b) <= 0 ? a : b;
        MonacPos end = Compare(a, b) <= 0 ? b : a;
        bool hasSelection = start.Line != end.Line || start.Col != end.Col;
        primary = new MonacSelection { Anchor = start, Active = end };
        return new DocState(text, lines, primary, start.Line, start.Col, end.Line, end.Col, hasSelection);
    }

    private static MonacPos ClampPos(MonacPos pos, List<string> lines)
    {
        int line = Math.Clamp((int)pos.Line, 0, Math.Max(0, lines.Count - 1));
        int col = Math.Clamp((int)pos.Col, 0, lines[line].Length);
        return new MonacPos((uint)line, (uint)col);
    }

    private static int Compare(MonacPos a, MonacPos b)
    {
        if (a.Line != b.Line) return a.Line < b.Line ? -1 : 1;
        if (a.Col != b.Col) return a.Col < b.Col ? -1 : 1;
        return 0;
    }

    private static List<string> SplitLines(string text) => new(text.Split('\n'));

    private static uint OldLineCount(MonacEditor editor, out uint lastLen)
    {
        int count = editor.LineCount;
        if (count <= 0)
        {
            lastLen = 0;
            return 1;
        }
        uint last = (uint)(count - 1);
        lastLen = (uint)editor.GetLine(last).Length;
        return (uint)count;
    }

    private static void ReplaceDocument(
        MonacEditor editor,
        string newTextLf,
        uint selAnchorLine,
        uint selAnchorCol,
        uint selActiveLine,
        uint selActiveCol,
        uint oldLineCount,
        uint oldLastLen)
    {
        var oldRange = new MonacRange(new MonacPos(0, 0), new MonacPos(oldLineCount > 0 ? oldLineCount - 1 : 0, oldLastLen));
        editor.ApplyEdits(new[] { (oldRange, newTextLf) });

        List<string> newLines = SplitLines(newTextLf);
        MonacPos anchor = ClampPos(new MonacPos(selAnchorLine, selAnchorCol), newLines);
        MonacPos active = ClampPos(new MonacPos(selActiveLine, selActiveCol), newLines);
        editor.SetSelections(new[] { new MonacSelection { Anchor = anchor, Active = active } });
    }

    private static void ReplaceWithLines(MonacEditor editor, List<string> lines, uint anchorLine, uint anchorCol, uint activeLine, uint activeCol, uint oldLineCount, uint oldLastLen)
    {
        ReplaceDocument(editor, string.Join("\n", lines), anchorLine, anchorCol, activeLine, activeCol, oldLineCount, oldLastLen);
    }

    /// <summary>Replaces only the characters in [start,end) of the original text and restores a selection around the replacement.</summary>
    private static void ReplaceSpan(
        MonacEditor editor,
        DocState state,
        MonacPos start,
        MonacPos end,
        string replacement,
        bool selectReplacement)
    {
        int startOffset = OffsetOf(state.Lines, start);
        int endOffset = OffsetOf(state.Lines, end);
        string updated = state.Text[..startOffset] + replacement + state.Text[endOffset..];
        uint oldLineCount = (uint)state.Lines.Count;
        uint oldLastLen = (uint)state.Lines[^1].Length;

        List<string> newLines = SplitLines(updated);
        if (selectReplacement)
        {
            // Compute the end position of replacement text.
            int newlines = 0;
            int lastNl = -1;
            for (int i = 0; i < replacement.Length; i++)
            {
                if (replacement[i] == '\n')
                {
                    newlines++;
                    lastNl = i;
                }
            }
            uint endLine = newlines == 0 ? start.Line : start.Line + (uint)newlines;
            uint endCol = newlines == 0 ? start.Col + (uint)replacement.Length : (uint)(replacement.Length - lastNl - 1);
            ReplaceWithLines(editor, newLines, start.Line, start.Col, endLine, endCol, oldLineCount, oldLastLen);
        }
        else
        {
            ReplaceWithLines(editor, newLines, start.Line, start.Col, start.Line, start.Col, oldLineCount, oldLastLen);
        }
    }

    private static int OffsetOf(List<string> lines, MonacPos pos)
    {
        int offset = 0;
        for (int i = 0; i < pos.Line && i < lines.Count; i++)
        {
            offset += lines[i].Length + 1;
        }
        if (pos.Line < lines.Count)
        {
            offset += Math.Min((int)pos.Col, lines[(int)pos.Line].Length);
        }
        return offset;
    }

    /// <summary>Line range touched by the selection (or the caret line).</summary>
    private static (int First, int Last) SelectedLineRange(DocState state)
    {
        int first = (int)state.StartLine;
        int last = (int)state.EndLine;
        // A selection ending at column 0 of the next line does not include that line.
        if (state.HasSelection && state.EndCol == 0 && last > first)
        {
            last--;
        }
        first = Math.Clamp(first, 0, state.Lines.Count - 1);
        last = Math.Clamp(last, first, state.Lines.Count - 1);
        return (first, last);
    }

    private static (int First, int Last) DocumentOrSelectionLines(DocState state)
    {
        return state.HasSelection ? SelectedLineRange(state) : (0, state.Lines.Count - 1);
    }

    public static void DuplicateLine(MonacEditor editor)
    {
        DocState s = GetState(editor);
        (int first, int last) = SelectedLineRange(s);
        var lines = new List<string>(s.Lines);
        var copy = lines.GetRange(first, last - first + 1);
        lines.InsertRange(last + 1, copy);
        int newCaretLine = last + 1;
        uint oldCount = OldLineCount(editor, out uint oldLast);
        ReplaceWithLines(editor, lines, (uint)newCaretLine, s.CaretCol, (uint)newCaretLine, s.CaretCol, oldCount, oldLast);
    }

    public static void DeleteLine(MonacEditor editor)
    {
        DocState s = GetState(editor);
        if (s.Lines.Count <= 1)
        {
            uint oldCount = OldLineCount(editor, out uint oldLast);
            ReplaceDocument(editor, string.Empty, 0, 0, 0, 0, oldCount, oldLast);
            return;
        }
        (int first, int last) = SelectedLineRange(s);
        var lines = new List<string>(s.Lines);
        lines.RemoveRange(first, last - first + 1);
        if (lines.Count == 0)
        {
            lines.Add(string.Empty);
        }
        int newLine = Math.Min(first, lines.Count - 1);
        uint oldLineCount = OldLineCount(editor, out uint oldLastLen);
        ReplaceWithLines(editor, lines, (uint)newLine, 0, (uint)newLine, 0, oldLineCount, oldLastLen);
    }

    public static void MoveLine(MonacEditor editor, int delta)
    {
        DocState s = GetState(editor);
        (int first, int last) = SelectedLineRange(s);
        int target = first + delta;
        if (delta < 0 && first == 0) return;
        if (delta > 0 && last >= s.Lines.Count - 1) return;
        var lines = new List<string>(s.Lines);
        List<string> block = lines.GetRange(first, last - first + 1);
        lines.RemoveRange(first, last - first + 1);
        int insertAt = delta > 0 ? first + 1 : first - 1;
        lines.InsertRange(insertAt, block);
        int newFirst = insertAt;
        int newLast = insertAt + block.Count - 1;
        uint oldLineCount = OldLineCount(editor, out uint oldLastLen);
        if (s.HasSelection)
        {
            int anchorLine = (int)s.StartLine + delta;
            int activeLine = (int)s.EndLine + delta;
            ReplaceWithLines(editor, lines,
                (uint)Math.Clamp(anchorLine, 0, lines.Count - 1), s.StartCol,
                (uint)Math.Clamp(activeLine, 0, lines.Count - 1), s.EndCol,
                oldLineCount, oldLastLen);
        }
        else
        {
            int newCaret = first + delta;
            ReplaceWithLines(editor, lines, (uint)newCaret, s.CaretCol, (uint)newCaret, s.CaretCol, oldLineCount, oldLastLen);
        }
        _ = newFirst;
        _ = newLast;
    }

    public static void TrimTrailingBlanks(MonacEditor editor)
    {
        DocState s = GetState(editor);
        (int first, int last) = DocumentOrSelectionLines(s);
        var lines = new List<string>(s.Lines);
        bool changed = false;
        for (int i = first; i <= last; i++)
        {
            string original = lines[i];
            string trimmed = original.TrimEnd(' ', '\t');
            if (trimmed.Length != original.Length)
            {
                lines[i] = trimmed;
                changed = true;
            }
        }
        if (!changed) return;
        ApplyRangeEdit(editor, s, lines, first, last);
    }

    public static void RemoveBlankLines(MonacEditor editor)
    {
        DocState s = GetState(editor);
        (int first, int last) = DocumentOrSelectionLines(s);
        var lines = new List<string>(s.Lines);
        var kept = new List<string>();
        for (int i = 0; i < first; i++) kept.Add(lines[i]);
        for (int i = first; i <= last; i++)
        {
            if (lines[i].Trim().Length > 0) kept.Add(lines[i]);
        }
        for (int i = last + 1; i < lines.Count; i++) kept.Add(lines[i]);
        if (kept.Count == lines.Count) return;
        if (kept.Count == 0) kept.Add(string.Empty);
        int newLine = Math.Clamp(first, 0, kept.Count - 1);
        uint oldLineCount = OldLineCount(editor, out uint oldLastLen);
        ReplaceWithLines(editor, kept, (uint)newLine, 0, (uint)newLine, 0, oldLineCount, oldLastLen);
    }

    public static void MergeBlankLines(MonacEditor editor)
    {
        DocState s = GetState(editor);
        (int first, int last) = DocumentOrSelectionLines(s);
        var lines = new List<string>(s.Lines);
        var result = new List<string>(lines.Count);
        bool changed = false;
        for (int i = 0; i < lines.Count; i++)
        {
            bool inRange = i >= first && i <= last;
            bool blank = lines[i].Trim().Length == 0;
            if (inRange && blank && result.Count > 0 && result[^1].Trim().Length == 0)
            {
                changed = true;
                continue;
            }
            result.Add(lines[i]);
        }
        if (!changed) return;
        if (result.Count == 0) result.Add(string.Empty);
        int newLine = Math.Clamp(first, 0, result.Count - 1);
        uint oldLineCount = OldLineCount(editor, out uint oldLastLen);
        ReplaceWithLines(editor, result, (uint)newLine, 0, (uint)newLine, 0, oldLineCount, oldLastLen);
    }

    public static void SortLines(MonacEditor editor, bool descending, bool ignoreCase)
    {
        DocState s = GetState(editor);
        (int first, int last) = DocumentOrSelectionLines(s);
        if (last <= first) return;
        var lines = new List<string>(s.Lines);
        StringComparer comparer = ignoreCase ? StringComparer.OrdinalIgnoreCase : StringComparer.Ordinal;
        List<string> slice = lines.GetRange(first, last - first + 1);
        List<string> ordered = descending ? slice.OrderByDescending(l => l, comparer).ToList() : slice.OrderBy(l => l, comparer).ToList();
        if (ordered.SequenceEqual(slice, StringComparer.Ordinal)) return;
        for (int i = 0; i < ordered.Count; i++)
        {
            lines[first + i] = ordered[i];
        }
        ApplyRangeEdit(editor, s, lines, first, last);
    }

    private static void ApplyRangeEdit(MonacEditor editor, DocState s, List<string> newLines, int first, int last)
    {
        // Preserve the caret/selection inside the edited range, clamping columns safely.
        uint anchorLine = (uint)Math.Clamp((int)s.StartLine, 0, newLines.Count - 1);
        uint activeLine = (uint)Math.Clamp((int)s.EndLine, 0, newLines.Count - 1);
        uint anchorCol = Math.Min(s.StartCol, (uint)newLines[(int)anchorLine].Length);
        uint activeCol = Math.Min(s.EndCol, (uint)newLines[(int)activeLine].Length);
        uint oldLineCount = (uint)s.Lines.Count;
        uint oldLastLen = (uint)s.Lines[^1].Length;
        ReplaceWithLines(editor, newLines, anchorLine, anchorCol, activeLine, activeCol, oldLineCount, oldLastLen);
        _ = first;
        _ = last;
    }

    public static void JoinLines(MonacEditor editor)
    {
        DocState s = GetState(editor);
        (int first, int last) = SelectedLineRange(s);
        if (last >= s.Lines.Count - 1)
        {
            return;
        }
        var lines = new List<string>(s.Lines);
        int caret = lines[first].Length + (first == (int)s.EndLine ? (int)s.EndCol : 0);
        StringBuilder joined = new();
        for (int i = first; i <= last + 1; i++)
        {
            joined.Append(lines[i]);
        }
        lines.RemoveRange(first, last - first + 2);
        lines.Insert(first, joined.ToString());
        int lineLen = joined.Length;
        uint oldLineCount = OldLineCount(editor, out uint oldLastLen);
        ReplaceWithLines(editor, lines, (uint)first, (uint)Math.Min(caret, lineLen), (uint)first, (uint)Math.Min(caret, lineLen), oldLineCount, oldLastLen);
    }

    public static void TransposeLines(MonacEditor editor)
    {
        DocState s = GetState(editor);
        (int first, int last) = SelectedLineRange(s);
        if (first <= 0) return;
        var lines = new List<string>(s.Lines);
        // Swap the selected block with the single line above it.
        string above = lines[first - 1];
        List<string> block = lines.GetRange(first, last - first + 1);
        lines.RemoveRange(first - 1, last - first + 2);
        lines.InsertRange(first - 1, block);
        lines.Insert(first - 1 + block.Count, above);
        uint oldLineCount = OldLineCount(editor, out uint oldLastLen);
        if (s.HasSelection)
        {
            ReplaceWithLines(editor, lines,
                (uint)(s.StartLine - 1), s.StartCol,
                (uint)(s.EndLine - 1), s.EndCol,
                oldLineCount, oldLastLen);
        }
        else
        {
            ReplaceWithLines(editor, lines, s.StartLine - 1, s.StartCol, s.StartLine - 1, s.StartCol, oldLineCount, oldLastLen);
        }
    }

    public static void ConvertCase(MonacEditor editor, CaseStyle style)
    {
        DocState s = GetState(editor);
        if (s.HasSelection)
        {
            int startOffset = OffsetOf(s.Lines, new MonacPos(s.StartLine, s.StartCol));
            int endOffset = OffsetOf(s.Lines, new MonacPos(s.EndLine, s.EndCol));
            string selected = s.Text[startOffset..endOffset];
            string converted = Transform(selected, style);
            if (converted == selected) return;
            ReplaceSpan(editor, s, new MonacPos(s.StartLine, s.StartCol), new MonacPos(s.EndLine, s.EndCol), converted, selectReplacement: true);
            return;
        }

        int line = (int)s.StartLine;
        string source = s.Lines[line];
        string result = Transform(source, style);
        if (result == source) return;
        var lines = new List<string>(s.Lines);
        lines[line] = result;
        uint oldLineCount = OldLineCount(editor, out uint oldLastLen);
        uint col = (uint)Math.Min(s.CaretCol, result.Length);
        ReplaceWithLines(editor, lines, (uint)line, col, (uint)line, col, oldLineCount, oldLastLen);
    }

    private static string Transform(string s, CaseStyle style) => style switch
    {
        CaseStyle.Upper => s.ToUpperInvariant(),
        CaseStyle.Lower => s.ToLowerInvariant(),
        CaseStyle.Title => CultureInfo.InvariantCulture.TextInfo.ToTitleCase(s.ToLowerInvariant()),
        CaseStyle.Sentence => SentenceCase(s),
        CaseStyle.Invert => InvertCase(s),
        _ => s,
    };

    private static string SentenceCase(string s)
    {
        if (s.Length == 0) return s;
        var sb = new StringBuilder(s.Length);
        bool startOfSentence = true;
        foreach (char c in s.ToLowerInvariant())
        {
            if (startOfSentence && char.IsLetter(c))
            {
                sb.Append(char.ToUpperInvariant(c));
                startOfSentence = false;
            }
            else
            {
                sb.Append(c);
                startOfSentence = c == '.' || c == '!' || c == '?' || c == '\n';
            }
        }
        return sb.ToString();
    }

    private static string InvertCase(string s)
    {
        var sb = new StringBuilder(s.Length);
        foreach (char c in s)
        {
            if (char.IsUpper(c)) sb.Append(char.ToLowerInvariant(c));
            else if (char.IsLower(c)) sb.Append(char.ToUpperInvariant(c));
            else sb.Append(c);
        }
        return sb.ToString();
    }

    public static void InsertAtCaret(MonacEditor editor, string textLf)
    {
        DocState s = GetState(editor);
        string inserted = textLf.Replace("\r\n", "\n").Replace('\r', '\n');
        if (s.HasSelection)
        {
            ReplaceSpan(editor, s, new MonacPos(s.StartLine, s.StartCol), new MonacPos(s.EndLine, s.EndCol), inserted, selectReplacement: false);
            return;
        }
        ReplaceSpan(editor, s, new MonacPos(s.StartLine, s.StartCol), new MonacPos(s.StartLine, s.StartCol), inserted, selectReplacement: false);
        // Place the caret after the inserted text.
        int newlines = inserted.Count(c => c == '\n');
        int lastNl = inserted.LastIndexOf('\n');
        uint endLine = s.StartLine + (uint)newlines;
        uint endCol = newlines == 0 ? s.StartCol + (uint)inserted.Length : (uint)(inserted.Length - lastNl - 1);
        editor.SetSelections(new[]
        {
            new MonacSelection { Anchor = new MonacPos(endLine, endCol), Active = new MonacPos(endLine, endCol) },
        });
    }

    public static void InsertDateTime(MonacEditor editor, DateTimeKind kind)
    {
        DateTime now = kind == DateTimeKind.UtcDateTime ? DateTime.UtcNow : DateTime.Now;
        string text = kind switch
        {
            DateTimeKind.ShortDate => now.ToString("yyyy-MM-dd", CultureInfo.InvariantCulture),
            DateTimeKind.LongDate => now.ToString("yyyy-MM-dd HH:mm:ss", CultureInfo.InvariantCulture),
            DateTimeKind.UnixTimestamp => new DateTimeOffset(now).ToUnixTimeSeconds().ToString(CultureInfo.InvariantCulture),
            _ => now.ToString("yyyy-MM-dd HH:mm:ss", CultureInfo.InvariantCulture),
        };
        InsertAtCaret(editor, text);
    }

    public static void GoToLine(MonacEditor editor, int line1Based, int col1Based)
    {
        int lineCount = editor.LineCount;
        if (lineCount <= 0) return;
        int line = Math.Clamp(line1Based - 1, 0, lineCount - 1);
        string lineText = editor.GetLine((uint)line);
        int col = Math.Clamp(col1Based - 1, 0, lineText.Length);
        var pos = new MonacPos((uint)line, (uint)col);
        editor.SetSelections(new[] { new MonacSelection { Anchor = pos, Active = pos } });
    }

    public enum CaseStyle
    {
        Upper,
        Lower,
        Title,
        Sentence,
        Invert,
    }

    public enum DateTimeKind
    {
        ShortDate,
        LongDate,
        UtcDateTime,
        UnixTimestamp,
    }
}
