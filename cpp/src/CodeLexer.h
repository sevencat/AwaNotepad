#pragma once

#include <string>

namespace codelexer
{
    bool TryGetLexer(const std::wstring& languageId, monac_lexer_vtable_t& outVtable, void*& outUserdata);
}
