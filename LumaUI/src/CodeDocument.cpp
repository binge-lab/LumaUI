#include <LumaUI/Core/CodeDocument.h>
#include <wchar.h>
#include <wctype.h>
#include <stdlib.h>

namespace LUI
{
namespace
{
    constexpr int MaxCharacters = 4 * 1024 * 1024;
    bool NameCharacter(wchar_t ch)
    {
        return iswalnum(ch) != 0 || ch == L'_' || ch == L'$';
    }

    bool Same(const wchar_t* left, int count, const wchar_t* right, bool insensitive = false)
    {
        if (static_cast<int>(wcslen(right)) != count)
            return false;
        for (int i = 0; i < count; ++i)
            if ((insensitive ? towlower(left[i]) : left[i]) !=
                (insensitive ? towlower(right[i]) : right[i]))
                return false;
        return true;
    }

    bool At(const wchar_t* text, int at, int last, const wchar_t* needle, bool insensitive = false)
    {
        const int length = static_cast<int>(wcslen(needle));
        if (at < 0 || length > last - at)
            return false;
        for (int i = 0; i < length; ++i)
            if ((insensitive ? towlower(text[at + i]) : text[at + i]) !=
                (insensitive ? towlower(needle[i]) : needle[i]))
                return false;
        return true;
    }

    bool Word(const wchar_t* text, int count, const wchar_t* words)
    {
        const wchar_t* next = words;
        while (*next)
        {
            const wchar_t* end = wcschr(next, L'|');
            if (!end)
                end = next + wcslen(next);
            if (end - next == count && wcsncmp(text, next, static_cast<LKT::usize>(count)) == 0)
                return true;
            next = *end ? end + 1 : end;
        }
        return false;
    }

    bool IdentifierStart(wchar_t value)
    {
        return iswalpha(value) != 0 || value == L'_' || value == L'$' || value >= 0x80;
    }

    bool MarkupName(wchar_t value)
    {
        return NameCharacter(value) || value == L'-' || value == L':' || value == L'.';
    }

    bool Newline(wchar_t value)
    {
        return value == L'\r' || value == L'\n';
    }

    int AfterNewline(const wchar_t* text, int at, int last)
    {
        if (at < last && text[at] == L'\r')
            ++at;
        if (at < last && text[at] == L'\n')
            ++at;
        return at;
    }

    int DelimiterEnd(const wchar_t* text, int at, int last, const wchar_t* delimiter, bool& complete)
    {
        const int length = static_cast<int>(wcslen(delimiter));
        while (at < last)
        {
            if (At(text, at, last, delimiter))
            {
                complete = true;
                return at + length;
            }
            ++at;
        }
        complete = false;
        return last;
    }

    int QuotedEnd(const wchar_t* text, int at, int last, bool triple, bool& complete)
    {
        const wchar_t quote = text[at];
        const int count = triple ? 3 : 1;
        at += count;
        while (at < last)
        {
            if (text[at] == L'\\')
            {
                ++at;
                if (at < last)
                    at = Newline(text[at]) ? AfterNewline(text, at, last) : at + 1;
                continue;
            }
            if (text[at] == quote && (!triple || (at + 2 < last && text[at + 1] == quote && text[at + 2] == quote)))
            {
                complete = true;
                return at + count;
            }
            if (!triple && Newline(text[at]))
                break;
            ++at;
        }
        complete = false;
        return at;
    }

    int RegexEnd(const wchar_t* text, int at, int last, bool& complete)
    {
        ++at;
        bool characterClass = false;
        while (at < last && !Newline(text[at]))
        {
            if (text[at] == L'\\')
            {
                at += at + 1 < last && !Newline(text[at + 1]) ? 2 : 1;
                continue;
            }
            if (text[at] == L'[')
                characterClass = true;
            else if (text[at] == L']')
                characterClass = false;
            else if (text[at] == L'/' && !characterClass)
            {
                ++at;
                while (at < last && iswalpha(text[at]))
                    ++at;
                complete = true;
                return at;
            }
            ++at;
        }
        complete = false;
        return at;
    }

    int TemplateEnd(const wchar_t* text, int at, int last, bool& complete, int recursion);
    int PythonStringEnd(const wchar_t* text, int at, int last, bool interpolated, bool& complete, int recursion);

    int ExpressionEnd(const wchar_t* text, int at, int last, bool python, bool& complete, int recursion)
    {
        if (recursion > 64)
        {
            complete = false;
            return last;
        }
        int braces = 1;
        bool expression = true;
        while (at < last)
        {
            const wchar_t ch = text[at];
            if (ch == L'\'' || ch == L'"')
            {
                bool closed = false;
                at = python ? PythonStringEnd(text, at, last, false, closed, recursion + 1)
                            : QuotedEnd(text, at, last, false, closed);
                if (!closed)
                {
                    complete = false;
                    return at;
                }
                expression = false;
                continue;
            }
            if (!python && ch == L'`')
            {
                bool closed = false;
                at = TemplateEnd(text, at, last, closed, recursion + 1);
                if (!closed)
                {
                    complete = false;
                    return at;
                }
                expression = false;
                continue;
            }
            if ((python && ch == L'#') || (!python && At(text, at, last, L"//")))
            {
                while (at < last && !Newline(text[at]))
                    ++at;
                continue;
            }
            if (!python && At(text, at, last, L"/*"))
            {
                bool closed = false;
                at = DelimiterEnd(text, at + 2, last, L"*/", closed);
                if (!closed)
                {
                    complete = false;
                    return at;
                }
                continue;
            }
            if (!python && ch == L'/' && expression)
            {
                bool closed = false;
                const int end = RegexEnd(text, at, last, closed);
                if (closed)
                {
                    at = end;
                    expression = false;
                    continue;
                }
            }
            if (ch == L'{')
            {
                ++braces;
                expression = true;
            }
            else if (ch == L'}')
            {
                if (--braces == 0)
                {
                    complete = true;
                    return at + 1;
                }
                expression = false;
            }
            else if (IdentifierStart(ch))
            {
                const int first = at++;
                while (at < last && NameCharacter(text[at]))
                    ++at;
                expression = Word(text + first, at - first, L"return|yield|throw|case|delete|void|typeof|new|in|of|instanceof|await");
                continue;
            }
            else if (ch == L')' || ch == L']' || iswdigit(ch))
                expression = false;
            else if (!iswspace(ch))
                expression = ch != L'.';
            ++at;
        }
        complete = false;
        return last;
    }

    int TemplateEnd(const wchar_t* text, int at, int last, bool& complete, int recursion)
    {
        if (recursion > 64)
        {
            complete = false;
            return last;
        }
        ++at;
        while (at < last)
        {
            if (text[at] == L'\\')
            {
                at += at + 1 < last ? 2 : 1;
                continue;
            }
            if (text[at] == L'`')
            {
                complete = true;
                return at + 1;
            }
            if (At(text, at, last, L"${"))
            {
                bool closed = false;
                at = ExpressionEnd(text, at + 2, last, false, closed, recursion + 1);
                if (!closed)
                {
                    complete = false;
                    return at;
                }
                continue;
            }
            ++at;
        }
        complete = false;
        return last;
    }

    int PythonStringEnd(const wchar_t* text, int at, int last, bool interpolated, bool& complete, int recursion)
    {
        const wchar_t quote = text[at];
        const bool triple = at + 2 < last && text[at + 1] == quote && text[at + 2] == quote;
        if (!interpolated)
            return QuotedEnd(text, at, last, triple, complete);
        const int count = triple ? 3 : 1;
        at += count;
        while (at < last)
        {
            if (text[at] == L'\\')
            {
                ++at;
                if (at < last)
                    at = Newline(text[at]) ? AfterNewline(text, at, last) : at + 1;
                continue;
            }
            if (text[at] == quote && (!triple || (at + 2 < last && text[at + 1] == quote && text[at + 2] == quote)))
            {
                complete = true;
                return at + count;
            }
            if (text[at] == L'{')
            {
                if (at + 1 < last && text[at + 1] == L'{')
                {
                    at += 2;
                    continue;
                }
                bool closed = false;
                at = ExpressionEnd(text, at + 1, last, true, closed, recursion + 1);
                if (!closed)
                {
                    complete = false;
                    return at;
                }
                continue;
            }
            if (!triple && Newline(text[at]))
                break;
            ++at;
        }
        complete = false;
        return at;
    }

