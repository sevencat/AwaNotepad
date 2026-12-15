using System;
using System.IO;
using AwAUI.Imaging;
using AwaNotepad.Services;
using Xunit;

namespace AwaNotepad.Tests;

public class AppIconTests
{
    [Fact]
    public void IconFileExistsInOutput()
    {
        string path = Path.Combine(AppContext.BaseDirectory, "AwaNotepad.ico");
        Assert.True(File.Exists(path), "Missing AwaNotepad.ico in test output: " + path);
    }

    [Fact]
    public void IconCanBeDecodedByAwAuiImaging()
    {
        string path = Path.Combine(AppContext.BaseDirectory, "AwaNotepad.ico");
        byte[] data = File.ReadAllBytes(path);
        var entries = IcoCodec.ReadEntries(data);
        Assert.True(entries.Count >= 4);
        var bitmap = ImageDecoder.Decode(data);
        Assert.NotNull(bitmap);
        Assert.True(bitmap.Width > 0 && bitmap.Height > 0);
        bitmap.Dispose();
    }

    [Fact]
    public void AppIconImageIsLoadable()
    {
        AppIcon.ResetForTests();
        try
        {
            var icon = AppIcon.Load();
            Assert.NotNull(icon);
        }
        finally
        {
            AppIcon.ResetForTests();
        }
    }
}
