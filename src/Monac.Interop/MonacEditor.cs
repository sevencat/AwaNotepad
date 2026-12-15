using System;
using System.Collections.Generic;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;
using System.Text;

namespace Monac.Interop;

/// <summary>Managed description of monac_options_t, used for both create and live option updates.</summary>
public sealed class MonacEditorOptions
{
    public string? FontFamily { get; set; } = "Consolas";
    public float FontSize { get; set; } = 14f;
    public uint TabSize { get; set; } = 4;
    public bool InsertSpaces { get; set; } = true;
    public MonacWrapMode WrapMode { get; set; } = MonacWrapMode.Off;
    public MonacEolMode EolMode { get; set; } = MonacEolMode.Lf;
    public bool ShowLineNumbers { get; set; } = true;
    public bool ShowIndentGuides { get; set; } = true;
    public MonacTheme? Theme { get; set; }
}

/// <summary>Typed, safe owner of a native monac editor instance.</summary>
public sealed unsafe class MonacEditor : IDisposable
{
    private readonly MonacSafeHandle _handle;
    private GCHandle _selfHandle;
    private bool _disposed;

    public event Action<MonacEditor, ulong>? TextChanged;
    public event Action<MonacEditor, MonacPos>? CursorChanged;
    public event Action<MonacEditor, MonacPos>? HoverRequested;
    public event Action<MonacEditor, MonacPos, char>? CompletionRequested;
    public event Action<MonacEditor, uint, bool>? FoldToggled;

    private MonacEditor(nint handle)
    {
        _handle = new MonacSafeHandle(handle);
        _selfHandle = GCHandle.Alloc(this);
        InstallCallbacks();
    }

    public bool IsDisposed => _disposed;

    public nint NativeHandle
    {
        get
        {
            ThrowIfDisposed();
            return _handle.NativeHandle;
        }
    }

    public static MonacEditor Create(MonacEditorOptions? options = null)
    {
        options ??= new MonacEditorOptions();
        nint fontPtr = 0;
        MonacTheme themeCopy = default;
        char* fontWide = null;

        try
        {
            if (!string.IsNullOrEmpty(options.FontFamily))
            {
                fontWide = (char*)Marshal.StringToCoTaskMemUni(options.FontFamily);
                fontPtr = (nint)fontWide;
            }

            nint themePtr = 0;
            if (options.Theme is { } theme)
            {
                themeCopy = theme;
                themeCopy.StructSize = (uint)MonacTheme.NativeSize;
                themePtr = (nint)Unsafe.AsPointer(ref themeCopy);
            }

            var native = new MonacOptions
            {
                StructSize = (uint)MonacOptions.NativeSize,
                FontFamily = fontPtr,
                FontSize = options.FontSize,
                TabSize = options.TabSize,
                InsertSpaces = (byte)(options.InsertSpaces ? 1 : 0),
                WrapMode = options.WrapMode,
                EolMode = options.EolMode,
                ShowLineNumbers = (byte)(options.ShowLineNumbers ? 1 : 0),
                ShowIndentGuides = (byte)(options.ShowIndentGuides ? 1 : 0),
                Theme = themePtr,
            };

            nint ed = MonacNative.Create(&native);
            if (ed == IntPtr.Zero)
            {
                throw new InvalidOperationException("monac_create returned null.");
            }
            return new MonacEditor(ed);
        }
        finally
        {
            if (fontWide != null)
            {
                Marshal.FreeCoTaskMem((IntPtr)fontWide);
            }
        }
    }

