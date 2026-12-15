#pragma once

#include <string>
#include <vector>
#include <memory>
#include <functional>
#include "LanguageMap.h"
#include "TextEncoding.h"

struct MonacOptionsData
{
    std::wstring fontFamily = L"Consolas";
    float fontSize = 14.0f;
    uint32_t tabSize = 4;
    bool insertSpaces = true;
    monac_wrap_mode_t wrapMode = MONAC_WRAP_OFF;
    monac_eol_mode_t eolMode = MONAC_EOL_CRLF;
    bool showLineNumbers = true;
    bool showIndentGuides = true;
    bool hasTheme = true;
};

struct StatusSnapshot
{
    std::wstring position;
    std::wstring encoding;
    std::wstring eol;
    std::wstring language;
    std::wstring mode;
    std::wstring docInfo;
    std::wstring title;
};

class DocumentManager;

class DocumentSession
{
public:
    DocumentSession(int id, int untitledNumber);
    ~DocumentSession();

    DocumentSession(const DocumentSession&) = delete;
    DocumentSession& operator=(const DocumentSession&) = delete;

    int id = 0;
    int untitledNumber = 0;
    monac_editor_t* editor = nullptr;
    HWND hwnd = nullptr;
    DocumentManager* manager = nullptr;

    std::wstring filePath;
    TextEncodingKind encoding = TextEncodingKind::Utf8;
    LineEnding lineEnding = LineEnding::CrLf;
    bool isModified = false;
    bool isReadOnly = false;
    bool isLargeFile = false;
    monac_wrap_mode_t wrapMode = MONAC_WRAP_OFF;
    bool showLineNumbers = true;
    bool showIndentGuides = true;
    LanguageInfo language;
    int cursorLine = 0;
    int cursorColumn = 0;
    bool loading = false;

    std::wstring DisplayName() const;
    std::wstring GetTextLf() const;
    void LoadText(const std::wstring& textLf, TextEncodingKind enc, LineEnding eol, const LanguageInfo& lang);
    void MarkSaved(const std::wstring& path, TextEncodingKind enc, LineEnding eol, const LanguageInfo& lang);
    void SetFilePath(const std::wstring& path);
    void ClearModified();
    void NotifyViewChanged();
    int LineCount() const;

    // Callback targets invoked by monac (via manager).
    void HandleTextChanged();
    void HandleCursorChanged(monac_pos_t pos);

    void DestroyEditor();
};

class DocumentManager
{
public:
    DocumentManager();
    ~DocumentManager();

    void Init(HWND hostHwnd);
    void Shutdown();

    DocumentSession* Active() const;
    const std::vector<std::unique_ptr<DocumentSession>>& Sessions() const { return sessions_; }
    int ActiveIndex() const { return activeIndex_; }
    int IndexOf(DocumentSession* session) const;

    DocumentSession* CreateInitialDocument();
    DocumentSession* NewDocument();

    MonacOptionsData BuildOptions(bool useWrapOverride, monac_wrap_mode_t wrapMode, LineEnding eol,
        bool lineNumbersOverride, bool showLineNumbers, bool indentOverride, bool showIndentGuides) const;
    MonacOptionsData BuildOptions(const DocumentSession& session) const;
    MonacOptionsData BuildOptions(const DocumentSession& session, monac_wrap_mode_t wrapMode, LineEnding eol,
        bool showLineNumbers, bool showIndentGuides) const;

    void ApplySessionOptions(DocumentSession* session);
    void ApplyLanguage(DocumentSession* session);
    void ApplyOptionsToAll();
    void ApplySettingsChanged();
    void ApplyThemeToAll();

    void Activate(DocumentSession* session);
    void ActivateIndex(int index);
    void CycleActive(int delta);

    std::vector<std::wstring> OpenFiles(const std::vector<std::wstring>& paths);
    DocumentSession* FindByPath(const std::wstring& path);
    void SaveSession(DocumentSession* session, const std::wstring& path);
    void ReloadSession(DocumentSession* session);
    void CloseSession(DocumentSession* session);
    void SetEncoding(DocumentSession* session, TextEncodingKind encoding);
    void SetLineEnding(DocumentSession* session, LineEnding eol);
    void NotifyViewChanged(DocumentSession* session);
    void UpdateStatus();
    std::wstring BuildTitle(const DocumentSession& s) const;

    StatusSnapshot Status;
    std::function<void()> OnChanged;
    std::function<void()> OnCursorMoved;

private:
    std::unique_ptr<DocumentSession> CreateNewSession(const std::wstring* path, const std::wstring& textLf,
        TextEncodingKind encoding, LineEnding lineEnding, const LanguageInfo& language);
    void AddSession(std::unique_ptr<DocumentSession> session, bool activate);
    void BumpAndNotify();
    void NotifyCursorChanged(DocumentSession* session);
    friend class DocumentSession;

    std::vector<std::unique_ptr<DocumentSession>> sessions_;
    HWND hostHwnd_ = nullptr;
    int activeIndex_ = -1;
    int nextId_ = 1;
    int untitledCounter_ = 0;
    std::wstring lastTitle_ = L"NotepadCpp";
};
