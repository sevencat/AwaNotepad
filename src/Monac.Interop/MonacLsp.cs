using System;
using System.Runtime.CompilerServices;
using System.Runtime.InteropServices;

namespace Monac.Interop;

public enum MonacLspState : int
{
    Starting = 0,
    Ready = 1,
    Stopping = 2,
    Stopped = 3,
    Exited = 4,
}

[StructLayout(LayoutKind.Sequential)]
public struct MonacLspConfig
{
    public uint StructSize;
    public nint CommandLine;
    public nint WorkingDir;
    public nint RootUri;
    public uint DebounceMs;
    public nint NotifyCb;
    public nint NotifyUd;
    public nint LogCb;
    public nint LogUd;
    public nint StateCb;
    public nint StateUd;

    public static int NativeSize => Marshal.SizeOf<MonacLspConfig>();
}

public static unsafe partial class MonacLspNative
{
    private const string Dll = "monac_lsp";

    [LibraryImport(Dll, EntryPoint = "monac_lsp_start")]
    internal static partial nint Start(MonacLspConfig* config);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_attach")]
    internal static partial void Attach(nint lsp, nint editor, char* uri, char* languageId);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_pump")]
    internal static partial nuint Pump(nint lsp, uint maxMessages);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_flush_changes")]
    internal static partial void FlushChanges(nint lsp);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_did_save")]
    internal static partial void DidSave(nint lsp);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_request_completion")]
    internal static partial void RequestCompletion(nint lsp, MonacPos pos, ushort triggerChar);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_request_hover")]
    internal static partial void RequestHover(nint lsp, MonacPos pos);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_stop")]
    internal static partial byte Stop(nint lsp, uint timeoutMs);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_destroy")]
    internal static partial void Destroy(nint lsp);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_get_state")]
    internal static partial MonacLspState GetState(nint lsp);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_get_diagnostic_count")]
    internal static partial nuint GetDiagnosticCount(nint lsp);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_get_last_completion_count")]
    internal static partial nuint GetLastCompletionCount(nint lsp);

    [LibraryImport(Dll, EntryPoint = "monac_lsp_path_to_uri")]
    internal static partial nuint PathToUri(char* path, char* output, nuint cap);
}
