#include "common.h"
#include "Document.h"
#include "App.h"
#include "Localization.h"
#include "Preferences.h"
#include "SciLexers.h"
#include "TextCommands.h"
#include "TextEncoding.h"
#include "Theme.h"
#include "Util.h"

static void InitScintillaDefaults(HWND hwnd)
{
    InitScintillaHandle(hwnd);
    SciCall_SetCodePage(SC_CP_UTF8);
    SciCall_SetTechnology(SC_TECHNOLOGY_DIRECTWRITE);
    SciCall_SetFontQuality(SC_EFF_QUALITY_LCD_OPTIMIZED);
    SciCall_SetModEventMask(SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT);
    SciCall_SetCommandEvents(false);
    SciCall_UsePopUp(SC_POPUP_NEVER);
    SciCall_SetScrollWidthTracking(true);
    SciCall_SetEndAtLastLine(1);
    SciCall_SetPasteConvertEndings(true);
    SciCall_SetMultipleSelection(false);
}

static int LineNumberDigits(int lineCount)
{
    if (lineCount < 1) lineCount = 1;
    int digits = 1;
    for (int n = lineCount; n >= 10; n /= 10) ++digits;
    return std::max(digits, 3);
}

DocumentSession::DocumentSession(int idValue, int untitled)
    : id(idValue), untitledNumber(untitled)
{
    wrapMode = App().prefs.wordWrap ? WrapMode::Word : WrapMode::Off;
    showLineNumbers = App().prefs.showLineNumbers;
    showIndentGuides = App().prefs.showIndentGuides;
    language = langmap::PlainText();
}

DocumentSession::~DocumentSession()
{
    DestroyEditor();
}

void DocumentSession::BindSci() const
{
    if (sci != nullptr)
    {
        g_hScintilla = sci;
    }
    else if (hwnd != nullptr)
    {
        InitScintillaHandle(hwnd);
    }
}

void DocumentSession::DestroyEditor()
{
    if (hwnd != nullptr)
    {
        ::DestroyWindow(hwnd);
        hwnd = nullptr;
    }
    sci = nullptr;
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
    if (hwnd == nullptr) return 0;
    BindSci();
    return (int)SciCall_GetLineCount();
}

std::wstring DocumentSession::GetTextLf() const
{
    if (hwnd == nullptr) return L"";
    BindSci();
    Sci_Position len = SciCall_GetLength();
    if (len <= 0) return L"";
    std::string buf((size_t)len + 1, '\0');
    SciCall_GetText(len + 1, buf.data());
    buf.resize((size_t)len);
    return textfile::NormalizeToLf(util::Utf8ToWide(buf));
}