    public void ApplyOptions(MonacEditorOptions options)
    {
        ThrowIfDisposed();
        nint fontPtr = 0;
        MonacTheme themeCopy = default;
        char* fontWide = null;

        try
        {
            if (!string.IsNullOrEmpty(options.FontFamily))
            {
                fontWide = (char*)Marshal.StringToCoTaskMemUni(options.FontFamily);
                fontPtr = (nint)fontWide;
            }

            nint themePtr = 0;
            if (options.Theme is { } theme)
            {
                themeCopy = theme;
                themeCopy.StructSize = (uint)MonacTheme.NativeSize;
                themePtr = (nint)Unsafe.AsPointer(ref themeCopy);
            }

            var native = new MonacOptions
            {
                StructSize = (uint)MonacOptions.NativeSize,
                FontFamily = fontPtr,
                FontSize = options.FontSize,
                TabSize = options.TabSize,
                InsertSpaces = (byte)(options.InsertSpaces ? 1 : 0),
                WrapMode = options.WrapMode,
                EolMode = options.EolMode,
                ShowLineNumbers = (byte)(options.ShowLineNumbers ? 1 : 0),
                ShowIndentGuides = (byte)(options.ShowIndentGuides ? 1 : 0),
                Theme = themePtr,
            };

            MonacNative.SetOptions(_handle.NativeHandle, &native);
        }
        finally
        {
            if (fontWide != null)
            {
                Marshal.FreeCoTaskMem((IntPtr)fontWide);
            }
        }
    }

    public MonacWrapMode WrapMode
    {
        get
        {
            ThrowIfDisposed();
            return MonacNative.GetWrapMode(_handle.NativeHandle);
        }
        set
        {
            ThrowIfDisposed();
            MonacNative.SetWrapMode(_handle.NativeHandle, value);
        }
    }

    public void SetText(string text)
    {
        ThrowIfDisposed();
        fixed (char* p = text)
        {
            MonacNative.SetText(_handle.NativeHandle, p, (nuint)text.Length);
        }
    }

    public string GetText()
    {
        ThrowIfDisposed();
        nint h = _handle.NativeHandle;
        nuint required = MonacNative.GetText(h, null, 0);
        if (required == 0)
        {
            return string.Empty;
        }

        nuint cap = required + 1;
        char[] buffer = new char[(int)cap];
        nuint written;
        fixed (char* p = buffer)
        {
            written = MonacNative.GetText(h, p, cap);
        }
        if (written > cap)
        {
            written = cap;
        }
        return new string(buffer, 0, (int)written);
    }

    public string GetLine(uint line)
    {
        ThrowIfDisposed();
        nint h = _handle.NativeHandle;
        nuint required = MonacNative.GetLine(h, line, null, 0);
        if (required == 0)
        {
            return string.Empty;
        }

        nuint cap = required + 1;
        char[] buffer = new char[(int)cap];
        nuint written;
        fixed (char* p = buffer)
        {
            written = MonacNative.GetLine(h, line, p, cap);
        }
        if (written > cap)
        {
            written = cap;
        }
        return new string(buffer, 0, (int)written);
    }

    public int LineCount
    {
        get
        {
            ThrowIfDisposed();
            return (int)MonacNative.GetLineCount(_handle.NativeHandle);
        }
    }

    public ulong Version
    {
        get
        {
            ThrowIfDisposed();
            return MonacNative.GetVersion(_handle.NativeHandle);
        }
    }

    public void Undo()
    {
        ThrowIfDisposed();
        MonacNative.Undo(_handle.NativeHandle);
    }

    public void Redo()
    {
        ThrowIfDisposed();
        MonacNative.Redo(_handle.NativeHandle);
    }

    public void ApplyEdits(IReadOnlyList<(MonacRange Range, string Text)> edits)
    {
        ThrowIfDisposed();
        if (edits.Count == 0)
        {
            return;
        }

        var allocations = new List<IntPtr>(edits.Count);
        try
        {
            var nativeEdits = new MonacTextEdit[edits.Count];
            for (int i = 0; i < edits.Count; i++)
            {
                var edit = edits[i];
                char* textPtr = null;
                if (!string.IsNullOrEmpty(edit.Text))
                {
                    IntPtr mem = Marshal.StringToCoTaskMemUni(edit.Text);
                    allocations.Add(mem);
                    textPtr = (char*)mem;
                }
                nativeEdits[i] = new MonacTextEdit
                {
                    Range = edit.Range,
                    Text = textPtr,
                    Len = (nuint)edit.Text.Length,
                };
            }

            fixed (MonacTextEdit* p = nativeEdits)
            {
                MonacNative.ApplyEdits(_handle.NativeHandle, p, (nuint)nativeEdits.Length);
            }
        }
        finally
        {
            foreach (IntPtr mem in allocations)
            {
                Marshal.FreeCoTaskMem(mem);
            }
        }
    }