    CodeTokenKind IdentifierKind(const wchar_t* word, int count, CodeLanguage language)
    {
        const wchar_t* keywords = L"";
        const wchar_t* types = L"";
        if (language == CodeLanguage::C || language == CodeLanguage::Cpp)
        {
            keywords = L"alignas|alignof|asm|auto|break|case|catch|class|concept|const|consteval|constexpr|constinit|const_cast|continue|co_await|co_return|co_yield|decltype|default|delete|do|dynamic_cast|else|enum|explicit|export|extern|false|final|for|friend|goto|if|inline|mutable|namespace|new|noexcept|nullptr|operator|override|private|protected|public|register|reinterpret_cast|requires|restrict|return|sizeof|static|static_assert|static_cast|struct|switch|template|this|thread_local|throw|true|try|typedef|typeid|typename|union|using|virtual|volatile|while|_Alignas|_Alignof|_Atomic|_Generic|_Noreturn|_Static_assert|_Thread_local";
            types = L"bool|char|char8_t|char16_t|char32_t|double|float|int|long|short|signed|unsigned|void|wchar_t|_Bool|_Complex|_Imaginary|size_t|ptrdiff_t|int8_t|int16_t|int32_t|int64_t|uint8_t|uint16_t|uint32_t|uint64_t";
        }
        else if (language == CodeLanguage::JavaScript)
        {
            keywords = L"async|await|break|case|catch|class|const|continue|debugger|default|delete|do|else|export|extends|false|finally|for|from|function|get|if|import|in|instanceof|let|new|null|of|return|set|static|super|switch|this|throw|true|try|typeof|undefined|var|void|while|with|yield";
            types = L"Array|BigInt|Boolean|Date|Error|Function|JSON|Map|Math|Number|Object|Promise|Proxy|Reflect|RegExp|Set|String|Symbol|WeakMap|WeakSet";
        }
        else if (language == CodeLanguage::Python)
        {
            keywords = L"False|None|True|and|as|assert|async|await|break|case|class|continue|def|del|elif|else|except|finally|for|from|global|if|import|in|is|lambda|match|nonlocal|not|or|pass|raise|return|try|while|with|yield";
            types = L"bool|bytes|bytearray|complex|dict|float|frozenset|int|list|memoryview|object|range|set|slice|str|tuple|type";
        }
        else if (language == CodeLanguage::Css)
        {
            keywords = L"important|inherit|initial|unset|revert|revert-layer|none|auto|block|inline|flex|grid|absolute|relative|fixed|sticky";
            types = L"rgb|rgba|hsl|hsla|url|var|calc|min|max|clamp|linear-gradient|radial-gradient";
        }
        if (Word(word, count, keywords))
            return CodeTokenKind::Keyword;
        return Word(word, count, types) ? CodeTokenKind::Type : CodeTokenKind::Text;
    }

