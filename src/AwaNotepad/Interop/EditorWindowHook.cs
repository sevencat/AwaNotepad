using System;
using System.Collections.Generic;
using System.Runtime.InteropServices;
using System.Runtime.CompilerServices;

namespace AwaNotepad.Interop;

/// <summary>
/// Subclasses a native editor (or main) HWND with SetWindowLongPtr(GWLP_WNDPROC) so that
/// global shortcuts and dropped files can be handled before monac consumes them.
/// </summary>
public sealed unsafe class EditorWindowHook : IDisposable
{
    [UnmanagedFunctionPointer(CallingConvention.Winapi)]
    private delegate nint WndProcDelegate(nint hwnd, uint msg, nuint wParam, nint lParam);

    private static readonly Dictionary<nint, EditorWindowHook> Hooks = new();

    /// <summary>Last monac editor window that currently owns keyboard focus.</summary>
    public static nint LastEditorHwnd { get; set; }

    private readonly nint _hwnd;
    private readonly nint _oldProc;
    private readonly WndProcDelegate _delegate;
    private readonly bool _handleShortcuts;
    private readonly bool _handleDrops;
    private readonly bool _handleZoomWheel;
    private bool _disposed;

    private EditorWindowHook(nint hwnd, bool handleShortcuts, bool handleDrops, bool handleZoomWheel)
    {
        _hwnd = hwnd;
        _handleShortcuts = handleShortcuts;
        _handleDrops = handleDrops;
        _handleZoomWheel = handleZoomWheel;
        _delegate = WndProc;
        _oldProc = Win32Native.SetWindowLongPtrW(hwnd, Win32Native.GwlWndProc, Marshal.GetFunctionPointerForDelegate(_delegate));
        if (_handleDrops)
        {
            Win32Native.DragAcceptFiles(hwnd, 1);
        }
    }

    public static EditorWindowHook Attach(nint hwnd, bool handleShortcuts = true, bool handleDrops = true, bool handleZoomWheel = true)
    {
        if (hwnd == IntPtr.Zero)
        {
            throw new ArgumentException("Window handle must not be zero.", nameof(hwnd));
        }
        if (Hooks.TryGetValue(hwnd, out EditorWindowHook? existing))
        {
            return existing;
        }
        var hook = new EditorWindowHook(hwnd, handleShortcuts, handleDrops, handleZoomWheel);
        Hooks[hwnd] = hook;
        return hook;
    }

    public static void Detach(nint hwnd)
    {
        if (hwnd == IntPtr.Zero)
        {
            return;
        }
        if (Hooks.Remove(hwnd, out EditorWindowHook? hook))
        {
            hook.DisposeCore();
        }
    }

    private nint WndProc(nint hwnd, uint msg, nuint wParam, nint lParam)
    {
        switch (msg)
        {
            case Win32Native.WmSetCursor:
                if (Win32Native.IsOverMonacEditor())
                {
                    if (Win32Native.IsOverMonacTextArea())
                    {
                        Win32Native.SetCursor(Win32Native.LoadCursorW(IntPtr.Zero, (nint)Win32Native.IdcIbeam));
                        return 1;
                    }
                    break;
                }
                break;

            case Win32Native.WmKeyDown:
            case Win32Native.WmSysKeyDown:
                if (_handleShortcuts && Services.AppServices.CurrentShortcutHandler is { } handler)
                {
                    bool ctrl = (Win32Native.GetKeyState(Win32Native.VkControl) & 0x8000) != 0;
                    bool shift = (Win32Native.GetKeyState(Win32Native.VkShift) & 0x8000) != 0;
                    bool alt = (Win32Native.GetKeyState(Win32Native.VkMenu) & 0x8000) != 0;
                    if (handler((uint)wParam, ctrl, shift, alt))
                    {
                        return 0;
                    }
                }
                break;

            case Win32Native.WmMouseWheel:
                if (_handleZoomWheel)
                {
                    bool ctrl = (Win32Native.GetKeyState(Win32Native.VkControl) & 0x8000) != 0;
                    if (ctrl)
                    {
                        short delta = (short)((wParam >> 16) & 0xFFFF);
                        if (Services.AppServices.CurrentZoomHandler is { } zoom && zoom(delta > 0 ? 1 : -1))
                        {
                            return 0;
                        }
                    }
                }
                break;

            case Win32Native.WmDropFiles:
                if (_handleDrops)
                {
                    HandleDropFiles((nint)wParam);
                    return 0;
                }
                break;

            case Win32Native.WmDestroy:
                break;
        }

        return Win32Native.CallWindowProcW(_oldProc, hwnd, msg, wParam, lParam);
    }

    private static void HandleDropFiles(nint hDrop)
    {
        try
        {
            uint count = Win32Native.DragQueryFileW(hDrop, 0xFFFFFFFF, null, 0);
            var paths = new List<string>((int)Math.Min(count, 64));
            for (uint i = 0; i < count; i++)
            {
                uint len = Win32Native.DragQueryFileW(hDrop, i, null, 0);
                if (len == 0)
                {
                    continue;
                }
                char[] buffer = new char[len + 1];
                fixed (char* p = buffer)
                {
                    Win32Native.DragQueryFileW(hDrop, i, p, (uint)buffer.Length);
                }
                paths.Add(new string(buffer, 0, (int)len));
            }
            Win32Native.DragFinish(hDrop);
            if (paths.Count > 0)
            {
                Services.AppServices.CurrentDropHandler?.Invoke(paths);
            }
        }
        catch
        {
            Win32Native.DragFinish(hDrop);
        }
    }

    private void DisposeCore()
    {
        if (_disposed)
        {
            return;
        }
        _disposed = true;
        if (Win32Native.IsWindow(_hwnd) != 0 && _oldProc != IntPtr.Zero)
        {
            Win32Native.SetWindowLongPtrW(_hwnd, Win32Native.GwlWndProc, _oldProc);
        }
        GC.KeepAlive(_delegate);
    }

    public void Dispose()
    {
        if (_disposed)
        {
            return;
        }
        Hooks.Remove(_hwnd);
        DisposeCore();
    }
}
