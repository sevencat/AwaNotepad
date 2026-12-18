using System;
using AwAUI.UI;

namespace AwaNotepad.Services;

/// <summary>Light/dark palette shared between the AwAUI shell and the Arc code editor.</summary>
public sealed class AppTheme
{
    public State<bool> IsDark { get; } = new(false);

    public event Action? Changed;

    public void SetDark(bool dark)
    {
        if (IsDark.Value != dark)
        {
            IsDark.Value = dark;
            Changed?.Invoke();
        }
    }

    public void Toggle() => SetDark(!IsDark.Value);
}
