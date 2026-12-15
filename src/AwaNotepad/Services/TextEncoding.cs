using System;
using System.Globalization;
using System.IO;
using System.Text;

namespace AwaNotepad.Services;

public enum TextEncodingKind
{
    Utf8,
    Utf8Bom,
    Utf16Le,
    Utf16Be,
    Utf32Le,
    Utf32Be,
    Ansi,
    Oem,
}

public enum LineEnding
{
    CrLf,
    Lf,
    Cr,
}

public sealed record LoadedText(string Text, TextEncodingKind Encoding, LineEnding LineEnding, long ByteCount);

/// <summary>File reading/writing with BOM/UTF-8/ANSI detection and line-ending conversion.</summary>
public static class TextFileService
{
    private static readonly Encoding StrictUtf8 = new UTF8Encoding(encoderShouldEmitUTF8Identifier: false, throwOnInvalidBytes: true);
    private static readonly Encoding Utf8NoBom = new UTF8Encoding(encoderShouldEmitUTF8Identifier: false);
    private static readonly Encoding Utf8Bom = new UTF8Encoding(encoderShouldEmitUTF8Identifier: true);
    private static bool _providerRegistered;

    static TextFileService()
    {
        EnsureCodePages();
    }

    public static void EnsureCodePages()
    {
        if (_providerRegistered)
        {
            return;
        }
        Encoding.RegisterProvider(CodePagesEncodingProvider.Instance);
        _providerRegistered = true;
    }

    public static Encoding AnsiEncoding
    {
        get
        {
            EnsureCodePages();
            int cp = CultureInfo.CurrentCulture.TextInfo.ANSICodePage;
            if (cp <= 0)
            {
                cp = 1252;
            }
            try
            {
                return Encoding.GetEncoding(cp);
            }
            catch
            {
                return Encoding.Latin1;
            }
        }
    }

    public static Encoding OemEncoding
    {
        get
        {
            EnsureCodePages();
            int cp = CultureInfo.CurrentCulture.TextInfo.OEMCodePage;
            if (cp <= 0)
            {
                cp = 437;
            }
            try
            {
                return Encoding.GetEncoding(cp);
            }
            catch
            {
                return Encoding.ASCII;
            }
        }
    }

    public static string EncodingLabel(TextEncodingKind kind) => kind switch
    {
        TextEncodingKind.Utf8 => "UTF-8",
        TextEncodingKind.Utf8Bom => "UTF-8 BOM",
        TextEncodingKind.Utf16Le => "UTF-16 LE",
        TextEncodingKind.Utf16Be => "UTF-16 BE",
        TextEncodingKind.Utf32Le => "UTF-32 LE",
        TextEncodingKind.Utf32Be => "UTF-32 BE",
        TextEncodingKind.Ansi => "ANSI",
        TextEncodingKind.Oem => "OEM",
        _ => "UTF-8",
    };

    public static string EolLabel(LineEnding eol) => eol switch
    {
        LineEnding.CrLf => "CRLF",
        LineEnding.Lf => "LF",
        LineEnding.Cr => "CR",
        _ => "CRLF",
    };

    public static string NormalizeToLf(string text)
    {
        if (text.Length == 0 || (!text.Contains('\r')))
        {
            return text;
        }
        return text.Replace("\r\n", "\n").Replace('\r', '\n');
    }

    public static string FromLf(string text, LineEnding eol)
    {
        return eol switch
        {
            LineEnding.Lf => text,
            LineEnding.CrLf => text.Replace("\n", "\r\n"),
            LineEnding.Cr => text.Replace("\n", "\r"),
            _ => text,
        };
    }

    public static LoadedText LoadFile(string path)
    {
        byte[] bytes = File.ReadAllBytes(path);
        return Decode(bytes);
    }

    public static LoadedText Decode(byte[] bytes)
    {
        TextEncodingKind kind;
        int bomLength = 0;
        string text;

        if (StartsWith(bytes, 0xEF, 0xBB, 0xBF))
        {
            kind = TextEncodingKind.Utf8Bom;
            bomLength = 3;
            text = Utf8NoBom.GetString(bytes, bomLength, bytes.Length - bomLength);
        }
        else if (StartsWith(bytes, 0xFF, 0xFE, 0x00, 0x00))
        {
            kind = TextEncodingKind.Utf32Le;
            bomLength = 4;
            text = Encoding.UTF32.GetString(bytes, bomLength, bytes.Length - bomLength);
        }
        else if (StartsWith(bytes, 0x00, 0x00, 0xFE, 0xFF))
        {
            kind = TextEncodingKind.Utf32Be;
            bomLength = 4;
            text = new UTF32Encoding(bigEndian: true, byteOrderMark: false).GetString(bytes, bomLength, bytes.Length - bomLength);
        }
        else if (StartsWith(bytes, 0xFF, 0xFE))
        {
            kind = TextEncodingKind.Utf16Le;
            bomLength = 2;
            text = Encoding.Unicode.GetString(bytes, bomLength, bytes.Length - bomLength);
        }
        else if (StartsWith(bytes, 0xFE, 0xFF))
        {
            kind = TextEncodingKind.Utf16Be;
            bomLength = 2;
            text = Encoding.BigEndianUnicode.GetString(bytes, bomLength, bytes.Length - bomLength);
        }
        else if (LooksLikeUtf16(bytes, out bool bigEndian))
        {
            kind = bigEndian ? TextEncodingKind.Utf16Be : TextEncodingKind.Utf16Le;
            text = (bigEndian ? Encoding.BigEndianUnicode : Encoding.Unicode).GetString(bytes);
        }
        else
        {
            try
            {
                text = StrictUtf8.GetString(bytes);
                kind = TextEncodingKind.Utf8;
            }
            catch (DecoderFallbackException)
            {
                kind = TextEncodingKind.Ansi;
                text = AnsiEncoding.GetString(bytes);
            }
        }

        LineEnding eol = DetectLineEnding(text);
        return new LoadedText(text, kind, eol, bytes.Length);
    }

