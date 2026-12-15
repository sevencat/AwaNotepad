#include "common.h"
#include "Document.h"
#include "App.h"
#include "CodeLexer.h"
#include "Localization.h"
#include "Preferences.h"
#include "TextCommands.h"
#include "TextEncoding.h"
#include "Theme.h"
#include "Util.h"

static monac_options_t MakeNativeOptions(const MonacOptionsData& o, monac_theme_t& themeCopy)
{
    monac_options_t n{};
    n.struct_size = (uint32_t)sizeof(monac_options_t);
    n.font_family = o.fontFamily.empty() ? nullptr : o.fontFamily.c_str();
    n.font_size = o.fontSize;
    n.tab_size = o.tabSize;
    n.insert_spaces = o.insertSpaces;
    n.wrap_mode = o.wrapMode;
    n.eol_mode = o.eolMode;
    n.show_line_numbers = o.showLineNumbers;
    n.show_indent_guides = o.showIndentGuides;
    themeCopy = theme::NativeTheme();
    n.theme = o.hasTheme ? &themeCopy : nullptr;
    return n;
}

static void __cdecl OnMonacTextChanged(void* userdata, monac_editor_t*, uint64_t)
{
    auto* s = static_cast<DocumentSession*>(userdata);
    if (s) s->HandleTextChanged();
}

static void __cdecl OnMonacCursorChanged(void* userdata, monac_editor_t*, monac_pos_t pos)
{
    auto* s = static_cast<DocumentSession*>(userdata);
    if (s) s->HandleCursorChanged(pos);
}

DocumentSession::DocumentSession(int idValue, int untitled)
    : id(idValue), untitledNumber(untitled)
{
    wrapMode = App().prefs.wordWrap ? MONAC_WRAP_WORD : MONAC_WRAP_OFF;
    showLineNumbers = App().prefs.showLineNumbers;
    showIndentGuides = App().prefs.showIndentGuides;
    language = langmap::PlainText();
}

DocumentSession::~DocumentSession()
{
    DestroyEditor();
}

void DocumentSession::DestroyEditor()
{
    if (editor != nullptr)
    {
        monac_destroy(editor);
        editor = nullptr;
        hwnd = nullptr;
    }
}

std::wstring DocumentSession::DisplayName() const
{
    if (filePath.empty())
    {
        return loc::Format(L"tab.untitled", { std::to_wstring(untitledNumber) });
    }
    return util::FileName(filePath);
}

int DocumentSession::LineCount() const
{
    if (editor == nullptr) return 0;
    return (int)monac_get_line_count(editor);
}

std::wstring DocumentSession::GetTextLf() const
{
    if (editor == nullptr) return L"";
    return textfile::NormalizeToLf(textcmd::GetText(editor));
}

void DocumentSession::LoadText(const std::wstring& textLf, TextEncodingKind enc, LineEnding eol, const LanguageInfo& lang)
{
    encoding = enc;
    lineEnding = eol;
    language = lang;
    if (editor != nullptr)
    {
        loading = true;
        std::wstring normalized = textfile::NormalizeToLf(textLf);
        monac_set_text(editor, normalized.c_str(), normalized.size());
        loading = false;
    }
    cursorLine = 0;
    cursorColumn = 0;
    isModified = false;
}

void DocumentSession::MarkSaved(const std::wstring& path, TextEncodingKind enc, LineEnding eol, const LanguageInfo& lang)
{
    filePath = path;
    encoding = enc;
    lineEnding = eol;
    language = lang;
    isModified = false;
}

void DocumentSession::SetFilePath(const std::wstring& path)
{
    filePath = path;
}

void DocumentSession::ClearModified()
{
    isModified = false;
}

void DocumentSession::NotifyViewChanged()
{
    if (manager) manager->NotifyViewChanged(this);
}

void DocumentSession::HandleTextChanged()
{
    if (loading) return;
    if (!isModified)
    {
        isModified = true;
        if (manager) manager->NotifyViewChanged(this);
    }
    else if (manager)
    {
        manager->NotifyViewChanged(this);
    }
}

void DocumentSession::HandleCursorChanged(monac_pos_t pos)
{
    int line = (int)pos.line;
    int col = (int)pos.col;
    if (cursorLine == line && cursorColumn == col) return;
    cursorLine = line;
    cursorColumn = col;
    if (manager) manager->NotifyCursorChanged(this);
}

