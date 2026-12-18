using System;
using System.Runtime.InteropServices;

namespace AwaNotepad.Interop;

/// <summary>Minimal Win32 helpers used by the shell (message boxes and dialog return codes).</summary>
internal static unsafe partial class Win32Native
{
    [LibraryImport("user32.dll", EntryPoint = "MessageBoxW", StringMarshalling = StringMarshalling.Utf16)]
    internal static partial int MessageBoxW(nint hWnd, string text, string caption, uint type);

    internal const uint MbOk = 0x00000000;
    internal const uint MbOkCancel = 0x00000001;
    internal const uint MbYesNoCancel = 0x00000003;
    internal const uint MbYesNo = 0x00000004;
    internal const uint MbIconError = 0x00000010;
    internal const uint MbIconQuestion = 0x00000020;
    internal const uint MbIconWarning = 0x00000030;
    internal const uint MbIconInformation = 0x00000040;
    internal const int IdOk = 1;
    internal const int IdCancel = 2;
    internal const int IdYes = 6;
    internal const int IdNo = 7;
}