    public static LineEnding DetectLineEnding(string text)
    {
        int crlf = 0;
        int lf = 0;
        int cr = 0;
        for (int i = 0; i < text.Length; i++)
        {
            char c = text[i];
            if (c == '\r')
            {
                if (i + 1 < text.Length && text[i + 1] == '\n')
                {
                    crlf++;
                    i++;
                }
                else
                {
                    cr++;
                }
            }
            else if (c == '\n')
            {
                lf++;
            }
        }

        if (crlf == 0 && lf == 0 && cr == 0)
        {
            return LineEnding.CrLf;
        }
        if (crlf >= lf && crlf >= cr)
        {
            return LineEnding.CrLf;
        }
        if (lf >= cr)
        {
            return LineEnding.Lf;
        }
        return LineEnding.Cr;
    }

    public static byte[] Encode(string textLf, TextEncodingKind encoding, LineEnding eol)
    {
        string text = FromLf(textLf, eol);
        return encoding switch
        {
            TextEncodingKind.Utf8 => Utf8NoBom.GetBytes(text),
            TextEncodingKind.Utf8Bom => Concat(Utf8Bom.GetPreamble(), Utf8Bom.GetBytes(text)),
            TextEncodingKind.Utf16Le => Concat(Encoding.Unicode.GetPreamble(), Encoding.Unicode.GetBytes(text)),
            TextEncodingKind.Utf16Be => Concat(Encoding.BigEndianUnicode.GetPreamble(), Encoding.BigEndianUnicode.GetBytes(text)),
            TextEncodingKind.Utf32Le => Concat(Encoding.UTF32.GetPreamble(), Encoding.UTF32.GetBytes(text)),
            TextEncodingKind.Utf32Be => Concat(new UTF32Encoding(bigEndian: true, byteOrderMark: true).GetPreamble(),
                new UTF32Encoding(bigEndian: true, byteOrderMark: false).GetBytes(text)),
            TextEncodingKind.Ansi => AnsiEncoding.GetBytes(text),
            TextEncodingKind.Oem => OemEncoding.GetBytes(text),
            _ => Utf8NoBom.GetBytes(text),
        };
    }

    public static void SaveFile(string path, string textLf, TextEncodingKind encoding, LineEnding eol)
    {
        byte[] bytes = Encode(textLf, encoding, eol);
        File.WriteAllBytes(path, bytes);
    }

    private static bool StartsWith(byte[] bytes, params byte[] prefix)
    {
        if (bytes.Length < prefix.Length)
        {
            return false;
        }
        for (int i = 0; i < prefix.Length; i++)
        {
            if (bytes[i] != prefix[i])
            {
                return false;
            }
        }
        return true;
    }

    private static bool LooksLikeUtf16(byte[] bytes, out bool bigEndian)
    {
        bigEndian = false;
        if (bytes.Length < 4 || (bytes.Length & 1) != 0)
        {
            return false;
        }
        int sample = Math.Min(bytes.Length, 4096);
        int zeroEven = 0;
        int zeroOdd = 0;
        for (int i = 0; i < sample; i++)
        {
            if (bytes[i] == 0)
            {
                if ((i & 1) == 0) zeroEven++; else zeroOdd++;
            }
        }
        int half = sample / 2;
        if (half == 0)
        {
            return false;
        }
        if (zeroOdd > half * 3 / 4 && zeroEven == 0)
        {
            bigEndian = false;
            return true;
        }
        if (zeroEven > half * 3 / 4 && zeroOdd == 0)
        {
            bigEndian = true;
            return true;
        }
        return false;
    }

    private static byte[] Concat(byte[] a, byte[] b)
    {
        if (a.Length == 0)
        {
            return b;
        }
        if (b.Length == 0)
        {
            return a;
        }
        byte[] result = new byte[a.Length + b.Length];
        Buffer.BlockCopy(a, 0, result, 0, a.Length);
        Buffer.BlockCopy(b, 0, result, a.Length, b.Length);
        return result;
    }
}
