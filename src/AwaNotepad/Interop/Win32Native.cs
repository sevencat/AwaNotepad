using System;
using System.Runtime.InteropServices;

namespace AwaNotepad.Interop;

[StructLayout(LayoutKind.Sequential)]
public struct NativeRect
{
    public int Left;
    public int Top;
    public int Right;
    public int Bottom;
}

[StructLayout(LayoutKind.Sequential)]
internal struct Point32
{
    public int X;
    public int Y;
}

internal static unsafe partial class Win32Native
{
    [LibraryImport("user32.dll", EntryPoint = "SetWindowLongPtrW", SetLastError = true)]
    internal static partial nint SetWindowLongPtrW(nint hWnd, int nIndex, nint dwNewLong);

    [LibraryImport("user32.dll", EntryPoint = "CallWindowProcW")]
    internal static partial nint CallWindowProcW(nint lpPrevWndFunc, nint hWnd, uint msg, nuint wParam, nint lParam);

    [LibraryImport("user32.dll", EntryPoint = "GetKeyState")]
    internal static partial short GetKeyState(int vKey);

    [LibraryImport("user32.dll", EntryPoint = "SetFocus")]
    internal static partial nint SetFocus(nint hWnd);

    [LibraryImport("user32.dll", EntryPoint = "GetFocus")]
    internal static partial nint GetFocus();

    [LibraryImport("shell32.dll", EntryPoint = "DragAcceptFiles")]
    internal static partial void DragAcceptFiles(nint hWnd, int fAccept);

    [LibraryImport("user32.dll", EntryPoint = "DragQueryFileW")]
    internal static partial uint DragQueryFileW(nint hDrop, uint iFile, char* lpszFile, uint cch);

    [LibraryImport("user32.dll", EntryPoint = "DragFinish")]
    internal static partial void DragFinish(nint hDrop);

    [LibraryImport("user32.dll", EntryPoint = "IsWindow")]
    internal static partial int IsWindow(nint hWnd);

    [LibraryImport("user32.dll", EntryPoint = "SetWindowPos")]
    internal static partial int SetWindowPos(nint hWnd, nint hWndInsertAfter, int x, int y, int cx, int cy, uint flags);

    [LibraryImport("user32.dll", EntryPoint = "SendMessageW")]
    internal static partial nint SendMessageW(nint hWnd, uint msg, nuint wParam, nint lParam);

    [LibraryImport("user32.dll", EntryPoint = "ShowWindow")]
    internal static partial int ShowWindow(nint hWnd, int nCmdShow);

    [LibraryImport("user32.dll", EntryPoint = "SetParent")]
    internal static partial nint SetParent(nint hWndChild, nint hWndNewParent);

    [LibraryImport("user32.dll", EntryPoint = "SetCursor")]
    internal static partial nint SetCursor(nint hCursor);

    [LibraryImport("user32.dll", EntryPoint = "LoadCursorW")]
    internal static partial nint LoadCursorW(nint hInstance, nint lpCursorName);

    [LibraryImport("user32.dll", EntryPoint = "GetCursorPos")]
    internal static partial int GetCursorPos(out Point32 point);

    [LibraryImport("user32.dll", EntryPoint = "WindowFromPoint")]
    internal static partial nint WindowFromPoint(Point32 point);

    [LibraryImport("user32.dll", EntryPoint = "GetClassNameW", StringMarshalling = StringMarshalling.Utf16)]
    internal static partial int GetClassNameW(nint hWnd, char* className, int maxCount);

    [LibraryImport("user32.dll", EntryPoint = "GetClientRect")]
    internal static partial int GetClientRect(nint hWnd, out NativeRect rect);

    [LibraryImport("user32.dll", EntryPoint = "ScreenToClient")]
    internal static partial int ScreenToClient(nint hWnd, ref Point32 point);

    [LibraryImport("user32.dll", EntryPoint = "GetDpiForWindow")]
    internal static partial uint GetDpiForWindow(nint hWnd);

    internal const uint WmSetCursor = 0x0020;
    internal const int IdcIbeam = 32513;
    internal const int IdcArrow = 32512;

    internal static bool IsOverMonacEditor()
    {
        if (GetCursorPos(out Point32 pt) == 0)
        {
            return false;
        }
        nint hwnd = WindowFromPoint(pt);
        if (hwnd == IntPtr.Zero)
        {
            return false;
        }
        char* buffer = stackalloc char[64];
        int len = GetClassNameW(hwnd, buffer, 64);
        if (len <= 0)
        {
            return false;
        }
        return new ReadOnlySpan<char>(buffer, len).SequenceEqual("MonacEditor");
    }

    /// <summary>True when the cursor is over the monac text area (not over its scrollbar strip).</summary>
    internal static bool IsOverMonacTextArea()
    {
        if (GetCursorPos(out Point32 pt) == 0)
        {
            return false;
        }
        nint hwnd = WindowFromPoint(pt);
        if (hwnd == IntPtr.Zero)
        {
            return false;
        }
        char* buffer = stackalloc char[64];
        int len = GetClassNameW(hwnd, buffer, 64);
        if (len <= 0 || !new ReadOnlySpan<char>(buffer, len).SequenceEqual("MonacEditor"))
        {
            return false;
        }
        if (ScreenToClient(hwnd, ref pt) == 0 || GetClientRect(hwnd, out NativeRect rc) == 0)
        {
            return true;
        }
        int width = rc.Right - rc.Left;
        int height = rc.Bottom - rc.Top;
        if (width <= 0 || height <= 0)
        {
            return true;
        }
        uint dpi = 96;
        try
        {
            uint queried = GetDpiForWindow(hwnd);
            if (queried >= 48 && queried <= 480)
            {
                dpi = queried;
            }
        }
        catch
        {
            dpi = 96;
        }
        double scale = dpi / 96.0;
        int sbPx = (int)Math.Ceiling(12.0 * scale) + 2;
        int hbarPx = (int)Math.Ceiling(12.0 * scale);
        if (pt.X >= width - sbPx)
        {
            return false;
        }
        if (pt.Y >= height - hbarPx && pt.Y <= height)
        {
            return false;
        }
        return true;
    }

    [LibraryImport("user32.dll", EntryPoint = "MessageBoxW", StringMarshalling = StringMarshalling.Utf16)]
    internal static partial int MessageBoxW(nint hWnd, string text, string caption, uint type);

    public static bool GetWindowRectNative(nint hWnd, out NativeRect rect) => GetWindowRect(hWnd, out rect) != 0;

    [LibraryImport("user32.dll", EntryPoint = "GetWindowRect")]
    private static partial int GetWindowRect(nint hWnd, out NativeRect rect);

    internal const int GwlWndProc = -4;
    internal const int HwndMessage = -3;
    internal const uint WmCut = 0x0300;
    internal const uint WmCopy = 0x0301;
    internal const uint WmPaste = 0x0302;
    internal const uint WmUndo = 0x0304;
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
    internal const uint WmDestroy = 0x0002;
    internal const uint WmKeyDown = 0x0100;
    internal const uint WmSysKeyDown = 0x0104;
    internal const uint WmDropFiles = 0x0233;
    internal const uint WmMouseWheel = 0x020A;
    internal const uint WmDpiChanged = 0x02E0;
    internal const int VkControl = 0x11;
    internal const int VkShift = 0x10;
    internal const int VkMenu = 0x12;
}