    public MonacSelection[] GetSelections()
    {
        ThrowIfDisposed();
        nint h = _handle.NativeHandle;
        nuint count = MonacNative.GetSelections(h, null, 0);
        if (count == 0)
        {
            return Array.Empty<MonacSelection>();
        }

        var result = new MonacSelection[count];
        fixed (MonacSelection* p = result)
        {
            nuint actual = MonacNative.GetSelections(h, p, count);
            if (actual < count)
            {
                Array.Resize(ref result, (int)actual);
            }
        }
        return result;
    }

    public void SetSelections(ReadOnlySpan<MonacSelection> selections)
    {
        ThrowIfDisposed();
        fixed (MonacSelection* p = selections)
        {
            MonacNative.SetSelections(_handle.NativeHandle, p, (nuint)selections.Length);
        }
    }

    public bool AddNextOccurrence()
    {
        ThrowIfDisposed();
        return MonacNative.AddNextOccurrence(_handle.NativeHandle) != 0;
    }

    public void InsertTextAtCursors(string text)
    {
        ThrowIfDisposed();
        fixed (char* p = text)
        {
            MonacNative.InsertTextAtCursors(_handle.NativeHandle, p, (nuint)text.Length);
        }
    }

    public uint FoldAdd(MonacRange range, string? placeholder, bool collapsed)
    {
        ThrowIfDisposed();
        char* holder = null;
        try
        {
            if (!string.IsNullOrEmpty(placeholder))
            {
                holder = (char*)Marshal.StringToCoTaskMemUni(placeholder);
            }
            return MonacNative.FoldAdd(_handle.NativeHandle, range, holder, (byte)(collapsed ? 1 : 0));
        }
        finally
        {
            if (holder != null)
            {
                Marshal.FreeCoTaskMem((IntPtr)holder);
            }
        }
    }

    public void FoldSetCollapsed(uint foldId, bool collapsed)
    {
        ThrowIfDisposed();
        MonacNative.FoldSetCollapsed(_handle.NativeHandle, foldId, (byte)(collapsed ? 1 : 0));
    }

    public bool FoldToggleAt(MonacPos pos)
    {
        ThrowIfDisposed();
        return MonacNative.FoldToggleAt(_handle.NativeHandle, pos) != 0;
    }

    public void FoldAll(bool collapsed)
    {
        ThrowIfDisposed();
        MonacNative.FoldAll(_handle.NativeHandle, (byte)(collapsed ? 1 : 0));
    }

    public void FoldClear()
    {
        ThrowIfDisposed();
        MonacNative.FoldClear(_handle.NativeHandle);
    }

    public int FoldCount
    {
        get
        {
            ThrowIfDisposed();
            return (int)MonacNative.FoldGetCount(_handle.NativeHandle);
        }
    }

    public bool FoldIsCollapsed(uint foldId)
    {
        ThrowIfDisposed();
        return MonacNative.FoldIsCollapsed(_handle.NativeHandle, foldId) != 0;
    }

    public int FoldRefreshFromLexer()
    {
        ThrowIfDisposed();
        return (int)MonacNative.FoldRefreshFromLexer(_handle.NativeHandle);
    }

    public int ViewLineCount
    {
        get
        {
            ThrowIfDisposed();
            return (int)MonacNative.GetViewLineCount(_handle.NativeHandle);
        }
    }

    public string GetViewLineText(uint viewLine)
    {
        ThrowIfDisposed();
        nint h = _handle.NativeHandle;
        nuint required = MonacNative.GetViewLineText(h, viewLine, null, 0);
        if (required == 0)
        {
            return string.Empty;
        }
        nuint cap = required + 1;
        char[] buffer = new char[(int)cap];
        nuint written;
        fixed (char* p = buffer)
        {
            written = MonacNative.GetViewLineText(h, viewLine, p, cap);
        }
        return new string(buffer, 0, (int)Math.Min(written, cap));
    }

