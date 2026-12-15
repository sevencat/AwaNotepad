using System;
using System.IO;
using AwAUI.Graphics;
using AwAUI.Imaging;

namespace AwaNotepad.Services;

/// <summary>Loads the application icon once so every AwAUI window (main window and dialogs) shares it.</summary>
public static class AppIcon
{
    private static bool _attempted;
    private static Bitmap? _bitmap;

    public static Bitmap? Load()
    {
        if (_attempted)
        {
            return _bitmap;
        }
        _attempted = true;
        try
        {
            string path = Path.Combine(AppContext.BaseDirectory, "AwaNotepad.ico");
            if (!File.Exists(path))
            {
                path = Path.Combine(AppContext.BaseDirectory, "Assets", "AwaNotepad.ico");
            }
            if (File.Exists(path))
            {
                _bitmap = ImageDecoder.Load(path);
            }
        }
        catch
        {
            _bitmap = null;
        }
        return _bitmap;
    }

    internal static void ResetForTests()
    {
        _attempted = false;
        _bitmap?.Dispose();
        _bitmap = null;
    }
}
