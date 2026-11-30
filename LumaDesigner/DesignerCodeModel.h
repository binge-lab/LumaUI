#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

// Platform-independent source buffer, tolerant XML lexer, folding and editing.
// Character offsets are UTF-16 code units on Windows, never visible-row offsets.
enum class DesignerTokenKind
{
    Text, Punctuation, Element, Attribute, Value, Comment, CData, Processing, Binding, Entity
};

struct DesignerCodeToken
{
    int start = 0;
    int length = 0;
    DesignerTokenKind kind = DesignerTokenKind::Text;
};

struct DesignerCodeLine
{
    int start = 0;
    int length = 0; // excludes CR/LF
    int firstToken = 0;
    int tokenCount = 0;
    int scope = -1; // innermost containing XML scope; used for indentation guides
    int fold = -1;
    int visibleRow = -1;
};

struct DesignerCodeScope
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

struct DesignerCodeSnapshot
{
    LKT::String text;
    int anchor = 0;
    int caret = 0;
};

class DesignerCodeModel final
{
public:
    DesignerCodeModel();
    ~DesignerCodeModel();
    DesignerCodeModel(const DesignerCodeModel&) = delete;
    DesignerCodeModel& operator=(const DesignerCodeModel&) = delete;

    const LKT::String& Text() const { return m_text; }
    bool SetText(const LKT::String& text); // new document / accepted visual edit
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
    bool Indent(bool outdent);
    bool InsertNewLine();
    bool Format(LKT::String& error);

    int LineCount() const { return static_cast<int>(m_lines.Count()); }
    const DesignerCodeLine* Line(int index) const;
    const DesignerCodeToken* Token(int index) const;
    const DesignerCodeScope* Scope(int index) const;
    int ScopeCount() const { return static_cast<int>(m_scopes.Count()); }
    int LineFromOffset(int offset) const;
    int VisibleCount() const { return m_visibleCount; }
    int PhysicalLine(int visibleRow) const;
    int LongestColumns() const { return m_longestColumns; }
    bool ToggleFold(int line);
    void FoldAll(bool collapsed);
    void Reveal(int offset);
    static bool FormatDocument(const LKT::String& source, LKT::String& output, LKT::String& error);

private:
    bool ApplyEdit(int first, int last, const LKT::String& text, int anchor, int caret);
    void Rebuild(int editStart = -1, int removed = 0, int inserted = 0);
    void BuildVisible();
    void AddToken(int start, int end, DesignerTokenKind kind);
    void Record();
    void ClearHistory();
    void UpdateHistorySelection();
    bool Restore(int index);
    int ClampOffset(int offset) const;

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
};
