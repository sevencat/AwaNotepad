using System;
using System.Linq;
using System.Text;
using AwaNotepad.Services;
using Xunit;

namespace AwaNotepad.Tests;

public class TextFileServiceTests
{
    [Fact]
    public void DecodesUtf8WithoutBom()
    {
        byte[] bytes = Encoding.UTF8.GetBytes("hello\nworld");
        LoadedText loaded = TextFileService.Decode(bytes);
        Assert.Equal(TextEncodingKind.Utf8, loaded.Encoding);
        Assert.Equal("hello\nworld", loaded.Text);
        Assert.Equal(LineEnding.Lf, loaded.LineEnding);
    }

    [Fact]
    public void DecodesUtf8WithBomAndStripsBom()
    {
        byte[] bytes = Encoding.UTF8.GetPreamble().Concat(Encoding.UTF8.GetBytes("abc\r\ndef")).ToArray();
        LoadedText loaded = TextFileService.Decode(bytes);
        Assert.Equal(TextEncodingKind.Utf8Bom, loaded.Encoding);
        Assert.Equal("abc\r\ndef", loaded.Text);
        Assert.Equal(LineEnding.CrLf, loaded.LineEnding);
    }

    [Fact]
    public void DecodesUtf16LeAndBe()
    {
        byte[] le = Encoding.Unicode.GetPreamble().Concat(Encoding.Unicode.GetBytes("hi\r\n")).ToArray();
        LoadedText l = TextFileService.Decode(le);
        Assert.Equal(TextEncodingKind.Utf16Le, l.Encoding);
        Assert.Equal("hi\r\n", l.Text);

        byte[] be = Encoding.BigEndianUnicode.GetPreamble().Concat(Encoding.BigEndianUnicode.GetBytes("hi\r\n")).ToArray();
        LoadedText b = TextFileService.Decode(be);
        Assert.Equal(TextEncodingKind.Utf16Be, b.Encoding);
        Assert.Equal("hi\r\n", b.Text);
    }

    [Fact]
    public void DetectsClassicMacLineEnding()
    {
        LoadedText loaded = TextFileService.Decode(Encoding.UTF8.GetBytes("a\rb\rc"));
        Assert.Equal(LineEnding.Cr, loaded.LineEnding);
    }

    [Fact]
    public void FallsBackToAnsiForInvalidUtf8()
    {
        byte[] invalidUtf8 = new byte[] { 0xE9, 0xE8, 0xE0 };
        LoadedText loaded = TextFileService.Decode(invalidUtf8);
        Assert.Equal(TextEncodingKind.Ansi, loaded.Encoding);
        Assert.NotEmpty(loaded.Text);
    }

    [Fact]
    public void RoundTripsCrLfAndBom()
    {
        string textLf = "line1\nline2\n";
        byte[] bytes = TextFileService.Encode(textLf, TextEncodingKind.Utf8Bom, LineEnding.CrLf);
        Assert.Equal(0xEF, bytes[0]);
        Assert.Equal(0xBB, bytes[1]);
        Assert.Equal(0xBF, bytes[2]);
        LoadedText loaded = TextFileService.Decode(bytes);
        Assert.Equal(TextEncodingKind.Utf8Bom, loaded.Encoding);
        Assert.Equal("line1\r\nline2\r\n", loaded.Text);
        Assert.Equal(LineEnding.CrLf, loaded.LineEnding);
    }

    [Fact]
    public void NormalizeAndFromLfAreInverse()
    {
        Assert.Equal("a\nb\nc", TextFileService.NormalizeToLf("a\r\nb\rc"));
        Assert.Equal("a\r\nb", TextFileService.FromLf("a\nb", LineEnding.CrLf));
        Assert.Equal("a\rb", TextFileService.FromLf("a\nb", LineEnding.Cr));
        Assert.Equal("a\nb", TextFileService.FromLf("a\nb", LineEnding.Lf));
    }
}