    public bool ModelToView(MonacPos pos, out MonacViewPos viewPos)
    {
        ThrowIfDisposed();
        MonacViewPos tmp;
        bool ok = MonacNative.ModelToView(_handle.NativeHandle, pos, &tmp) != 0;
        viewPos = tmp;
        return ok;
    }

    public bool ViewToModel(MonacViewPos viewPos, out MonacPos pos, out uint foldId)
    {
        ThrowIfDisposed();
        MonacPos posTmp;
        uint foldTmp = 0;
        bool ok = MonacNative.ViewToModel(_handle.NativeHandle, viewPos, &posTmp, &foldTmp) != 0;
        pos = posTmp;
        foldId = foldTmp;
        return ok;
    }

    public void SetLanguage(string? languageId)
    {
        ThrowIfDisposed();
        if (string.IsNullOrEmpty(languageId))
        {
            MonacNative.SetLanguage(_handle.NativeHandle, null);
            return;
        }
        fixed (char* p = languageId)
        {
            MonacNative.SetLanguage(_handle.NativeHandle, p);
        }
    }

    public void SetCustomLexer(MonacLexerVtable vtable, nint userdata)
    {
        ThrowIfDisposed();
        vtable.StructSize = (uint)MonacLexerVtable.NativeSize;
        MonacNative.SetCustomLexer(_handle.NativeHandle, &vtable, userdata);
    }

    public void SetTokenStyle(uint styleId, MonacTokenStyle style)
    {
        ThrowIfDisposed();
        MonacNative.SetTokenStyle(_handle.NativeHandle, styleId, style);
    }

    public void SetSemanticTokens(ReadOnlySpan<MonacSemanticToken> tokens)
    {
        ThrowIfDisposed();
        fixed (MonacSemanticToken* p = tokens)
        {
            MonacNative.SetSemanticTokens(_handle.NativeHandle, p, (nuint)tokens.Length);
        }
    }

    public int GetLineTokenCount(uint line)
    {
        ThrowIfDisposed();
        return (int)MonacNative.GetLineTokenCount(_handle.NativeHandle, line);
    }

    public void FindBarOpen(bool withReplace)
    {
        ThrowIfDisposed();
        MonacNative.FindBarOpen(_handle.NativeHandle, (byte)(withReplace ? 1 : 0));
    }

    public void FindBarClose()
    {
        ThrowIfDisposed();
        MonacNative.FindBarClose(_handle.NativeHandle);
    }

    public bool FindBarIsOpen
    {
        get
        {
            ThrowIfDisposed();
            return MonacNative.FindBarIsOpen(_handle.NativeHandle) != 0;
        }
    }

    public void FindBarSetQuery(string query)
    {
        ThrowIfDisposed();
        fixed (char* p = query)
        {
            MonacNative.FindBarSetQuery(_handle.NativeHandle, p);
        }
    }

    public int FindBarMatchCount
    {
        get
        {
            ThrowIfDisposed();
            return (int)MonacNative.FindBarGetMatchCount(_handle.NativeHandle);
        }
    }

    public void SetCallbacks(MonacCallbacks callbacks)
    {
        ThrowIfDisposed();
        callbacks.StructSize = (uint)MonacCallbacks.NativeSize;
        MonacNative.SetCallbacks(_handle.NativeHandle, &callbacks, GCHandle.ToIntPtr(_selfHandle));
    }

    public bool PosToClientRect(MonacPos pos, out MonacRectF rect)
    {
        ThrowIfDisposed();
        MonacRectF tmp;
        bool ok = MonacNative.PosToClientRect(_handle.NativeHandle, pos, &tmp) != 0;
        rect = tmp;
        return ok;
    }