DocumentManager::DocumentManager()
{
    Status.position = loc::Format(L"status.position", { L"1", L"1" });
    Status.encoding = L"UTF-8";
    Status.eol = L"CRLF";
    Status.language = loc::T(L"lang.plainText");
    Status.title = L"NotepadCpp";
}

DocumentManager::~DocumentManager()
{
    Shutdown();
}

void DocumentManager::Init(HWND hostHwnd)
{
    hostHwnd_ = hostHwnd;
}

void DocumentManager::Shutdown()
{
    for (auto& s : sessions_)
    {
        if (s) s->DestroyEditor();
    }
    sessions_.clear();
    activeIndex_ = -1;
}

DocumentSession* DocumentManager::Active() const
{
    if (activeIndex_ < 0 || activeIndex_ >= (int)sessions_.size()) return nullptr;
    return sessions_[activeIndex_].get();
}

int DocumentManager::IndexOf(DocumentSession* session) const
{
    for (size_t i = 0; i < sessions_.size(); ++i)
    {
        if (sessions_[i].get() == session) return (int)i;
    }
    return -1;
}

MonacOptionsData DocumentManager::BuildOptions(bool useWrapOverride, monac_wrap_mode_t wrapMode, LineEnding eol,
    bool lineNumbersOverride, bool showLineNumbers, bool indentOverride, bool showIndentGuides) const
{
    const EditorPreferences& prefs = App().prefs;
    MonacOptionsData o;
    o.fontFamily = prefs.fontFamily;
    o.fontSize = prefs.fontSize;
    o.tabSize = (uint32_t)std::clamp(prefs.tabSize, 1, 16);
    o.insertSpaces = prefs.insertSpaces;
    o.wrapMode = useWrapOverride ? wrapMode : (prefs.wordWrap ? MONAC_WRAP_WORD : MONAC_WRAP_OFF);
    o.eolMode = (eol == LineEnding::CrLf) ? MONAC_EOL_CRLF : MONAC_EOL_LF;
    o.showLineNumbers = lineNumbersOverride ? showLineNumbers : prefs.showLineNumbers;
    o.showIndentGuides = indentOverride ? showIndentGuides : prefs.showIndentGuides;
    o.hasTheme = true;
    return o;
}

MonacOptionsData DocumentManager::BuildOptions(const DocumentSession& session) const
{
    return BuildOptions(true, session.wrapMode, session.lineEnding, true, session.showLineNumbers, true, session.showIndentGuides);
}

MonacOptionsData DocumentManager::BuildOptions(const DocumentSession&, monac_wrap_mode_t wrapMode, LineEnding eol,
    bool showLineNumbers, bool showIndentGuides) const
{
    return BuildOptions(true, wrapMode, eol, true, showLineNumbers, true, showIndentGuides);
}

DocumentSession* DocumentManager::CreateInitialDocument()
{
    if (sessions_.empty())
    {
        auto session = CreateNewSession(nullptr, L"", TextEncodingKind::Utf8, LineEnding::CrLf, langmap::PlainText());
        DocumentSession* raw = session.get();
        AddSession(std::move(session), true);
        return raw;
    }
    return sessions_[0].get();
}

DocumentSession* DocumentManager::NewDocument()
{
    auto session = CreateNewSession(nullptr, L"", TextEncodingKind::Utf8, LineEnding::CrLf, langmap::PlainText());
    DocumentSession* raw = session.get();
    AddSession(std::move(session), true);
    return raw;
}

std::unique_ptr<DocumentSession> DocumentManager::CreateNewSession(const std::wstring* path, const std::wstring& textLf,
    TextEncodingKind encoding, LineEnding lineEnding, const LanguageInfo& language)
{
    int untitledNumber = ++untitledCounter_;
    auto session = std::make_unique<DocumentSession>(nextId_++, untitledNumber);
    session->manager = this;
    session->encoding = encoding;
    session->lineEnding = lineEnding;
    session->language = language;
    if (path != nullptr) session->filePath = *path;

    MonacOptionsData opts = BuildOptions(true, App().prefs.wordWrap ? MONAC_WRAP_WORD : MONAC_WRAP_OFF, lineEnding,
        true, App().prefs.showLineNumbers, true, App().prefs.showIndentGuides);
    monac_theme_t themeCopy{};
    monac_options_t native = MakeNativeOptions(opts, themeCopy);
    monac_editor_t* ed = monac_create(&native);
    session->editor = ed;
    if (ed != nullptr)
    {
        monac_callbacks_t cb{};
        cb.struct_size = (uint32_t)sizeof(monac_callbacks_t);
        cb.on_text_changed = &OnMonacTextChanged;
        cb.on_cursor_changed = &OnMonacCursorChanged;
        monac_set_callbacks(ed, &cb, session.get());
        if (hostHwnd_ != nullptr)
        {
            HWND hwnd = monac_attach_hwnd(ed, hostHwnd_, 0, 0, 16, 16);
            session->hwnd = hwnd;
            if (hwnd != nullptr) ::ShowWindow(hwnd, SW_HIDE);
        }
        theme::ApplyTokenStyles(ed);
    }

    ApplySessionOptions(session.get());
    session->LoadText(textLf, encoding, lineEnding, language);
    ApplyLanguage(session.get());
    theme::ApplyTokenStyles(session->editor);
    return session;
}

