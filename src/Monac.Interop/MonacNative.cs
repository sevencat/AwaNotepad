using System;
using System.Runtime.InteropServices;

namespace Monac.Interop;

/// <summary>Raw P/Invoke declarations for monac.dll (pure C17 editor API).</summary>
internal static unsafe partial class MonacNative
{
    private const string Dll = "monac";

    [LibraryImport(Dll, EntryPoint = "monac_create")]
    internal static partial nint Create(MonacOptions* opts);

    [LibraryImport(Dll, EntryPoint = "monac_destroy")]
    internal static partial void Destroy(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_set_options")]
    internal static partial void SetOptions(nint ed, MonacOptions* opts);

    [LibraryImport(Dll, EntryPoint = "monac_get_wrap_mode")]
    internal static partial MonacWrapMode GetWrapMode(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_set_wrap_mode")]
    internal static partial void SetWrapMode(nint ed, MonacWrapMode mode);

    [LibraryImport(Dll, EntryPoint = "monac_set_text")]
    internal static partial void SetText(nint ed, char* text, nuint len);

    [LibraryImport(Dll, EntryPoint = "monac_get_text")]
    internal static partial nuint GetText(nint ed, char* buf, nuint cap);

    [LibraryImport(Dll, EntryPoint = "monac_get_line")]
    internal static partial nuint GetLine(nint ed, uint line, char* buf, nuint cap);

    [LibraryImport(Dll, EntryPoint = "monac_get_line_count")]
    internal static partial nuint GetLineCount(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_get_version")]
    internal static partial ulong GetVersion(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_apply_edits")]
    internal static partial void ApplyEdits(nint ed, MonacTextEdit* edits, nuint count);

    [LibraryImport(Dll, EntryPoint = "monac_undo")]
    internal static partial void Undo(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_redo")]
    internal static partial void Redo(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_get_selections")]
    internal static partial nuint GetSelections(nint ed, MonacSelection* output, nuint cap);

    [LibraryImport(Dll, EntryPoint = "monac_set_selections")]
    internal static partial void SetSelections(nint ed, MonacSelection* selections, nuint count);

    [LibraryImport(Dll, EntryPoint = "monac_add_next_occurrence")]
    internal static partial byte AddNextOccurrence(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_insert_text_at_cursors")]
    internal static partial void InsertTextAtCursors(nint ed, char* text, nuint len);

    [LibraryImport(Dll, EntryPoint = "monac_fold_add")]
    internal static partial uint FoldAdd(nint ed, MonacRange range, char* placeholder, byte collapsed);

    [LibraryImport(Dll, EntryPoint = "monac_fold_set_collapsed")]
    internal static partial void FoldSetCollapsed(nint ed, uint foldId, byte collapsed);

    [LibraryImport(Dll, EntryPoint = "monac_fold_toggle_at")]
    internal static partial byte FoldToggleAt(nint ed, MonacPos pos);

    [LibraryImport(Dll, EntryPoint = "monac_fold_all")]
    internal static partial void FoldAll(nint ed, byte collapsed);

    [LibraryImport(Dll, EntryPoint = "monac_fold_clear")]
    internal static partial void FoldClear(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_fold_get_count")]
    internal static partial nuint FoldGetCount(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_fold_is_collapsed")]
    internal static partial byte FoldIsCollapsed(nint ed, uint foldId);

    [LibraryImport(Dll, EntryPoint = "monac_fold_refresh_from_lexer")]
    internal static partial nuint FoldRefreshFromLexer(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_inlay_set")]
    internal static partial void InlaySet(nint ed, uint ownerId, MonacInlay* items, nuint count);

    [LibraryImport(Dll, EntryPoint = "monac_get_view_line_count")]
    internal static partial nuint GetViewLineCount(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_get_view_line_text")]
    internal static partial nuint GetViewLineText(nint ed, uint viewLine, char* buf, nuint cap);

    [LibraryImport(Dll, EntryPoint = "monac_model_to_view")]
    internal static partial byte ModelToView(nint ed, MonacPos pos, MonacViewPos* output);

    [LibraryImport(Dll, EntryPoint = "monac_view_to_model")]
    internal static partial byte ViewToModel(nint ed, MonacViewPos viewPos, MonacPos* outputPos, uint* outputFoldId);

    [LibraryImport(Dll, EntryPoint = "monac_decorations_set")]
    internal static partial void DecorationsSet(nint ed, uint ownerId, MonacDecoration* items, nuint count);

    [LibraryImport(Dll, EntryPoint = "monac_decorations_count")]
    internal static partial nuint DecorationsCount(nint ed, uint ownerId);

    [LibraryImport(Dll, EntryPoint = "monac_get_decoration_hover_at")]
    internal static partial nuint GetDecorationHoverAt(nint ed, MonacPos pos, char* buf, nuint cap);

    [LibraryImport(Dll, EntryPoint = "monac_set_language")]
    internal static partial void SetLanguage(nint ed, char* langId);

    [LibraryImport(Dll, EntryPoint = "monac_set_custom_lexer")]
    internal static partial void SetCustomLexer(nint ed, MonacLexerVtable* vtable, nint userdata);

    [LibraryImport(Dll, EntryPoint = "monac_set_token_style")]
    internal static partial void SetTokenStyle(nint ed, uint styleId, MonacTokenStyle style);

    [LibraryImport(Dll, EntryPoint = "monac_set_semantic_tokens")]
    internal static partial void SetSemanticTokens(nint ed, MonacSemanticToken* tokens, nuint count);

    [LibraryImport(Dll, EntryPoint = "monac_get_line_token_count")]
    internal static partial nuint GetLineTokenCount(nint ed, uint line);

    [LibraryImport(Dll, EntryPoint = "monac_suggest_show")]
    internal static partial void SuggestShow(nint ed, MonacPos anchor, MonacCompletionItem* items, nuint count);

    [LibraryImport(Dll, EntryPoint = "monac_suggest_hide")]
    internal static partial void SuggestHide(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_suggest_is_visible")]
    internal static partial byte SuggestIsVisible(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_suggest_get_count")]
    internal static partial nuint SuggestGetCount(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_suggest_get_label")]
    internal static partial nuint SuggestGetLabel(nint ed, nuint index, char* buf, nuint cap);

    [LibraryImport(Dll, EntryPoint = "monac_suggest_accept")]
    internal static partial byte SuggestAccept(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_hover_show")]
    internal static partial void HoverShow(nint ed, MonacPos anchor, char* text);

    [LibraryImport(Dll, EntryPoint = "monac_hover_hide")]
    internal static partial void HoverHide(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_hover_is_visible")]
    internal static partial byte HoverIsVisible(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_hover_get_text")]
    internal static partial nuint HoverGetText(nint ed, char* buf, nuint cap);

    [LibraryImport(Dll, EntryPoint = "monac_find_bar_open")]
    internal static partial void FindBarOpen(nint ed, byte withReplace);

    [LibraryImport(Dll, EntryPoint = "monac_find_bar_close")]
    internal static partial void FindBarClose(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_find_bar_is_open")]
    internal static partial byte FindBarIsOpen(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_find_bar_set_query")]
    internal static partial void FindBarSetQuery(nint ed, char* query);

    [LibraryImport(Dll, EntryPoint = "monac_find_bar_get_match_count")]
    internal static partial nuint FindBarGetMatchCount(nint ed);

    [LibraryImport(Dll, EntryPoint = "monac_pos_to_client_rect")]
    internal static partial byte PosToClientRect(nint ed, MonacPos pos, MonacRectF* outRect);

    [LibraryImport(Dll, EntryPoint = "monac_client_point_to_pos")]
    internal static partial byte ClientPointToPos(nint ed, float x, float y, MonacPos* outPos, uint* outFoldId);

    [LibraryImport(Dll, EntryPoint = "monac_set_callbacks")]
    internal static partial void SetCallbacks(nint ed, MonacCallbacks* callbacks, nint userdata);

    [LibraryImport(Dll, EntryPoint = "monac_render_to_bgra")]
    internal static partial byte RenderToBgra(nint ed, uint width, uint height, void* pixels, uint stride);

    [LibraryImport(Dll, EntryPoint = "monac_get_frame_stats")]
    internal static partial void GetFrameStats(nint ed, MonacFrameStats* outStats);

    [LibraryImport(Dll, EntryPoint = "monac_win32_register_class")]
    internal static partial int Win32RegisterClass(nint hinst);

    [LibraryImport(Dll, EntryPoint = "monac_attach_hwnd")]
    internal static partial nint AttachHwnd(nint ed, nint parent, int x, int y, int w, int h);

    [LibraryImport(Dll, EntryPoint = "monac_resize")]
    internal static partial void Resize(nint ed, int w, int h);

    [LibraryImport(Dll, EntryPoint = "monac_get_hwnd")]
    internal static partial nint GetHwnd(nint ed);
}
