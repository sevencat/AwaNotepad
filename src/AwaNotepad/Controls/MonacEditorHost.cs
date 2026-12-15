using System;
using AwAUI.Platform;
using AwAUI.UI;
using AwAUI.Win32;
using AwaNotepad.Interop;
using AwaNotepad.Services;
using Monac.Interop;

namespace AwaNotepad.Controls;

/// <summary>
/// Hosts the active document's native monac HWND inside AwAUI through NativeViewHost.
/// Inactive tabs keep their monac editor alive; only the active HWND is reparented into the clip container.
/// </summary>
public sealed partial class MonacEditorHost : Component
{
    private readonly State<int> _revision = new(0);
    private DocumentManager? _documents;
    private nint _mainHwnd;
    private bool _mounted;

    protected override void OnMount()
    {
        _mounted = true;
        _documents = AppServices.Documents;
        _documents.ActiveDocumentChanged += OnActiveDocumentChanged;
        _revision.Value++;
    }

    protected override void OnUnmount()
    {
        _mounted = false;
        if (_documents != null)
        {
            _documents.ActiveDocumentChanged -= OnActiveDocumentChanged;
        }
    }

    protected override Node Build()
    {
        _ = _revision.Value;
        nint main = _mainHwnd;
        if (main == IntPtr.Zero && Root?.Host?.Window is Win32Window win32)
        {
            main = win32.Handle;
            _mainHwnd = main;
        }

        DocumentSession? session = _documents?.Active;
        nint handle = IntPtr.Zero;
        if (main != IntPtr.Zero && session != null)
        {
            handle = EnsureHwnd(session);
            ParkInactive(session);
        }

        return new NativeViewHost
        {
            Style = "flex:1;min-width:0;height:100%",
            Handle = new NativeViewHandle(handle, session != null ? "awa-editor-" + session.Id : string.Empty),
            OnHostChanged = OnNativeHostChanged,
        };
    }

    private void OnNativeHostChanged(NativeViewHostElement element, UIHost? host)
    {
        nint main = IntPtr.Zero;
        if (host?.Window is Win32Window win32)
        {
            main = win32.Handle;
        }
        if (main == IntPtr.Zero)
        {
            return;
        }
        if (main != _mainHwnd)
        {
            _mainHwnd = main;
            if (_documents?.Active is { } first)
            {
                EnsureHwnd(first);
                ParkInactive(first);
            }
            // Force a rebuild so NativeViewHost receives the active editor handle and attaches its slot.
            _revision.Value++;
            element.Root?.Host?.RequestFrame();
            return;
        }
        if (_documents?.Active is { } active && EnsureHwnd(active) != IntPtr.Zero)
        {
            ScheduleFocus();
        }
    }

    private void OnActiveDocumentChanged(DocumentSession? session)
    {
        if (!_mounted)
        {
            return;
        }
        UIRoot? root = Root;
        if (_mainHwnd == IntPtr.Zero && root?.Host?.Window is Win32Window win32)
        {
            _mainHwnd = win32.Handle;
        }
        if (session != null && _mainHwnd != IntPtr.Zero)
        {
            EnsureHwnd(session);
            ParkInactive(session);
        }
        _revision.Value++;
        root?.Host?.RequestFrame();
        ScheduleFocus();
    }

    private void ParkInactive(DocumentSession active)
    {
        DocumentManager? docs = _documents;
        if (docs == null)
        {
            return;
        }
        foreach (DocumentSession session in docs.Sessions)
        {
            if (ReferenceEquals(session, active))
            {
                continue;
            }
            nint hwnd = session.Hwnd;
            if (hwnd == IntPtr.Zero)
            {
                continue;
            }
            // Inactive editors are hidden and parked on the message-only window until selected.
            Win32Native.ShowWindow(hwnd, 0);
            Win32Native.SetParent(hwnd, Win32Native.HwndMessage);
        }
    }

    private nint EnsureHwnd(DocumentSession session)
    {
        nint hwnd = session.Hwnd;
        if (hwnd != IntPtr.Zero)
        {
            return hwnd;
        }
        if (_mainHwnd == IntPtr.Zero)
        {
            return IntPtr.Zero;
        }

        hwnd = session.Editor.AttachHwnd(_mainHwnd, 0, 0, 16, 16);
        if (hwnd != IntPtr.Zero)
        {
            EditorWindowHook.Attach(hwnd);
        }
        return hwnd;
    }

    private void ScheduleFocus()
    {
        UIRoot? root = Root;
        if (root == null)
        {
            return;
        }
        root.RequestAfterLayout(() => root.RequestAfterLayout(FocusActiveEditor));
    }

    public static void FocusActiveEditor()
    {
        DocumentSession? session = AppServices.Documents?.Active;
        if (session == null)
        {
            return;
        }
        nint hwnd = session.Hwnd;
        if (hwnd != IntPtr.Zero)
        {
            Win32Native.SetFocus(hwnd);
        }
    }
}