    public bool ClientPointToPos(float x, float y, out MonacPos pos, out uint foldId)
    {
        ThrowIfDisposed();
        MonacPos posTmp;
        uint foldTmp = 0;
        bool ok = MonacNative.ClientPointToPos(_handle.NativeHandle, x, y, &posTmp, &foldTmp) != 0;
        pos = posTmp;
        foldId = foldTmp;
        return ok;
    }

    public MonacFrameStats GetFrameStats()
    {
        ThrowIfDisposed();
        MonacFrameStats stats;
        MonacNative.GetFrameStats(_handle.NativeHandle, &stats);
        return stats;
    }

    public bool RenderToBgra(uint width, uint height, void* pixels, uint stride)
    {
        ThrowIfDisposed();
        return MonacNative.RenderToBgra(_handle.NativeHandle, width, height, pixels, stride) != 0;
    }

    public nint AttachHwnd(nint parent, int x, int y, int w, int h)
    {
        ThrowIfDisposed();
        return MonacNative.AttachHwnd(_handle.NativeHandle, parent, x, y, w, h);
    }

    public void Resize(int width, int height)
    {
        ThrowIfDisposed();
        MonacNative.Resize(_handle.NativeHandle, width, height);
    }

    public nint Hwnd
    {
        get
        {
            if (_disposed)
            {
                return IntPtr.Zero;
            }
            return MonacNative.GetHwnd(_handle.NativeHandle);
        }
    }

    private void InstallCallbacks()
    {
        var callbacks = new MonacCallbacks
        {
            StructSize = (uint)MonacCallbacks.NativeSize,
            OnTextChanged = (nint)(delegate* unmanaged[Cdecl]<nint, nint, ulong, void>)&CallbackTextChanged,
            OnCursorChanged = (nint)(delegate* unmanaged[Cdecl]<nint, nint, MonacPos, void>)&CallbackCursorChanged,
            OnHoverRequest = (nint)(delegate* unmanaged[Cdecl]<nint, nint, MonacPos, void>)&CallbackHoverRequest,
            OnCompletionRequest = (nint)(delegate* unmanaged[Cdecl]<nint, nint, MonacPos, ushort, void>)&CallbackCompletionRequest,
            OnFoldToggled = (nint)(delegate* unmanaged[Cdecl]<nint, nint, uint, byte, void>)&CallbackFoldToggled,
        };
        MonacNative.SetCallbacks(_handle.NativeHandle, &callbacks, GCHandle.ToIntPtr(_selfHandle));
    }

    private static MonacEditor? FromUserdata(nint userdata)
    {
        if (userdata == IntPtr.Zero)
        {
            return null;
        }
        return GCHandle.FromIntPtr(userdata).Target as MonacEditor;
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static void CallbackTextChanged(nint userdata, nint editor, ulong versionId)
    {
        FromUserdata(userdata)?.TextChanged?.Invoke(FromUserdata(userdata)!, versionId);
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static void CallbackCursorChanged(nint userdata, nint editor, MonacPos pos)
    {
        var self = FromUserdata(userdata);
        self?.CursorChanged?.Invoke(self, pos);
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static void CallbackHoverRequest(nint userdata, nint editor, MonacPos pos)
    {
        var self = FromUserdata(userdata);
        self?.HoverRequested?.Invoke(self, pos);
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static void CallbackCompletionRequest(nint userdata, nint editor, MonacPos pos, ushort triggerChar)
    {
        var self = FromUserdata(userdata);
        self?.CompletionRequested?.Invoke(self, pos, (char)triggerChar);
    }

    [UnmanagedCallersOnly(CallConvs = new[] { typeof(CallConvCdecl) })]
    private static void CallbackFoldToggled(nint userdata, nint editor, uint foldId, byte collapsed)
    {
        var self = FromUserdata(userdata);
        self?.FoldToggled?.Invoke(self, foldId, collapsed != 0);
    }

    private void ThrowIfDisposed()
    {
        ObjectDisposedException.ThrowIf(_disposed, this);
    }

    public void Dispose()
    {
        if (_disposed)
        {
            return;
        }
        _disposed = true;
        if (_selfHandle.IsAllocated)
        {
            _selfHandle.Free();
        }
        _handle.Dispose();
    }
}