void DocumentSession::LoadText(const std::wstring& textLf, TextEncodingKind enc, LineEnding eol, const LanguageInfo& lang)
{
    encoding = enc;
    lineEnding = eol;
    language = lang;
    if (hwnd != nullptr)
    {
        BindSci();
        loading = true;
        std::wstring normalized = textfile::NormalizeToLf(textLf);
        std::string utf8 = util::WideToUtf8(normalized);
        SciCall(SCI_SETTEXT, 0, AsInteger<LPARAM>(utf8.c_str()));
        SciCall_SetSavePoint();
        SciCall_EmptyUndoBuffer();
        SciCall_SetSel(0, 0);
        SciCall_SetFirstVisibleLine(0);
        loading = false;
        marginDigits = LineNumberDigits((int)SciCall_GetLineCount());
        scilexer::UpdateLineNumberMargin(hwnd, showLineNumbers);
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
    if (hwnd != nullptr)
    {
        BindSci();
        SciCall_SetSavePoint();
    }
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

void DocumentSession::HandleCursorChanged(int line, int col)
{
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

DocumentSession* DocumentManager::FindByWindow(HWND hwnd) const
{
    for (const auto& s : sessions_)
    {
        if (s->hwnd == hwnd) return s.get();
    }
    return nullptr;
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

    if (hostHwnd_ != nullptr)
    {
        HWND hwnd = ::CreateWindowExW(0, L"Scintilla", nullptr,
            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 16, 16,
            hostHwnd_, (HMENU)(INT_PTR)session->id, _Module.GetModuleInstance(), nullptr);
        session->hwnd = hwnd;
        if (hwnd != nullptr)
        {
            InitScintillaDefaults(hwnd);
            session->sci = g_hScintilla;
        }
    }

    ApplySessionOptions(session.get());
    session->LoadText(textLf, encoding, lineEnding, language);
    ApplyLanguage(session.get());
    return session;
}

void DocumentManager::AddSession(std::unique_ptr<DocumentSession> session, bool activate)
{
    sessions_.push_back(std::move(session));
    if (activate)
    {
        activeIndex_ = (int)sessions_.size() - 1;
        if (DocumentSession* s = Active()) s->BindSci();
    }
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::ApplySessionOptions(DocumentSession* session)
{
    if (session == nullptr || session->hwnd == nullptr) return;
    session->BindSci();
    const EditorPreferences& prefs = App().prefs;
    SciCall_SetTabWidth(std::max(1, prefs.tabSize));
    SciCall_SetUseTabs(!prefs.insertSpaces);
    // The editor buffer always uses LF internally; the document line ending is
    // converted on load/save (textfile::LoadFile / SaveFile).
    SciCall_SetWrapMode(session->wrapMode == WrapMode::Word ? SC_WRAP_WORD : SC_WRAP_NONE);
    SciCall_SetEOLMode(SC_EOL_LF);
    SciCall_SetReadOnly(session->isReadOnly);
    scilexer::Apply(session->hwnd, session->language.id, session->showLineNumbers, session->showIndentGuides);
    session->marginDigits = LineNumberDigits((int)SciCall_GetLineCount());
}

void DocumentManager::ApplyLanguage(DocumentSession* session)
{
    if (session == nullptr || session->hwnd == nullptr) return;
    ApplySessionOptions(session);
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
        s->wrapMode = prefs.wordWrap ? WrapMode::Word : WrapMode::Off;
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
    if (session) session->BindSci();
    UpdateStatus();
    BumpAndNotify();
}

void DocumentManager::ActivateIndex(int index)
{
    if (index < 0 || index >= (int)sessions_.size() || index == activeIndex_) return;
    activeIndex_ = index;
    if (DocumentSession* s = Active()) s->BindSci();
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
        if (DocumentSession* s = Active()) s->BindSci();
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
    if (DocumentSession* s = Active()) s->BindSci();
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

void DocumentManager::NotifyCursorChanged(DocumentSession* session)
{
    if (session != Active()) return;
    UpdateStatus();
    if (OnCursorMoved) OnCursorMoved();
}

void DocumentManager::HandleEditorNotify(LPARAM lParam)
{
    if (lParam == 0) return;
    auto* scn = (SCNotification*)lParam;
    DocumentSession* s = FindByWindow((HWND)scn->nmhdr.hwndFrom);
    if (s == nullptr) return;
    switch (scn->nmhdr.code)
    {
    case SCN_UPDATEUI:
        if (s->hwnd != nullptr && (scn->updated & SC_UPDATE_SELECTION) != 0)
        {
            s->BindSci();
            Sci_Position pos = SciCall_GetCurrentPos();
            int line = (int)SciCall_LineFromPosition(pos);
            int col = (int)SciCall_GetColumn(pos);
            int digits = LineNumberDigits((int)SciCall_GetLineCount());
            if (s->showLineNumbers && digits != s->marginDigits)
            {
                s->marginDigits = digits;
                scilexer::UpdateLineNumberMargin(s->hwnd, true);
            }
            s->HandleCursorChanged(line, col);
        }
        break;
    case SCN_SAVEPOINTLEFT:
        if (!s->loading) s->HandleTextChanged();
        break;
    case SCN_SAVEPOINTREACHED:
        if (!s->loading && s->isModified)
        {
            s->isModified = false;
            NotifyViewChanged(s);
        }
        break;
    default:
        break;
    }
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
    std::wstring wrap = (s->wrapMode == WrapMode::Word) ? loc::T(L"status.wrap") : loc::T(L"status.noWrap");
    Status.mode = s->isReadOnly ? loc::Format(L"status.mode", { loc::T(L"status.readOnly"), wrap }) : wrap;
    Status.docInfo = s->isLargeFile ? loc::T(L"status.largeFile") : L"";
    Status.title = BuildTitle(*s);
}