void DocumentManager::AddSession(std::unique_ptr<DocumentSession> session, bool activate)
{
    sessions_.push_back(std::move(session));
    if (activate)
    {
        activeIndex_ = (int)sessions_.size() - 1;
    }
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::ApplySessionOptions(DocumentSession* session)
{
    if (session == nullptr || session->editor == nullptr) return;
    MonacOptionsData opts = BuildOptions(*session);
    monac_theme_t themeCopy{};
    monac_options_t native = MakeNativeOptions(opts, themeCopy);
    monac_set_options(session->editor, &native);
    theme::ApplyTokenStyles(session->editor);
}

void DocumentManager::ApplyLanguage(DocumentSession* session)
{
    if (session == nullptr || session->editor == nullptr) return;
    if (session->language.id.empty())
    {
        monac_set_language(session->editor, nullptr);
        return;
    }
    if (session->language.builtIn)
    {
        monac_set_language(session->editor, session->language.id.c_str());
        return;
    }
    monac_lexer_vtable_t vtable{};
    void* userdata = nullptr;
    if (codelexer::TryGetLexer(session->language.id, vtable, userdata))
    {
        monac_set_custom_lexer(session->editor, &vtable, userdata);
    }
    else
    {
        monac_set_language(session->editor, nullptr);
    }
}

void DocumentManager::ApplyOptionsToAll()
{
    for (auto& s : sessions_) ApplySessionOptions(s.get());
}

void DocumentManager::ApplySettingsChanged()
{
    const EditorPreferences& prefs = App().prefs;
    for (auto& s : sessions_)
    {
        s->wrapMode = prefs.wordWrap ? MONAC_WRAP_WORD : MONAC_WRAP_OFF;
        s->showLineNumbers = prefs.showLineNumbers;
        s->showIndentGuides = prefs.showIndentGuides;
        ApplySessionOptions(s.get());
    }
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::ApplyThemeToAll()
{
    for (auto& s : sessions_)
    {
        ApplySessionOptions(s.get());
    }
}

void DocumentManager::Activate(DocumentSession* session)
{
    int index = IndexOf(session);
    if (index < 0 || index == activeIndex_) return;
    activeIndex_ = index;
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::ActivateIndex(int index)
{
    if (index < 0 || index >= (int)sessions_.size() || index == activeIndex_) return;
    activeIndex_ = index;
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::CycleActive(int delta)
{
    if (sessions_.size() <= 1) return;
    int next = (activeIndex_ + delta) % (int)sessions_.size();
    if (next < 0) next += (int)sessions_.size();
    ActivateIndex(next);
}

std::vector<std::wstring> DocumentManager::OpenFiles(const std::vector<std::wstring>& paths)
{
    std::vector<std::wstring> errors;
    bool addedRecent = false;
    for (const auto& rawPath : paths)
    {
        if (util::Trim(rawPath).empty()) continue;
        std::wstring path = util::FullPath(rawPath);
        DocumentSession* existing = FindByPath(path);
        if (existing != nullptr)
        {
            Activate(existing);
            continue;
        }
        try
        {
            LoadedText loaded = textfile::LoadFile(path);
            const LanguageInfo& language = langmap::FromPath(path);
            auto session = CreateNewSession(&path, loaded.text, loaded.encoding, loaded.lineEnding, language);
            AddSession(std::move(session), true);
            App().prefs.AddRecentFile(path);
            addedRecent = true;
        }
        catch (const util::AppError& ex)
        {
            errors.push_back(path + L": " + ex.message);
        }
        catch (const std::exception& ex)
        {
            errors.push_back(path + L": " + util::Utf8ToWide(ex.what()));
        }
    }
    if (errors.empty() && addedRecent)
    {
        App().prefs.Save();
    }
    return errors;
}

DocumentSession* DocumentManager::FindByPath(const std::wstring& path)
{
    for (auto& s : sessions_)
    {
        if (!s->filePath.empty() && util::IEquals(s->filePath, path)) return s.get();
    }
    return nullptr;
}

void DocumentManager::SaveSession(DocumentSession* session, const std::wstring& path)
{
    if (session == nullptr) return;
    std::wstring textLf = session->GetTextLf();
    textfile::SaveFile(path, textLf, session->encoding, session->lineEnding);
    const LanguageInfo& language = langmap::FromPath(path);
    bool languageChanged = !util::IEquals(language.id, session->language.id);
    session->MarkSaved(path, session->encoding, session->lineEnding, language);
    App().prefs.AddRecentFile(path);
    App().prefs.Save();
    if (languageChanged) ApplyLanguage(session);
    ApplySessionOptions(session);
    NotifyViewChanged(session);
}

void DocumentManager::ReloadSession(DocumentSession* session)
{
    if (session == nullptr || session->filePath.empty()) return;
    LoadedText loaded = textfile::LoadFile(session->filePath);
    const LanguageInfo& language = langmap::FromPath(session->filePath);
    session->LoadText(loaded.text, loaded.encoding, loaded.lineEnding, language);
    ApplySessionOptions(session);
    ApplyLanguage(session);
    NotifyViewChanged(session);
}

void DocumentManager::CloseSession(DocumentSession* session)
{
    int index = IndexOf(session);
    if (index < 0) return;
    bool wasActive = (index == activeIndex_);
    auto keep = std::move(sessions_[index]);
    sessions_.erase(sessions_.begin() + index);
    if (sessions_.empty())
    {
        activeIndex_ = -1;
        auto replacement = CreateNewSession(nullptr, L"", TextEncodingKind::Utf8, LineEnding::CrLf, langmap::PlainText());
        sessions_.push_back(std::move(replacement));
        activeIndex_ = 0;
        keep.reset();
        UpdateStatus();
        BumpAndNotify();
        return;
    }
    if (wasActive)
    {
        activeIndex_ = std::min(index, (int)sessions_.size() - 1);
    }
    else if (index < activeIndex_)
    {
        --activeIndex_;
    }
    keep.reset();
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::SetEncoding(DocumentSession* session, TextEncodingKind encoding)
{
    if (session == nullptr) return;
    session->encoding = encoding;
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::SetLineEnding(DocumentSession* session, LineEnding eol)
{
    if (session == nullptr) return;
    session->lineEnding = eol;
    ApplySessionOptions(session);
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::NotifyViewChanged(DocumentSession*)
{
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::BumpAndNotify()
{
    if (OnChanged) OnChanged();
}

// Called by DocumentSession when cursor moved.
void DocumentManager::NotifyCursorChanged(DocumentSession* session)
{
    if (session != Active()) return;
    UpdateStatus();
    if (OnCursorMoved) OnCursorMoved();
}

std::wstring DocumentManager::BuildTitle(const DocumentSession& s) const
{
    std::wstring name = s.DisplayName() + (s.isModified ? L"*" : L"");
    return name + L" - " + loc::T(L"app.name");
}

void DocumentManager::UpdateStatus()
{
    DocumentSession* s = Active();
    if (s == nullptr)
    {
        Status.position = loc::Format(L"status.position", { L"1", L"1" });
        Status.encoding.clear();
        Status.eol.clear();
        Status.language.clear();
        Status.mode.clear();
        Status.docInfo.clear();
        Status.title = L"NotepadCpp";
        return;
    }
    Status.position = loc::Format(L"status.position", { std::to_wstring(s->cursorLine + 1), std::to_wstring(s->cursorColumn + 1) });
    Status.encoding = textfile::EncodingLabel(s->encoding);
    Status.eol = textfile::EolLabel(s->lineEnding);
    Status.language = loc::LanguageDisplayName(s->language);
    std::wstring wrap = (s->wrapMode == MONAC_WRAP_WORD) ? loc::T(L"status.wrap") : loc::T(L"status.noWrap");
    Status.mode = s->isReadOnly ? loc::Format(L"status.mode", { loc::T(L"status.readOnly"), wrap }) : wrap;
    Status.docInfo = s->isLargeFile ? loc::T(L"status.largeFile") : L"";
    Status.title = BuildTitle(*s);
}
