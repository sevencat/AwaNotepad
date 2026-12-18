using System;
using System.IO;
using AwA.Arc;
using AwAUI.UI;
using AwaNotepad.Services;

namespace AwaNotepad.Controls;

/// <summary>
/// Markdown preview pane: renders the active document's text with the Arc <see cref="Markdown"/> control
/// (StreamMark engine, themed with Arc tokens attached to the UI root).
/// </summary>
public sealed class MarkdownPreview : Component
{
    protected override Node Build()
    {
        DocumentManager docs = AppServices.Documents;
        EditorPreferences prefs = AppServices.Preferences;
        // Subscribe to tab/document changes so edits and tab switches refresh the preview.
        _ = docs.TabsRevision.Value;
        DocumentSession? session = docs.Active;
        string text = session?.TextLf ?? string.Empty;

        string? imageBaseUri = null;
        if (!string.IsNullOrEmpty(session?.FilePath))
        {
            try
            {
                string? dir = Path.GetDirectoryName(session.FilePath);
                if (!string.IsNullOrEmpty(dir))
                {
                    imageBaseUri = new Uri(dir + Path.DirectorySeparatorChar).AbsoluteUri;
                }
            }
            catch
            {
                imageBaseUri = null;
            }
        }

        return new Markdown
        {
            Text = text,
            UseMonarchHighlighting = true,
            FontFamily = new[] { prefs.UiFontFamily, "Segoe UI" },
            MonospaceFontFamily = new[] { prefs.FontFamily, "Consolas" },
            FontSize = Math.Clamp(prefs.FontSize, 12.0, 24.0),
            ImageBaseUri = imageBaseUri,
            // Height is content-driven so the parent .preview-scroll container can scroll the rendered document.
            InlineStyle = "width:100%;max-width:100%;min-width:0;flex:0 0 auto;",
        };
    }
}
