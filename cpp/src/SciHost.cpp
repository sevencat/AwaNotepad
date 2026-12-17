// Host-side globals required by the notepad4 Scintilla fork.
// Notepad4 normally provides these from its own host code; we supply the
// minimal definitions so Scintilla can be linked standalone.
#include "common.h"

HANDLE g_hDefaultHeap = nullptr;
UINT g_uSystemDPI = 96;
UINT g_DarkModeStatus = 0;
unsigned int dwUrlThreshold = 0;
WCHAR defaultTextFontName[LF_FACESIZE] = L"Consolas";

// Used by ScintillaWin::CaseMapString for custom case mapping commands
// (Notepad4 specific menu actions). Standard upper/lower case handling in
// Scintilla uses its own code paths, so these commands are not needed here.
char* EditMapTextCase(int /*menu*/, const char* /*pszText*/, size_t& /*iSelCount*/, UINT /*cpEdit*/) noexcept
{
    return nullptr;
}
