namespace AwaNotepad.Views;

public sealed record SettingsResult(
    string UiFontFamily,
    string EditorFontFamily,
    float FontSize,
    int TabSize,
    string Language,
    bool InsertSpaces,
    bool WordWrap,
    bool ShowLineNumbers,
    bool ShowIndentGuides,
    bool ShowToolbar,
    bool DarkTheme);
