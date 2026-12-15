using System;
using System.Runtime.InteropServices;
using Microsoft.Win32.SafeHandles;

namespace Monac.Interop;

/// <summary>Owns a native monac_editor_t* and releases it through monac_destroy.</summary>
public sealed class MonacSafeHandle : SafeHandleZeroOrMinusOneIsInvalid
{
    public MonacSafeHandle(nint handle)
        : base(ownsHandle: true)
    {
        SetHandle(handle);
    }

    public nint NativeHandle => handle;

    protected override bool ReleaseHandle()
    {
        MonacNative.Destroy(handle);
        return true;
    }
}
