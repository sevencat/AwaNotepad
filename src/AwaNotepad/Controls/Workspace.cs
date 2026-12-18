using System;
using AwAUI.Platform;
using AwAUI.UI;
using AwaNotepad.Services;

namespace AwaNotepad.Controls;

/// <summary>
/// Editor workspace: the shared code editor plus a resizable Markdown preview pane on the right.
/// The splitter between editor and preview is drag-resizable; the editor pane's share of the width
/// is stored in <see cref="AppServices.EditorPaneRatio"/> and persisted in preferences.
/// When the preview is hidden the splitter and preview are omitted and the editor takes the full width.
/// </summary>
public sealed class Workspace : Component
{
    private const double DefaultEditorRatio = 0.55;
    private const double MinEditorRatio = 0.15;
    private const double MaxEditorRatio = 0.85;

    // PointerDragSession<T> is a struct: keep it as a mutable field so Begin/move/end share state.
    private PointerDragSession<double> _drag;
    private readonly Ref<Element> _containerRef = new();
    private readonly Ref<Element> _splitterRef = new();

    protected override Node Build()
    {
        bool previewVisible = AppServices.MarkdownPreviewVisible.Value;
        double editorRatio = ClampEditorRatio(AppServices.EditorPaneRatio.Value);

        var root = new Div
        {
            Class = previewVisible ? "workspace-root" : "workspace-root workspace-preview-hidden",
            Ref = _containerRef,
        };
        var children = new NodeList(previewVisible ? 3 : 1);
        children.Add(BuildEditorPane(previewVisible, editorRatio));
        if (previewVisible)
        {
            children.Add(BuildSplitter());
            children.Add(BuildPreviewPane());
        }
        root.Children = children;
        return root;
    }

    private static Node BuildEditorPane(bool previewVisible, double editorRatio)
    {
        string style = previewVisible
            ? "flex: 0 0 " + FormatPercent(editorRatio) + "%; min-width: 0; min-height: 0; height: 100%; overflow: hidden;"
            : "flex: 1 1 auto; min-width: 0; min-height: 0; height: 100%; overflow: hidden;";
        var children = new NodeList(1);
        children.Add(new EditorHost());
        return new Div
        {
            Class = "workspace-pane workspace-pane-editor",
            Style = style,
            Children = children,
        };
    }

    private static Node BuildPreviewPane()
    {
        var closeTextChildren = new NodeList(1);
        closeTextChildren.Add(Node.From("×")!);
        var close = new Div
        {
            Class = "preview-close",
            OnClick = e =>
            {
                e.StopPropagation();
                AppServices.SetMarkdownPreview(false);
            },
            Children = Single(new Text
            {
                Class = "preview-close-text",
                Children = closeTextChildren,
            }),
        };
        var titleTextChildren = new NodeList(1);
        titleTextChildren.Add(Node.From(Localization.T("preview.title"))!);
        var headerChildren = new NodeList(2);
        headerChildren.Add(new Text
        {
            Class = "preview-title",
            Children = titleTextChildren,
        });
        headerChildren.Add(close);

        var paneChildren = new NodeList(2);
        paneChildren.Add(new Div { Class = "preview-header", Children = headerChildren });
        var scrollChildren = new NodeList(1);
        scrollChildren.Add(new MarkdownPreview());
        paneChildren.Add(new Div
        {
            Class = "preview-scroll",
            Children = scrollChildren,
        });
        return new Div
        {
            Class = "preview-pane",
            Style = "flex: 1 1 0%; min-width: 0; min-height: 0; height: 100%;",
            Children = paneChildren,
        };
    }

    private Node BuildSplitter()
    {
        var gripChildren = new NodeList(0);
        var splitter = new Div
        {
            Class = "workspace-splitter",
            Ref = _splitterRef,
            Style = "cursor: col-resize;",
            OnPointerDown = OnSplitterPointerDown,
            OnPointerMove = OnSplitterPointerMove,
            OnPointerUp = OnSplitterPointerUp,
            OnPointerCancel = OnSplitterPointerUp,
            Children = Single(new Div
            {
                Class = "workspace-splitter-grip",
                Children = gripChildren,
            }),
        };
        return splitter;
    }

    private void OnSplitterPointerDown(PointerEvent e)
    {
        if (e.Button != PointerButtons.Left)
        {
            return;
        }
        Element? target = _splitterRef.Current;
        if (target == null)
        {
            return;
        }
        e.PreventDefault();
        e.StopPropagation();
        _drag.Begin(target, e, CurrentRatio());
    }

    private void OnSplitterPointerMove(PointerEvent e)
    {
        if (!_drag.IsActiveFor(e))
        {
            return;
        }
        Element? container = _containerRef.Current;
        if (container == null)
        {
            return;
        }
        double width = container.BoundingRect.Width;
        if (width <= 0)
        {
            return;
        }
        double delta = e.Position.X - _drag.StartPosition.X;
        double ratio = ClampEditorRatio(_drag.State + delta / width);
        e.PreventDefault();
        AppServices.EditorPaneRatio.Value = ratio;
        AppServices.Preferences.EditorPaneRatio = ratio;
    }

    private void OnSplitterPointerUp(PointerEvent e)
    {
        if (!_drag.EndIfMatches(e))
        {
            return;
        }
        AppServices.Preferences.EditorPaneRatio = ClampEditorRatio(AppServices.EditorPaneRatio.Value);
        AppServices.Preferences.Save();
        e.PreventDefault();
    }

    private static double CurrentRatio()
    {
        return ClampEditorRatio(AppServices.EditorPaneRatio.Value);
    }

    private static NodeList Single(Node node)
    {
        var list = new NodeList(1);
        list.Add(node);
        return list;
    }

    private static string FormatPercent(double ratio)
    {
        return (ratio * 100.0).ToString("0.###", System.Globalization.CultureInfo.InvariantCulture);
    }

    private static double ClampEditorRatio(double ratio)
    {
        if (double.IsNaN(ratio) || ratio <= 0)
        {
            return DefaultEditorRatio;
        }
        return Math.Clamp(ratio, MinEditorRatio, MaxEditorRatio);
    }
}
