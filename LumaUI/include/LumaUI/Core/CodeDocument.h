#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    enum class CodeLanguage
    {
        PlainText, C, Cpp, JavaScript, Html, Css, Python, Xml
    };

    // The first ten values retain the original Designer editor palette mapping.
    enum class CodeTokenKind
    {
        Text, Punctuation, Element, Attribute, Value, Comment, CData, Processing,
        Binding, Entity, Keyword, Number, Type, Operator, Count
    };

    struct CodeToken
    {
        int start = 0;
        int length = 0;
        CodeTokenKind kind = CodeTokenKind::Text;
    };

    struct CodeLine
    {
        int start = 0;
        int length = 0; // excludes CR/LF; source offsets are UTF-16 units on Windows
        int firstToken = 0;
        int tokenCount = 0;
        int scope = -1;
        int fold = -1;
        int visibleRow = -1;
        int indentColumns = 0;
        int formatDepth = 0;
        bool preserveIndent = false;
        bool significant = false;
        bool blockHeader = false;
        bool continuation = false;
    };

    struct CodeScope
    {
        int start = 0;
        int headerEnd = 0;
        int startLine = 0;
        int endLine = -1;
        int end = 0;
        int hideEndLine = -1;
        int parent = -1;
        int column = 0;
        LKT::String name;
        bool collapsed = false;
    };

    struct CodeSnapshot
    {
        LKT::String text;
        int anchor = 0;
        int caret = 0;
    };

    // Windowless, platform-independent editing and lexical model. No interpreter,
    // external process, HWND, timer, C++ template or standard-library container.
    class CodeDocument final
    {
    public:
        CodeDocument();
        ~CodeDocument();
        CodeDocument(const CodeDocument&) = delete;
        CodeDocument& operator=(const CodeDocument&) = delete;

        const LKT::String& Text() const { return m_text; }
        bool SetText(const LKT::String& text);
        void SetLanguage(CodeLanguage language);
        CodeLanguage Language() const { return m_language; }
        void SetTabSize(int size);
        int TabSize() const { return m_tabSize; }
        void SetMaxLength(int length);
        int MaxLength() const { return m_maxLength; }
        static bool ParseLanguage(const wchar_t* name, CodeLanguage& language);
        static const wchar_t* LanguageName(CodeLanguage language);

        bool ReplaceSelection(const LKT::String& text);
        void Select(int anchor, int caret, bool reveal = true);
        int Anchor() const { return m_anchor; }
        int Caret() const { return m_caret; }
        int SelectionStart() const { return m_anchor < m_caret ? m_anchor : m_caret; }
        int SelectionEnd() const { return m_anchor > m_caret ? m_anchor : m_caret; }
        LKT::String SelectedText() const;
        bool Delete(bool backwards, bool byWord = false);
        int NextPosition(int at, bool backwards, bool byWord = false) const;
        bool Undo();
        bool Redo();
        bool CanUndo() const { return m_historyIndex > 0; }
        bool CanRedo() const { return m_historyIndex + 1 < static_cast<int>(m_history.Count()); }
        void ClearUndoHistory();
        bool Indent(bool outdent);
        bool InsertNewLine();
        // Conservative lexical reindentation: retains line breaks and all
        // non-leading-whitespace bytes. Protected literal/raw-text lines stay exact.
        bool Format(LKT::String& error);
        static bool FormatDocument(const LKT::String& source, CodeLanguage language,
                                   LKT::String& output, LKT::String& error, int tabSize = 4);

        int LineCount() const { return static_cast<int>(m_lines.Count()); }
        const CodeLine* Line(int index) const;
        const CodeToken* Token(int index) const;
        int TokenCount() const { return static_cast<int>(m_tokens.Count()); }
        const CodeScope* Scope(int index) const;
        int ScopeCount() const { return static_cast<int>(m_scopes.Count()); }
        int LineFromOffset(int offset) const;
        int VisibleCount() const { return m_visibleCount; }
        int PhysicalLine(int visibleRow) const;
        int LongestColumns() const { return m_longestColumns; }
        bool ToggleFold(int line);
        void FoldAll(bool collapsed);
        void Reveal(int offset);

    private:
        bool ApplyEdit(int first, int last, const LKT::String& text, int anchor, int caret);
        void Rebuild(int editStart = -1, int removed = 0, int inserted = 0);
        void LexCode(int first, int last, CodeLanguage language, int parent, int baseDepth);
        void LexMarkup();
        void BuildPythonScopes();
        void BuildVisible();
        void AddToken(int first, int last, CodeTokenKind kind);
        int OpenScope(int first, int headerEnd, const wchar_t* name, int parent);
        void CloseScope(int index, int last);
        void ProtectLines(int first, int last, bool includeFirst = false);
        void Record();
        void ClearHistory();
        void UpdateHistorySelection();
        bool Restore(int index);
        int ClampOffset(int offset) const;
        int Column(int offset) const;
        int MaximumCharacters() const;
        bool BuildFormatted(LKT::String& output, LKT::String& error) const;

        LKT::String m_text;
        LKT::PointerArray m_lines;
        LKT::PointerArray m_tokens;
        LKT::PointerArray m_scopes;
        LKT::PointerArray m_history;
        int m_historyIndex = -1;
        int m_anchor = 0;
        int m_caret = 0;
        int* m_visible = nullptr;
        int m_visibleCount = 0;
        int m_longestColumns = 0;
        CodeLanguage m_language = CodeLanguage::PlainText;
        int m_tabSize = 4;
        int m_maxLength = 0;
        bool m_lexicalError = false;
        LKT::String m_formatError;
    };
}
