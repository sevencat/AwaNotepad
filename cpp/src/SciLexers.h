#pragma once

#include <string>

// Scintilla lexer + style configuration (the engine is the Scintilla bundle from notepad4).
namespace scilexer
{
    // Applies the current font, theme colours, margins, indent guides and the
    // language lexer/keywords/styles to a Scintilla window.
    void Apply(HWND hwnd, const std::wstring& languageId, bool showLineNumbers, bool showIndentGuides);

    // Updates the line-number margin width for the current line count.
    void UpdateLineNumberMargin(HWND hwnd, bool showLineNumbers);
}