    int CompareScopes(const void* left, const void* right)
    {
        const CodeScope* a = *static_cast<CodeScope* const*>(left);
        const CodeScope* b = *static_cast<CodeScope* const*>(right);
        if (a->start != b->start)
            return a->start < b->start ? -1 : 1;
        if (a->end != b->end)
            return a->end > b->end ? -1 : 1;
        return 0;
    }
}

CodeDocument::CodeDocument()
{
    SetText(L"");
}

CodeDocument::~CodeDocument()
{
    for (LKT::usize i = 0; i < m_lines.Count(); ++i)
        delete static_cast<CodeLine*>(m_lines.At(i));
    for (LKT::usize i = 0; i < m_tokens.Count(); ++i)
        delete static_cast<CodeToken*>(m_tokens.At(i));
    for (LKT::usize i = 0; i < m_scopes.Count(); ++i)
        delete static_cast<CodeScope*>(m_scopes.At(i));
    delete[] m_visible;
    ClearHistory();
}

const CodeLine* CodeDocument::Line(int index) const
{
    return index < 0 ? nullptr : static_cast<CodeLine*>(m_lines.At(static_cast<LKT::usize>(index)));
}

const CodeToken* CodeDocument::Token(int index) const
{
    return index < 0 ? nullptr : static_cast<CodeToken*>(m_tokens.At(static_cast<LKT::usize>(index)));
}

const CodeScope* CodeDocument::Scope(int index) const
{
    return index < 0 ? nullptr : static_cast<CodeScope*>(m_scopes.At(static_cast<LKT::usize>(index)));
}

int CodeDocument::ClampOffset(int offset) const
{
    if (offset < 0)
        return 0;
    const int length = static_cast<int>(m_text.Length());
    if (offset > length)
        return length;
    // Never put the caret between CR/LF or a UTF-16 surrogate pair.
    if (offset > 0 && offset < length &&
        ((m_text.CStr()[offset] == L'\n' && m_text.CStr()[offset - 1] == L'\r') ||
         (m_text.CStr()[offset] >= 0xDC00 && m_text.CStr()[offset] <= 0xDFFF &&
          m_text.CStr()[offset - 1] >= 0xD800 && m_text.CStr()[offset - 1] <= 0xDBFF)))
        --offset;
    return offset;
}

int CodeDocument::LineFromOffset(int offset) const
{
    offset = ClampOffset(offset);
    int low = 0;
    int high = LineCount();
    while (low + 1 < high)
    {
        const int middle = (low + high) / 2;
        if (Line(middle)->start <= offset)
            low = middle;
        else
            high = middle;
    }
    return low;
}

void CodeDocument::AddToken(int first, int last, CodeTokenKind kind)
{
    while (first < last)
    {
        const int lineIndex = LineFromOffset(first);
        CodeLine* line = static_cast<CodeLine*>(m_lines.At(static_cast<LKT::usize>(lineIndex)));
        const int lineEnd = line->start + line->length;
        const int end = last < lineEnd ? last : lineEnd;
        if (end > first)
        {
            CodeToken* token = new CodeToken();
            token->start = first;
            token->length = end - first;
            token->kind = kind;
            if (!line->tokenCount)
                line->firstToken = static_cast<int>(m_tokens.Count());
            ++line->tokenCount;
            m_tokens.Add(token);
        }
        if (last <= lineEnd || lineIndex + 1 >= LineCount())
            break;
        first = Line(lineIndex + 1)->start;
    }
}

void CodeDocument::BuildVisible()
{
    delete[] m_visible;
    m_visible = new int[static_cast<LKT::usize>(LineCount())];
    m_visibleCount = 0;
    int hideThrough = -1;
    for (int row = 0; row < LineCount(); ++row)
    {
        CodeLine* line = static_cast<CodeLine*>(m_lines.At(row));
        line->visibleRow = -1;
        if (row <= hideThrough)
            continue;
        line->visibleRow = m_visibleCount;
        m_visible[m_visibleCount++] = row;
        const CodeScope* scope = Scope(line->fold);
        if (scope && scope->collapsed)
            hideThrough = scope->hideEndLine;
    }
}

int CodeDocument::PhysicalLine(int visibleRow) const
{
    return visibleRow >= 0 && visibleRow < m_visibleCount ? m_visible[visibleRow] : -1;
}

bool CodeDocument::ToggleFold(int row)
{
    const CodeLine* line = Line(row);
    if (!line || line->fold < 0)
        return false;
    CodeScope* scope = static_cast<CodeScope*>(m_scopes.At(line->fold));
    scope->collapsed = !scope->collapsed;
    if (scope->collapsed)
    {
        const int first = Line(scope->startLine + 1)->start;
        const bool following = scope->hideEndLine + 1 < LineCount();
        const int last = following ? Line(scope->hideEndLine + 1)->start : static_cast<int>(m_text.Length());
        const bool caretHidden = m_caret >= first && (following ? m_caret < last : m_caret <= last);
        const bool anchorHidden = m_anchor >= first && (following ? m_anchor < last : m_anchor <= last);
        if (caretHidden || anchorHidden)
            m_anchor = m_caret = line->start + line->length;
    }
    BuildVisible();
    UpdateHistorySelection();
    return true;
}

void CodeDocument::FoldAll(bool collapsed)
{
    for (int i = 0; i < ScopeCount(); ++i)
    {
        CodeScope* scope = static_cast<CodeScope*>(m_scopes.At(i));
        scope->collapsed = collapsed && scope->hideEndLine > scope->startLine;
    }
    BuildVisible();
    if (collapsed)
        m_anchor = m_caret = 0;
    UpdateHistorySelection();
}

void CodeDocument::Reveal(int offset)
{
    const int line = LineFromOffset(offset);
    bool changed = false;
    for (int i = 0; i < ScopeCount(); ++i)
    {
        CodeScope* scope = static_cast<CodeScope*>(m_scopes.At(i));
        if (scope->collapsed && line > scope->startLine && line <= scope->hideEndLine)
        {
            scope->collapsed = false;
            changed = true;
        }
    }
    if (changed)
        BuildVisible();
}

void CodeDocument::ClearHistory()
{
    for (LKT::usize i = 0; i < m_history.Count(); ++i)
        delete static_cast<CodeSnapshot*>(m_history.At(i));
    m_history.Clear();
    m_historyIndex = -1;
}

void CodeDocument::UpdateHistorySelection()
{
    CodeSnapshot* current = m_historyIndex < 0 ? nullptr :
        static_cast<CodeSnapshot*>(m_history.At(m_historyIndex));
    if (current)
    {
        current->anchor = m_anchor;
        current->caret = m_caret;
    }
}

void CodeDocument::Record()
{
    while (static_cast<int>(m_history.Count()) > m_historyIndex + 1)
    {
        delete static_cast<CodeSnapshot*>(m_history.At(m_history.Count() - 1));
        m_history.RemoveAt(m_history.Count() - 1);
    }
    CodeSnapshot* snapshot = new CodeSnapshot();
    snapshot->text = m_text;
    snapshot->anchor = m_anchor;
    snapshot->caret = m_caret;
    m_history.Add(snapshot);
    LKT::usize characters = 0;
    for (LKT::usize i = 0; i < m_history.Count(); ++i)
        characters += static_cast<CodeSnapshot*>(m_history.At(i))->text.Length();
    while (m_history.Count() > 2 && (m_history.Count() > 64 || characters > 16u * 1024u * 1024u))
    {
        CodeSnapshot* first = static_cast<CodeSnapshot*>(m_history.At(0));
        characters -= first->text.Length();
        delete first;
        m_history.RemoveAt(0);
    }
    m_historyIndex = static_cast<int>(m_history.Count()) - 1;
}

bool CodeDocument::SetText(const LKT::String& text)
{
    if (text.Length() > static_cast<LKT::usize>(MaximumCharacters()))
        return false;
    const LKT::String safe(text);
    m_text = safe;
    m_anchor = m_caret = 0;
    ClearHistory();
    Rebuild();
    Record();
    return true;
}

void CodeDocument::Select(int anchor, int caret, bool reveal)
{
    m_anchor = ClampOffset(anchor);
    m_caret = ClampOffset(caret);
    if (reveal)
    {
        Reveal(m_anchor);
        Reveal(m_caret);
    }
    UpdateHistorySelection();
}

LKT::String CodeDocument::SelectedText() const
{
    return m_text.SubString(SelectionStart(), SelectionEnd() - SelectionStart());
}

bool CodeDocument::ApplyEdit(int first, int last, const LKT::String& text, int anchor, int caret)
{
    const int count = last - first;
    if (first < 0 || last < first || last > static_cast<int>(m_text.Length()))
        return false;
    const LKT::usize newLength = m_text.Length() - static_cast<LKT::usize>(count) + text.Length();
    // Lowering MaxLength never silently truncates existing data. Shrinking or
    // replacing within an already oversized document remains possible.
    if (newLength > MaxCharacters || (newLength > static_cast<LKT::usize>(MaximumCharacters()) &&
        newLength > m_text.Length()))
        return false;
    if (m_text.SubString(first, count) == text)
        return false;
    UpdateHistorySelection();
    LKT::String replacement;
    replacement.Reserve(m_text.Length() - count + text.Length());
    replacement.Append(m_text.CStr(), static_cast<LKT::usize>(first));
    replacement.Append(text);
    replacement.Append(m_text.CStr() + last, m_text.Length() - static_cast<LKT::usize>(last));
    m_text = replacement;
    m_anchor = ClampOffset(anchor);
    m_caret = ClampOffset(caret);
    Rebuild(first, count, static_cast<int>(text.Length()));
    Reveal(m_caret);
    Record();
    return true;
}

bool CodeDocument::ReplaceSelection(const LKT::String& text)
{
    const int end = SelectionStart() + static_cast<int>(text.Length());
    return ApplyEdit(SelectionStart(), SelectionEnd(), text, end, end);
}

int CodeDocument::NextPosition(int at, bool backwards, bool byWord) const
{
    at = ClampOffset(at);
    const wchar_t* text = m_text.CStr();
    const int length = static_cast<int>(m_text.Length());
    if (backwards)
    {
        if (!at)
            return 0;
        --at;
        if (byWord)
        {
            while (at > 0 && iswspace(text[at]))
                --at;
            while (at > 0 && NameCharacter(text[at]) && NameCharacter(text[at - 1]))
                --at;
        }
        return ClampOffset(at);
    }
    if (at >= length)
        return length;
    ++at;
    if (at < length && ((text[at] == L'\n' && text[at - 1] == L'\r') ||
        (text[at] >= 0xDC00 && text[at] <= 0xDFFF && text[at - 1] >= 0xD800 && text[at - 1] <= 0xDBFF)))
        ++at;
    if (byWord)
    {
        while (at < length && NameCharacter(text[at]) && NameCharacter(text[at - 1]))
            ++at;
        while (at < length && iswspace(text[at]))
            ++at;
    }
    return at;
}

bool CodeDocument::Delete(bool backwards, bool byWord)
{
    if (m_anchor != m_caret)
        return ReplaceSelection(L"");
    const int next = NextPosition(m_caret, backwards, byWord);
    const int first = next < m_caret ? next : m_caret;
    const int last = next > m_caret ? next : m_caret;
    return ApplyEdit(first, last, L"", first, first);
}

bool CodeDocument::Restore(int index)
{
    const CodeSnapshot* snapshot = index < 0 ? nullptr : static_cast<CodeSnapshot*>(m_history.At(index));
    if (!snapshot)
        return false;
    m_text = snapshot->text;
    m_anchor = snapshot->anchor;
    m_caret = snapshot->caret;
    m_historyIndex = index;
    Rebuild();
    return true;
}

bool CodeDocument::Undo()
{
    return CanUndo() && Restore(m_historyIndex - 1);
}

bool CodeDocument::Redo()
{
    return CanRedo() && Restore(m_historyIndex + 1);
}

void CodeDocument::ClearUndoHistory()
{
    ClearHistory();
    Record();
}

int CodeDocument::MaximumCharacters() const
{
    return m_maxLength > 0 && m_maxLength < MaxCharacters ? m_maxLength : MaxCharacters;
}

void CodeDocument::SetMaxLength(int length)
{
    m_maxLength = length > 0 ? length : 0;
}

void CodeDocument::SetTabSize(int size)
{
    const int next = size < 1 ? 1 : (size > 16 ? 16 : size);
    if (next == m_tabSize)
        return;
    m_tabSize = next;
    Rebuild(0, 0, 0);
}

void CodeDocument::SetLanguage(CodeLanguage language)
{
    if (static_cast<int>(language) < 0 || language > CodeLanguage::Xml || language == m_language)
        return;
    m_language = language;
    Rebuild();
    Reveal(m_caret);
}

bool CodeDocument::ParseLanguage(const wchar_t* name, CodeLanguage& language)
{
    if (!name)
        return false;
    const int length = static_cast<int>(wcslen(name));
    if (Same(name, length, L"PlainText", true) || Same(name, length, L"Text", true) ||
        Same(name, length, L"None", true) || !length)
        language = CodeLanguage::PlainText;
    else if (Same(name, length, L"C", true))
        language = CodeLanguage::C;
    else if (Same(name, length, L"C++", true) || Same(name, length, L"Cpp", true) || Same(name, length, L"Cxx", true))
        language = CodeLanguage::Cpp;
    else if (Same(name, length, L"JavaScript", true) || Same(name, length, L"JS", true))
        language = CodeLanguage::JavaScript;
    else if (Same(name, length, L"HTML", true) || Same(name, length, L"HTM", true))
        language = CodeLanguage::Html;
    else if (Same(name, length, L"CSS", true))
        language = CodeLanguage::Css;
    else if (Same(name, length, L"Python", true) || Same(name, length, L"Py", true))
        language = CodeLanguage::Python;
    else if (Same(name, length, L"XML", true) || Same(name, length, L"XAML", true))
        language = CodeLanguage::Xml;
    else
        return false;
    return true;
}

const wchar_t* CodeDocument::LanguageName(CodeLanguage language)
{
    switch (language)
    {
    case CodeLanguage::C: return L"C";
    case CodeLanguage::Cpp: return L"C++";
    case CodeLanguage::JavaScript: return L"JavaScript";
    case CodeLanguage::Html: return L"HTML";
    case CodeLanguage::Css: return L"CSS";
    case CodeLanguage::Python: return L"Python";
    case CodeLanguage::Xml: return L"XML";
    default: return L"PlainText";
    }
}

int CodeDocument::Column(int offset) const
{
    const CodeLine* line = Line(LineFromOffset(offset));
    int columns = 0;
    for (int p = line ? line->start : 0; p < offset; ++p)
        columns += m_text.CStr()[p] == L'\t' ? m_tabSize - columns % m_tabSize : 1;
    return columns;
}

int CodeDocument::OpenScope(int first, int headerEnd, const wchar_t* name, int parent)
{
    CodeScope* scope = new CodeScope();
    scope->start = first;
    scope->headerEnd = headerEnd;
    scope->startLine = LineFromOffset(first);
    scope->end = static_cast<int>(m_text.Length());
    scope->column = Column(first);
    scope->name = name;
    scope->parent = parent;
    const int index = ScopeCount();
    m_scopes.Add(scope);
    return index;
}

void CodeDocument::CloseScope(int index, int last)
{
    CodeScope* scope = index < 0 ? nullptr : static_cast<CodeScope*>(m_scopes.At(index));
    if (!scope)
        return;
    scope->end = last;
    scope->endLine = LineFromOffset(last > scope->start ? last - 1 : last);
}

void CodeDocument::ProtectLines(int first, int last, bool includeFirst)
{
    const int begin = LineFromOffset(first) + (includeFirst ? 0 : 1);
    const int end = LineFromOffset(last > first ? last - 1 : first);
    for (int row = begin; row <= end; ++row)
        static_cast<CodeLine*>(m_lines.At(row))->preserveIndent = true;
}

void CodeDocument::Rebuild(int editStart, int removed, int inserted)
{
    LKT::PointerArray oldScopes;
    oldScopes.Swap(m_scopes);
    for (LKT::usize i = 0; i < m_lines.Count(); ++i)
        delete static_cast<CodeLine*>(m_lines.At(i));
    for (LKT::usize i = 0; i < m_tokens.Count(); ++i)
        delete static_cast<CodeToken*>(m_tokens.At(i));
    m_lines.Clear();
    m_tokens.Clear();
    m_lexicalError = false;
    m_formatError.Clear();
    const int length = static_cast<int>(m_text.Length());
    const wchar_t* text = m_text.CStr();
    int position = 0;
    m_longestColumns = 0;
    do
    {
        CodeLine* line = new CodeLine();
        line->start = position;
        int columns = 0;
        bool leading = true;
        while (position < length && !Newline(text[position]))
        {
            const wchar_t ch = text[position];
            columns += ch == L'\t' ? m_tabSize - columns % m_tabSize : (ch >= 0x2E80 ? 2 : 1);
            if (leading && (ch == L' ' || ch == L'\t'))
            {
                const int tab = m_language == CodeLanguage::Python ? 8 : m_tabSize;
                line->indentColumns += ch == L'\t' ? tab - line->indentColumns % tab : 1;
            }
            else
                leading = false;
            ++position;
        }
        line->length = position - line->start;
        m_lines.Add(line);
        if (columns > m_longestColumns)
            m_longestColumns = columns;
        if (position >= length)
            break;
        position = AfterNewline(text, position, length);
    } while (position <= length);

    if (m_language == CodeLanguage::Html || m_language == CodeLanguage::Xml)
        LexMarkup();
    else if (m_language != CodeLanguage::PlainText)
    {
        LexCode(0, length, m_language, -1, 0);
        if (m_language == CodeLanguage::Python)
            BuildPythonScopes();
    }

    // Python indentation and embedded-language scopes are merged by source order.
    // Reconstruct parents from containment, never retain indexes from before sorting.
    const int scopeCount = ScopeCount();
    CodeScope** ordered = scopeCount ? new CodeScope*[scopeCount] : nullptr;
    int* stack = scopeCount ? new int[scopeCount] : nullptr;
    for (int i = 0; i < scopeCount; ++i)
        ordered[i] = static_cast<CodeScope*>(m_scopes.At(i));
    if (scopeCount > 1)
        qsort(ordered, static_cast<LKT::usize>(scopeCount), sizeof(CodeScope*), CompareScopes);
    int depth = 0;
    for (int i = 0; i < scopeCount; ++i)
    {
        CodeScope* scope = ordered[i];
        m_scopes.SetAt(i, scope);
        while (depth && (scope->start >= ordered[stack[depth - 1]]->end || scope->end > ordered[stack[depth - 1]]->end))
            --depth;
        scope->parent = depth ? stack[depth - 1] : -1;
        stack[depth++] = i;
    }
    delete[] stack;
    delete[] ordered;

    int scopeCursor = 0;
    int current = -1;
    for (int row = 0; row < LineCount(); ++row)
    {
        while (scopeCursor < ScopeCount() && Scope(scopeCursor)->startLine < row)
        {
            const CodeScope* scope = Scope(scopeCursor);
            if (scope->endLine >= row || scope->endLine < 0)
                current = scopeCursor;
            ++scopeCursor;
        }
        while (current >= 0 && Scope(current)->endLine >= 0 && Scope(current)->endLine < row)
            current = Scope(current)->parent;
        static_cast<CodeLine*>(m_lines.At(row))->scope = current;
    }
    LKT::usize oldCursor = 0;
    for (int i = 0; i < ScopeCount(); ++i)
    {
        CodeScope* scope = static_cast<CodeScope*>(m_scopes.At(i));
        if (scope->endLine <= scope->startLine)
            continue;
        scope->hideEndLine = scope->endLine;
        const CodeLine* tail = Line(scope->endLine);
        for (int offset = scope->end; offset < tail->start + tail->length; ++offset)
            if (!iswspace(text[offset]))
            {
                scope->hideEndLine = scope->endLine - 1;
                break;
            }
        if (scope->hideEndLine <= scope->startLine)
            continue;
        CodeLine* header = static_cast<CodeLine*>(m_lines.At(scope->startLine));
        if (header->fold < 0 || Scope(header->fold)->hideEndLine < scope->hideEndLine)
            header->fold = i;
        while (editStart >= 0 && oldCursor < oldScopes.Count())
        {
            const CodeScope* old = static_cast<CodeScope*>(oldScopes.At(oldCursor));
            int shifted = old->start;
            if (editStart + removed <= old->start)
                shifted += inserted - removed;
            else if (editStart < old->headerEnd)
            {
                ++oldCursor;
                continue;
            }
            if (shifted > scope->start)
                break;
            ++oldCursor;
            if (shifted == scope->start && scope->name == old->name)
                scope->collapsed = old->collapsed;
        }
    }
    for (LKT::usize i = 0; i < oldScopes.Count(); ++i)
        delete static_cast<CodeScope*>(oldScopes.At(i));
    BuildVisible();
}

void CodeDocument::LexCode(int first, int last, CodeLanguage language, int parent, int baseDepth)
{
    const wchar_t* text = m_text.CStr();
    int stack[1024]{};
    bool controls[1024]{};
    int depth = 0;
    int position = first;
    bool expression = true;
    bool controlWord = false;
    bool explicitContinuation = false;
    int previousRow = -1;
    int logicalRow = LineFromOffset(first);
    while (position < last)
    {
        const int row = LineFromOffset(position);
        CodeLine* line = static_cast<CodeLine*>(m_lines.At(row));
        if (row != previousRow)
        {
            line->formatDepth = baseDepth + depth;
            line->continuation = language == CodeLanguage::Python && (depth > 0 || explicitContinuation);
            if (language == CodeLanguage::Python && !line->continuation)
                logicalRow = row;
            explicitContinuation = false;
            previousRow = row;
        }
        const int begin = position;
        const wchar_t ch = text[position];
        if (iswspace(ch) || ch == 0xFEFF)
        {
            ++position;
            continue;
        }
        const bool cpp = language == CodeLanguage::C || language == CodeLanguage::Cpp;
        const bool python = language == CodeLanguage::Python;
        const bool javascript = language == CodeLanguage::JavaScript;
        const bool css = language == CodeLanguage::Css;
        if ((cpp && ch == L'#' && !line->significant) ||
            (javascript && position == 0 && At(text, position, last, L"#!")))
        {
            do
            {
                while (position < last && !Newline(text[position]))
                    ++position;
                if (position > begin && text[position - 1] == L'\\' && position < last)
                    position = AfterNewline(text, position, last);
                else
                    break;
            } while (position < last);
            AddToken(begin, position, CodeTokenKind::Processing);
            ProtectLines(begin, position, true);
            if (LineFromOffset(position > begin ? position - 1 : begin) > row)
            {
                const int scope = OpenScope(begin, begin + 1, L"#directive", depth ? stack[depth - 1] : parent);
                CloseScope(scope, position);
            }
            continue;
        }
        if ((python && ch == L'#') || (!python && !css && At(text, position, last, L"//")))
        {
            do
            {
                while (position < last && !Newline(text[position]))
                    ++position;
                if (cpp && position > begin && text[position - 1] == L'\\' && position < last)
                    position = AfterNewline(text, position, last);
                else
                    break;
            } while (position < last);
            AddToken(begin, position, CodeTokenKind::Comment);
            ProtectLines(begin, position);
            continue;
        }
        if (!python && At(text, position, last, L"/*"))
        {
            bool closed = false;
            position = DelimiterEnd(text, position + 2, last, L"*/", closed);
            AddToken(begin, position, CodeTokenKind::Comment);
            ProtectLines(begin, position);
            m_lexicalError = m_lexicalError || !closed;
            if (LineFromOffset(position > begin ? position - 1 : begin) > row)
            {
                const int scope = OpenScope(begin, begin + 2, L"#comment", depth ? stack[depth - 1] : parent);
                CloseScope(scope, position);
            }
            continue;
        }
        if (!line->significant)
        {
            const bool closing = ch == L'}' || ch == L']' || ch == L')';
            line->formatDepth = baseDepth + depth - ((closing && depth) ? 1 : 0);
        }
        line->significant = true;
        line->blockHeader = false;
        if (python && logicalRow != row)
            static_cast<CodeLine*>(m_lines.At(logicalRow))->blockHeader = false;

        // C++ raw delimiters have at most sixteen characters. Include the encoding prefix.
        int raw = -1;
        if (language == CodeLanguage::Cpp)
        {
            if (At(text, position, last, L"R\"")) raw = position;
            else if (At(text, position, last, L"u8R\"")) raw = position + 2;
            else if (At(text, position, last, L"uR\"") || At(text, position, last, L"UR\"") ||
                     At(text, position, last, L"LR\"")) raw = position + 1;
        }
        if (raw >= 0)
        {
            int open = raw + 2;
            while (open < last && open - raw - 2 <= 16 && text[open] != L'(' &&
                   text[open] != L')' && text[open] != L'\\' && !iswspace(text[open]))
                ++open;
            bool closed = false;
            if (open < last && text[open] == L'(' && open - raw - 2 <= 16)
            {
                const int delimiterLength = open - raw - 2;
                position = open + 1;
                while (position < last)
                {
                    if (text[position] == L')' && position + delimiterLength + 1 < last &&
                        wcsncmp(text + position + 1, text + raw + 2, static_cast<LKT::usize>(delimiterLength)) == 0 &&
                        text[position + delimiterLength + 1] == L'"')
                    {
                        position += delimiterLength + 2;
                        closed = true;
                        break;
                    }
                    ++position;
                }
            }
            else
                position = last;
            AddToken(begin, position, CodeTokenKind::Value);
            ProtectLines(begin, position);
            m_lexicalError = m_lexicalError || !closed;
            if (LineFromOffset(position > begin ? position - 1 : begin) > row)
            {
                const int scope = OpenScope(begin, open + 1, L"#string", depth ? stack[depth - 1] : parent);
                CloseScope(scope, position);
            }
            expression = false;
            continue;
        }

        int quoteAt = position;
        bool interpolated = false;
        if (python && IdentifierStart(ch))
        {
            int end = position;
            while (end < last && end - position < 3 && iswalpha(text[end]))
                ++end;
            if (end < last && (text[end] == L'\'' || text[end] == L'"'))
            {
                wchar_t prefix[4]{};
                for (int i = position; i < end; ++i)
                    prefix[i - position] = static_cast<wchar_t>(towlower(text[i]));
                if (Word(prefix, end - position, L"r|u|b|f|fr|rf|br|rb"))
                {
                    quoteAt = end;
                    interpolated = wcschr(prefix, L'f') != nullptr;
                }
            }
        }
        if (text[quoteAt] == L'\'' || text[quoteAt] == L'"' || (javascript && ch == L'`'))
        {
            bool closed = false;
            position = javascript && ch == L'`' ? TemplateEnd(text, position, last, closed, 0) :
                (python ? PythonStringEnd(text, quoteAt, last, interpolated, closed, 0)
                        : QuotedEnd(text, quoteAt, last, false, closed));
            if (position <= begin)
                position = begin + 1;
            AddToken(begin, position, CodeTokenKind::Value);
            ProtectLines(begin, position);
            m_lexicalError = m_lexicalError || !closed;
            if (LineFromOffset(position > begin ? position - 1 : begin) > row)
            {
                const int scope = OpenScope(begin, quoteAt + 1, L"#string", depth ? stack[depth - 1] : parent);
                CloseScope(scope, position);
            }
            expression = false;
            continue;
        }
        if (javascript && ch == L'/' && expression)
        {
            bool closed = false;
            const int end = RegexEnd(text, position, last, closed);
            if (closed)
            {
                position = end;
                AddToken(begin, position, CodeTokenKind::Value);
                expression = false;
                continue;
            }
        }
        if (python && ch == L'@' && !line->continuation)
        {
            ++position;
            while (position < last && (NameCharacter(text[position]) || text[position] == L'.'))
                ++position;
            AddToken(begin, position, CodeTokenKind::Processing);
            expression = false;
            continue;
        }
        if (css && ch == L'#')
        {
            int end = position + 1;
            while (end < last && iswxdigit(text[end]))
                ++end;
            const int digits = end - position - 1;
            if ((digits == 3 || digits == 4 || digits == 6 || digits == 8) &&
                (end == last || !NameCharacter(text[end])))
            {
                AddToken(position, end, CodeTokenKind::Number);
                position = end;
                continue;
            }
        }
        if (IdentifierStart(ch) || (css && (ch == L'-' || ch == L'@')))
        {
            ++position;
            while (position < last && (NameCharacter(text[position]) || (css && text[position] == L'-')))
                ++position;
            CodeTokenKind kind = css && ch == L'@' ? CodeTokenKind::Processing :
                                 IdentifierKind(text + begin, position - begin, language);
            if (css && kind == CodeTokenKind::Text)
            {
                int next = position;
                while (next < last && (text[next] == L' ' || text[next] == L'\t'))
                    ++next;
                if (next < last && text[next] == L':' && depth > 0)
                    kind = CodeTokenKind::Attribute;
                else if (!depth || (begin > first && (text[begin - 1] == L'.' || text[begin - 1] == L'#')))
                    kind = CodeTokenKind::Element;
            }
            AddToken(begin, position, kind);
            if (css && Same(text + begin, position - begin, L"url", true))
            {
                int open = position;
                while (open < last && iswspace(text[open]))
                    ++open;
                if (open < last && text[open] == L'(')
                {
                    AddToken(open, open + 1, CodeTokenKind::Punctuation);
                    const int content = open + 1;
                    position = content;
                    bool closed = false;
                    while (position < last)
                    {
                        if (text[position] == L'\\')
                            position += position + 1 < last ? 2 : 1;
                        else if (text[position] == L'\'' || text[position] == L'"')
                        {
                            bool quoteClosed = false;
                            position = QuotedEnd(text, position, last, false, quoteClosed);
                            if (!quoteClosed)
                            {
                                m_lexicalError = true;
                                break;
                            }
                        }
                        else if (text[position] == L')')
                        {
                            closed = true;
                            break;
                        }
                        else
                            ++position;
                    }
                    AddToken(content, position, CodeTokenKind::Value);
                    ProtectLines(content, position);
                    if (closed)
                    {
                        AddToken(position, position + 1, CodeTokenKind::Punctuation);
                        ++position;
                    }
                    else
                        m_lexicalError = true;
                    expression = false;
                    continue;
                }
            }
            controlWord = javascript && Word(text + begin, position - begin, L"if|while|for|with|switch|catch");
            expression = javascript && Word(text + begin, position - begin,
                L"return|yield|throw|case|delete|void|typeof|new|in|of|instanceof|await|else|do");
            continue;
        }
        if (iswdigit(ch) || (ch == L'.' && position + 1 < last && iswdigit(text[position + 1])))
        {
            ++position;
            while (position < last)
            {
                const wchar_t digit = text[position];
                if (iswalnum(digit) || digit == L'_' || digit == L'.' ||
                    (cpp && digit == L'\'') || ((digit == L'+' || digit == L'-') &&
                    (text[position - 1] == L'e' || text[position - 1] == L'E' ||
                     text[position - 1] == L'p' || text[position - 1] == L'P')))
                    ++position;
                else
                    break;
            }
            AddToken(begin, position, CodeTokenKind::Number);
            expression = false;
            continue;
        }
        if (ch == L'{' || ch == L'[' || ch == L'(')
        {
            if (depth < 1024)
            {
                wchar_t name[2]{ch, 0};
                const int scope = OpenScope(begin, begin + 1, name, depth ? stack[depth - 1] : parent);
                stack[depth] = scope;
                controls[depth] = ch == L'(' && controlWord;
                ++depth;
            }
            else
                m_lexicalError = true;
            controlWord = false;
            expression = true;
        }
        else if (ch == L'}' || ch == L']' || ch == L')')
        {
            const wchar_t open = ch == L'}' ? L'{' : (ch == L']' ? L'[' : L'(');
            if (depth && Scope(stack[depth - 1])->name.CStr()[0] == open)
            {
                --depth;
                expression = ch == L'}' || controls[depth];
                CloseScope(stack[depth], position + 1);
            }
            else
                m_lexicalError = true;
        }
        else
        {
            expression = ch != L'.';
            if (python && ch == L':' && depth == 0)
            {
                line->blockHeader = true;
                static_cast<CodeLine*>(m_lines.At(logicalRow))->blockHeader = true;
            }
            if (python && ch == L'\\' && position + 1 < last && Newline(text[position + 1]))
                explicitContinuation = true;
            if (cpp && ch == L'\\' && position + 1 < last && Newline(text[position + 1]))
            {
                const int following = AfterNewline(text, position + 1, last);
                if (following < last)
                    static_cast<CodeLine*>(m_lines.At(LineFromOffset(following)))->preserveIndent = true;
            }
        }
        AddToken(position, position + 1,
            ch == L'{' || ch == L'}' || ch == L'[' || ch == L']' || ch == L'(' || ch == L')' ||
            ch == L',' || ch == L';' || ch == L':' ? CodeTokenKind::Punctuation : CodeTokenKind::Operator);
        ++position;
    }
    if (depth)
        m_lexicalError = true;
}

void CodeDocument::LexMarkup()
{
    const wchar_t* text = m_text.CStr();
    const int length = static_cast<int>(m_text.Length());
    const bool html = m_language == CodeLanguage::Html;
    int stack[1024]{};
    bool preserve[1024]{};
    int depth = 0;
    int position = 0;
    while (position < length)
    {
        const int begin = position;
        const int row = LineFromOffset(position);
        CodeLine* line = static_cast<CodeLine*>(m_lines.At(row));
        if (depth && preserve[depth - 1])
            line->preserveIndent = true;
        if (At(text, position, length, L"<!--") || At(text, position, length, L"<![CDATA[") ||
            At(text, position, length, L"<?"))
        {
            const bool comment = At(text, position, length, L"<!--");
            const bool data = At(text, position, length, L"<![CDATA[");
            bool closed = false;
            position = DelimiterEnd(text, position + (comment ? 4 : (data ? 9 : 2)), length,
                                    comment ? L"-->" : (data ? L"]]>" : L"?>"), closed);
            AddToken(begin, position, comment ? CodeTokenKind::Comment :
                (data ? CodeTokenKind::CData : CodeTokenKind::Processing));
            if (!line->significant)
                line->formatDepth = depth;
            line->significant = true;
            ProtectLines(begin, position, data);
            m_lexicalError = m_lexicalError || !closed;
            if (LineFromOffset(position > begin ? position - 1 : begin) > row)
            {
                const int scope = OpenScope(begin, begin + 2, comment ? L"#comment" : L"#data",
                                            depth ? stack[depth - 1] : -1);
                CloseScope(scope, position);
            }
            continue;
        }
        if (At(text, position, length, L"<!"))
        {
            position += 2;
            int bracket = 0;
            bool closed = false;
            while (position < length)
            {
                if (text[position] == L'\'' || text[position] == L'"')
                {
                    const wchar_t quote = text[position++];
                    while (position < length && text[position] != quote)
                        ++position;
                    if (position < length)
                        ++position;
                    continue;
                }
                if (text[position] == L'[')
                    ++bracket;
                else if (text[position] == L']' && bracket)
                    --bracket;
                else if (text[position] == L'>' && !bracket)
                {
                    ++position;
                    closed = true;
                    break;
                }
                ++position;
            }
            AddToken(begin, position, CodeTokenKind::Processing);
            ProtectLines(begin, position);
            line->significant = true;
            m_lexicalError = m_lexicalError || !closed;
            continue;
        }
        const int nameProbe = position + (At(text, position, length, L"</") ? 2 : 1);
        const bool tag = text[position] == L'<' && nameProbe < length &&
                         (IdentifierStart(text[nameProbe]) || text[nameProbe] == L':');
        if (!tag)
        {
            if (text[position] == L'&')
            {
                ++position;
                if (position < length && text[position] == L'#')
                    ++position;
                while (position < length && MarkupName(text[position]))
                    ++position;
                if (position < length && text[position] == L';')
                    ++position;
                AddToken(begin, position, CodeTokenKind::Entity);
                ProtectLines(begin, position, true);
            }
            else
            {
                ++position;
                while (position < length && text[position] != L'<' && text[position] != L'&')
                    ++position;
                AddToken(begin, position, CodeTokenKind::Text);
                // Text content and whitespace-sensitive parents are not reformatted.
                bool content = false;
                for (int p = begin; p < position; ++p)
                    if (!iswspace(text[p]) && text[p] != 0xFEFF)
                        content = true;
                if (content || (depth && preserve[depth - 1]))
                    ProtectLines(begin, position, true);
            }
            continue;
        }

        ++position;
        const bool closing = position < length && text[position] == L'/';
        if (closing)
            ++position;
        AddToken(begin, position, CodeTokenKind::Punctuation);
        const int nameFirst = position;
        while (position < length && MarkupName(text[position]))
            ++position;
        LKT::String name(text + nameFirst, static_cast<LKT::usize>(position - nameFirst));
        if (html)
            for (LKT::usize i = 0; i < name.Length(); ++i)
                name[i] = static_cast<wchar_t>(towlower(name[i]));
        AddToken(nameFirst, position, CodeTokenKind::Element);
        bool selfClosing = false;
        bool terminated = false;
        bool spacePreserve = depth && preserve[depth - 1];
        bool expectValue = false;
        LKT::String attribute;
        while (position < length)
        {
            if (iswspace(text[position]))
            {
                ++position;
                continue;
            }
            const int tokenStart = position;
            const wchar_t ch = text[position];
            if (ch == L'<')
                break;
            if (ch == L'>')
            {
                AddToken(position, position + 1, CodeTokenKind::Punctuation);
                ++position;
                terminated = true;
                break;
            }
            if (ch == L'=' || ch == L'/')
            {
                if (ch == L'/')
                    selfClosing = true;
                else
                    expectValue = true;
                AddToken(position, position + 1, CodeTokenKind::Punctuation);
                ++position;
                continue;
            }
            if (ch == L'\'' || ch == L'"')
            {
                const wchar_t quote = text[position++];
                const int valueStart = position;
                while (position < length && text[position] != quote)
                    ++position;
                if (attribute == L"xml:space" && Same(text + valueStart, position - valueStart, L"preserve"))
                    spacePreserve = true;
                if (html && Same(attribute.CStr(), static_cast<int>(attribute.Length()), L"style", true))
                    for (int p = valueStart; p < position; ++p)
                        if (At(text, p, position, L"white-space", true))
                            spacePreserve = true;
                if (position < length)
                    ++position;
                else
                    m_lexicalError = true;
                AddToken(tokenStart, position, CodeTokenKind::Value);
                ProtectLines(tokenStart, position);
                expectValue = false;
            }
            else if (expectValue && html)
            {
                while (position < length && !iswspace(text[position]) && text[position] != L'>')
                    ++position;
                if (Same(attribute.CStr(), static_cast<int>(attribute.Length()), L"style", true))
                    for (int p = tokenStart; p < position; ++p)
                        if (At(text, p, position, L"white-space", true))
                            spacePreserve = true;
                AddToken(tokenStart, position, CodeTokenKind::Value);
                expectValue = false;
            }
            else
            {
                while (position < length && MarkupName(text[position]))
                    ++position;
                if (position == tokenStart)
                    ++position;
                attribute.Assign(text + tokenStart, static_cast<LKT::usize>(position - tokenStart));
                AddToken(tokenStart, position, CodeTokenKind::Attribute);
            }
        }
        if (!terminated)
            m_lexicalError = true;
        if (html && !closing && depth)
        {
            const CodeScope* current = Scope(stack[depth - 1]);
            const bool sameOptional = current->name == name &&
                Word(name.CStr(), static_cast<int>(name.Length()), L"li|dt|dd|p|rt|rp|option|optgroup|tr|td|th");
            const bool closeParagraph = current->name == L"p" &&
                Word(name.CStr(), static_cast<int>(name.Length()), L"address|article|aside|blockquote|div|dl|fieldset|footer|form|h1|h2|h3|h4|h5|h6|header|hr|main|nav|ol|p|pre|section|table|ul");
            if (sameOptional || closeParagraph)
                CloseScope(stack[--depth], begin);
        }
        if (!line->significant)
            line->formatDepth = depth - ((closing && depth) ? 1 : 0);
        line->significant = true;
        if (closing && terminated)
        {
            int match = depth - 1;
            while (match >= 0 && Scope(stack[match])->name != name)
                --match;
            if (match >= 0 && (html || match == depth - 1))
            {
                while (depth - 1 > match)
                    CloseScope(stack[--depth], begin);
                --depth;
                CloseScope(stack[depth], position);
                if (preserve[depth])
                    ProtectLines(Scope(stack[depth])->start, position, true);
            }
            else
                m_lexicalError = true;
        }
        else if (!closing && !selfClosing && terminated && !name.IsEmpty())
        {
            const bool isVoid = html && Word(name.CStr(), static_cast<int>(name.Length()),
                L"area|base|br|col|embed|hr|img|input|link|meta|param|source|track|wbr");
            if (isVoid)
                continue;
            if (depth >= 1024)
            {
                m_lexicalError = true;
                continue;
            }
            const int scope = OpenScope(begin, position, name.CStr(), depth ? stack[depth - 1] : -1);
            stack[depth] = scope;
            preserve[depth] = spacePreserve || (html && (name == L"pre" || name == L"textarea" || name == L"title"));
            ++depth;
            if (html && (name == L"script" || name == L"style" || name == L"textarea" || name == L"title"))
            {
                const int contentStart = position;
                LKT::String closeTag(L"</");
                closeTag.Append(name);
                while (position < length)
                {
                    if (At(text, position, length, closeTag.CStr(), true))
                    {
                        const int after = position + static_cast<int>(closeTag.Length());
                        if (after == length || iswspace(text[after]) || text[after] == L'>' || text[after] == L'/')
                            break;
                    }
                    ++position;
                }
                if (name == L"script" || name == L"style")
                    LexCode(contentStart, position, name == L"script" ? CodeLanguage::JavaScript : CodeLanguage::Css,
                            scope, depth);
                else
                    AddToken(contentStart, position, CodeTokenKind::Text);
                // HTML raw-text bytes are data; a host formatter must not rewrite them.
                ProtectLines(contentStart, position, true);
                if (position == length)
                    m_lexicalError = true;
            }
        }
    }
    while (depth)
    {
        const int scope = stack[--depth];
        const bool optional = html && Word(Scope(scope)->name.CStr(), static_cast<int>(Scope(scope)->name.Length()),
                                          L"html|head|body|li|dt|dd|p|rt|rp|option|optgroup|thead|tbody|tfoot|tr|td|th");
        if (optional)
            CloseScope(scope, length);
        else
            m_lexicalError = true;
    }
}

void CodeDocument::BuildPythonScopes()
{
    const wchar_t* text = m_text.CStr();
    int indentation[1024]{};
    int alternate[1024]{};
    int scopes[1024]{};
    int depth = 1;
    int previous = -1;
    for (int row = 0; row < LineCount(); ++row)
    {
        CodeLine* line = static_cast<CodeLine*>(m_lines.At(row));
        if (!line->significant || line->continuation || line->preserveIndent)
        {
            line->preserveIndent = true;
            continue;
        }
        int alternateColumns = 0;
        for (int p = line->start; p < line->start + line->length && (text[p] == L' ' || text[p] == L'\t'); ++p)
            ++alternateColumns;
        const int columns = line->indentColumns;
        if (columns > indentation[depth - 1])
        {
            if (previous < 0 || !Line(previous)->blockHeader || depth >= 1024 || alternateColumns <= alternate[depth - 1])
            {
                m_lexicalError = true;
                m_formatError = L"Formatting refused: inconsistent Python indentation.";
            }
            else
            {
                const CodeLine* header = Line(previous);
                int first = header->start;
                while (first < header->start + header->length && (text[first] == L' ' || text[first] == L'\t'))
                    ++first;
                scopes[depth] = OpenScope(first, header->start + header->length, L"#python", depth > 1 ? scopes[depth - 1] : -1);
                indentation[depth] = columns;
                alternate[depth] = alternateColumns;
                ++depth;
            }
        }
        else
        {
            if (previous >= 0 && Line(previous)->blockHeader)
            {
                m_lexicalError = true;
                m_formatError = L"Formatting refused: a Python suite has no indented body.";
            }
            while (depth > 1 && columns < indentation[depth - 1])
                CloseScope(scopes[--depth], line->start);
            if (columns != indentation[depth - 1] || alternateColumns != alternate[depth - 1])
            {
                m_lexicalError = true;
                m_formatError = L"Formatting refused: inconsistent Python dedent or mixed tabs and spaces.";
            }
        }
        line->formatDepth = depth - 1;
        previous = row;
    }
    if (previous >= 0 && Line(previous)->blockHeader)
    {
        m_lexicalError = true;
        m_formatError = L"Formatting refused: a Python suite has no indented body.";
    }
    while (depth > 1)
        CloseScope(scopes[--depth], static_cast<int>(m_text.Length()));
}

bool CodeDocument::Indent(bool outdent)
{
    if (!outdent && SelectionStart() == SelectionEnd())
    {
        const int spaces = m_tabSize - Column(m_caret) % m_tabSize;
        LKT::String indentation;
        indentation.Reserve(static_cast<LKT::usize>(spaces));
        for (int i = 0; i < spaces; ++i)
            indentation.Append(L' ');
        return ReplaceSelection(indentation);
    }
    const int firstRow = LineFromOffset(SelectionStart());
    int lastRow = LineFromOffset(SelectionEnd());
    if (lastRow > firstRow && Line(lastRow)->start == SelectionEnd())
        --lastRow;
    const int begin = Line(firstRow)->start;
    const int end = lastRow + 1 < LineCount() ? Line(lastRow + 1)->start : static_cast<int>(m_text.Length());
    LKT::String replacement;
    replacement.Reserve(static_cast<LKT::usize>(end - begin + (lastRow - firstRow + 1) * m_tabSize));
    int anchor = m_anchor;
    int caret = m_caret;
    for (int row = firstRow; row <= lastRow; ++row)
    {
        const CodeLine* line = Line(row);
        const int newStart = begin + static_cast<int>(replacement.Length());
        int trim = 0;
        const int added = outdent ? 0 : m_tabSize;
        if (outdent)
        {
            if (line->length && m_text.CStr()[line->start] == L'\t')
                trim = 1;
            else
                while (trim < m_tabSize && trim < line->length && m_text.CStr()[line->start + trim] == L' ')
                    ++trim;
        }
        else
            for (int i = 0; i < m_tabSize; ++i)
                replacement.Append(L' ');
        const int rowEnd = row + 1 < LineCount() ? Line(row + 1)->start : end;
        if (m_anchor >= line->start && (m_anchor < rowEnd || row == lastRow))
            anchor = newStart + added + (m_anchor - line->start > trim ? m_anchor - line->start - trim : 0);
        if (m_caret >= line->start && (m_caret < rowEnd || row == lastRow))
            caret = newStart + added + (m_caret - line->start > trim ? m_caret - line->start - trim : 0);
        replacement.Append(m_text.CStr() + line->start + trim, static_cast<LKT::usize>(rowEnd - line->start - trim));
    }
    if (m_anchor == end)
        anchor = begin + static_cast<int>(replacement.Length());
    if (m_caret == end)
        caret = begin + static_cast<int>(replacement.Length());
    return ApplyEdit(begin, end, replacement, anchor, caret);
}

bool CodeDocument::InsertNewLine()
{
    const int first = SelectionStart();
    const int last = SelectionEnd();
    const CodeLine* line = Line(LineFromOffset(first));
    const wchar_t* text = m_text.CStr();
    LKT::String indentation;
    for (int offset = line->start; offset < first && (text[offset] == L' ' || text[offset] == L'\t'); ++offset)
        indentation.Append(text[offset]);
    int previous = first - 1;
    while (previous >= line->start && (text[previous] == L' ' || text[previous] == L'\t'))
        --previous;
    bool protectedToken = false;
    for (int i = 0; i < line->tokenCount; ++i)
    {
        const CodeToken* token = Token(line->firstToken + i);
        if (token && previous >= token->start && previous < token->start + token->length &&
            (token->kind == CodeTokenKind::Value || token->kind == CodeTokenKind::Comment ||
             token->kind == CodeTokenKind::CData || token->kind == CodeTokenKind::Processing))
            protectedToken = true;
    }
    const wchar_t before = previous >= line->start ? text[previous] : 0;
    bool increase = !protectedToken && (before == L'{' || before == L'[' || before == L'(' ||
                    (m_language == CodeLanguage::Python && before == L':'));
    if (!protectedToken && (m_language == CodeLanguage::Html || m_language == CodeLanguage::Xml))
        for (int i = 0; i < ScopeCount(); ++i)
        {
            const CodeScope* scope = Scope(i);
            if (scope->startLine == LineFromOffset(first) && scope->headerEnd <= first &&
                scope->end > first && scope->name.CStr()[0] != L'#')
                increase = true;
        }
    const wchar_t* newline = L"\n";
    for (int p = 0; p < static_cast<int>(m_text.Length()); ++p)
    {
        if (text[p] == L'\n')
            break;
        if (text[p] == L'\r')
        {
            newline = p + 1 < static_cast<int>(m_text.Length()) && text[p + 1] == L'\n' ? L"\r\n" : L"\r";
            break;
        }
    }
    LKT::String replacement(newline);
    replacement.Append(indentation);
    if (increase)
        for (int i = 0; i < m_tabSize; ++i)
            replacement.Append(L' ');
    const int caret = first + static_cast<int>(replacement.Length());
    const wchar_t after = last < static_cast<int>(m_text.Length()) ? text[last] : 0;
    if (increase && ((before == L'{' && after == L'}') || (before == L'[' && after == L']') ||
                     (before == L'(' && after == L')')))
    {
        replacement.Append(newline);
        replacement.Append(indentation);
    }
    return ApplyEdit(first, last, replacement, caret, caret);
}

bool CodeDocument::BuildFormatted(LKT::String& output, LKT::String& error) const
{
    error.Clear();
    if (m_language == CodeLanguage::PlainText)
    {
        output = m_text;
        return true;
    }
    if (m_lexicalError)
    {
        error = m_formatError.IsEmpty() ? L"Formatting refused: incomplete or unbalanced source. Fix delimiters, strings or comments first." : m_formatError;
        return false;
    }
    LKT::String candidate;
    candidate.Reserve(m_text.Length() + static_cast<LKT::usize>(LineCount()) * static_cast<LKT::usize>(m_tabSize));
    const wchar_t* text = m_text.CStr();
    for (int row = 0; row < LineCount(); ++row)
    {
        const CodeLine* line = Line(row);
        const int end = row + 1 < LineCount() ? Line(row + 1)->start : static_cast<int>(m_text.Length());
        int first = line->start;
        if (line->preserveIndent || !line->significant)
            candidate.Append(text + first, static_cast<LKT::usize>(end - first));
        else
        {
            // Preserve BOM at document start and do not rewrite trailing whitespace,
            // line breaks, token spellings or anything inside a literal/comment.
            if (first == 0 && first < end && text[first] == 0xFEFF)
            {
                candidate.Append(text[first++]);
            }
            while (first < line->start + line->length && (text[first] == L' ' || text[first] == L'\t'))
                ++first;
            const int columns = line->formatDepth > 0 ? line->formatDepth * m_tabSize : 0;
            if (candidate.Length() + static_cast<LKT::usize>(columns + end - first) > static_cast<LKT::usize>(MaximumCharacters()))
            {
                error = L"Formatting refused: the formatted document exceeds MaxLength.";
                return false;
            }
            for (int i = 0; i < columns; ++i)
                candidate.Append(L' ');
            candidate.Append(text + first, static_cast<LKT::usize>(end - first));
        }
    }
    if (candidate.Length() > static_cast<LKT::usize>(MaximumCharacters()))
    {
        error = L"Formatting refused: the formatted document exceeds MaxLength.";
        return false;
    }
    output = candidate;
    return true;
}

bool CodeDocument::FormatDocument(const LKT::String& source, CodeLanguage language,
                                  LKT::String& output, LKT::String& error, int tabSize)
{
    CodeDocument document;
    document.SetLanguage(language);
    document.SetTabSize(tabSize);
    if (!document.SetText(source))
    {
        error = L"Formatting refused: the document exceeds the supported size limit.";
        return false;
    }
    return document.BuildFormatted(output, error);
}

bool CodeDocument::Format(LKT::String& error)
{
    LKT::String formatted;
    if (!BuildFormatted(formatted, error))
        return false;
    if (formatted == m_text)
        return true;
    int anchor = m_anchor;
    int caret = m_caret;
    const int anchorLine = LineFromOffset(m_anchor);
    const int caretLine = LineFromOffset(m_caret);
    const wchar_t* replacement = formatted.CStr();
    const int length = static_cast<int>(formatted.Length());
    int first = 0;
    for (int row = 0; row < LineCount(); ++row)
    {
        int last = first;
        while (last < length && !Newline(replacement[last]))
            ++last;
        if (row == anchorLine || row == caretLine)
        {
            const CodeLine* old = Line(row);
            int oldLeading = 0;
            while (oldLeading < old->length && (m_text.CStr()[old->start + oldLeading] == L' ' ||
                   m_text.CStr()[old->start + oldLeading] == L'\t'))
                ++oldLeading;
            int newLeading = 0;
            while (first + newLeading < last && (replacement[first + newLeading] == L' ' || replacement[first + newLeading] == L'\t'))
                ++newLeading;
            if (row == anchorLine)
            {
                const int relative = m_anchor - old->start;
                anchor = first + (relative >= oldLeading ? relative - oldLeading + newLeading :
                                  (relative < newLeading ? relative : newLeading));
            }
            if (row == caretLine)
            {
                const int relative = m_caret - old->start;
                caret = first + (relative >= oldLeading ? relative - oldLeading + newLeading :
                                 (relative < newLeading ? relative : newLeading));
            }
        }
        first = AfterNewline(replacement, last, length);
    }
    return ApplyEdit(0, static_cast<int>(m_text.Length()), formatted, anchor, caret);
}


}
