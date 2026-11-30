#include "DesignerCodeModel.h"
#include "DesignerMarkup.h"
#include <wchar.h>
#include <wctype.h>

namespace
{
    constexpr int MaxCharacters = 4 * 1024 * 1024;
    bool NameCharacter(wchar_t ch)
    {
        return iswalnum(ch) != 0 || ch == L'_' || ch == L'-' || ch == L':' || ch == L'.';
    }

    bool At(const LKT::String& source, int offset, const wchar_t* text)
    {
        const int count = static_cast<int>(wcslen(text));
        return offset >= 0 && offset + count <= static_cast<int>(source.Length()) &&
            wcsncmp(source.CStr() + offset, text, static_cast<LKT::usize>(count)) == 0;
    }

    int EndOf(const LKT::String& source, int offset, const wchar_t* delimiter)
    {
        const wchar_t* found = wcsstr(source.CStr() + offset, delimiter);
        return found ? static_cast<int>(found - source.CStr() + wcslen(delimiter)) : static_cast<int>(source.Length());
    }

    void Indentation(LKT::String& out, int depth)
    {
        for (int i = 0; i < depth * 4; ++i)
            out.Append(L' ');
    }

    // Only element-only whitespace is changed. Leaf content, mixed content,
    // CDATA and xml:space=preserve subtrees remain byte-for-byte in wchar_t units.
    class SourceFormatter final
    {
    public:
        explicit SourceFormatter(const DesignerMarkup& model) : m_model(model)
        {
            m_newline = wcsstr(model.Source().CStr(), L"\r\n") ? L"\r\n" : L"\n";
        }

        bool Run(LKT::String& output)
        {
            if (!Misc(0, m_model.Node(0)->start, 0))
                return false;
            Node(0, 0);
            if (!Misc(m_model.Node(0)->end, m_model.Source().Length(), 0))
                return false;
            output = m_output;
            return true;
        }

    private:
        bool Misc(LKT::usize first, LKT::usize last, int depth)
        {
            const LKT::String& source = m_model.Source();
            while (first < last)
            {
                const wchar_t ch = source.CStr()[first];
                if (ch == 0xFEFF && first == 0)
                {
                    m_output.Append(ch);
                    ++first;
                    continue;
                }
                if (iswspace(ch))
                {
                    ++first;
                    continue;
                }
                const bool comment = At(source, static_cast<int>(first), L"<!--");
                const bool pi = At(source, static_cast<int>(first), L"<?");
                if (!comment && !pi)
                    return false;
                const int end = EndOf(source, static_cast<int>(first + 2), comment ? L"-->" : L"?>");
                if (end > static_cast<int>(last))
                    return false;
                Indentation(m_output, depth);
                m_output.Append(source.SubString(first, static_cast<LKT::usize>(end) - first));
                m_output.Append(m_newline);
                first = static_cast<LKT::usize>(end);
            }
            return true;
        }

        bool ElementOnly(int index) const
        {
            const DesignerNode* node = m_model.Node(index);
            if (node->Value(L"xml:space") == L"preserve")
                return false;
            bool child = false;
            LKT::usize cursor = node->openEnd;
            for (int i = index + 1; i < m_model.Count() && m_model.Node(i)->start < node->closeStart; ++i)
            {
                const DesignerNode* next = m_model.Node(i);
                if (next->parent != index)
                    continue;
                child = true;
                if (!Ignorable(cursor, next->start))
                    return false;
                cursor = next->end;
            }
            return child && Ignorable(cursor, node->closeStart);
        }

        bool Ignorable(LKT::usize first, LKT::usize last) const
        {
            const LKT::String& source = m_model.Source();
            while (first < last)
            {
                if (iswspace(source.CStr()[first]))
                {
                    ++first;
                    continue;
                }
                const bool comment = At(source, static_cast<int>(first), L"<!--");
                const bool pi = At(source, static_cast<int>(first), L"<?");
                if (!comment && !pi)
                    return false;
                const int end = EndOf(source, static_cast<int>(first + 2), comment ? L"-->" : L"?>");
                if (end > static_cast<int>(last))
                    return false;
                first = static_cast<LKT::usize>(end);
            }
            return true;
        }

        void Open(const DesignerNode& node, int depth)
        {
            m_output.Append(L"<");
            m_output.Append(node.tag);
            const bool multiline = node.attributes.Count() > 2 && node.openEnd - node.start + depth * 4 > 100;
            for (LKT::usize i = 0; i < node.attributes.Count(); ++i)
            {
                const DesignerAttribute* attribute = static_cast<DesignerAttribute*>(node.attributes.At(i));
                if (multiline)
                {
                    m_output.Append(m_newline);
                    Indentation(m_output, depth + 1);
                }
                else
                    m_output.Append(L' ');
                m_output.Append(m_model.Source().SubString(attribute->start, attribute->end - attribute->start));
            }
            m_output.Append(node.selfClosing ? L" />" : L">");
        }

        void Node(int index, int depth)
        {
            const DesignerNode* node = m_model.Node(index);
            Indentation(m_output, depth);
            if (!node->selfClosing && !ElementOnly(index))
            {
                // Do not alter even whitespace-only leaf text (String resources).
                m_output.Append(m_model.Fragment(index));
                m_output.Append(m_newline);
                return;
            }
            Open(*node, depth);
            m_output.Append(m_newline);
            if (node->selfClosing)
                return;
            LKT::usize cursor = node->openEnd;
            for (int i = index + 1; i < m_model.Count() && m_model.Node(i)->start < node->closeStart; ++i)
            {
                const DesignerNode* next = m_model.Node(i);
                if (next->parent != index)
                    continue;
                Misc(cursor, next->start, depth + 1);
                Node(i, depth + 1);
                cursor = next->end;
            }
            Misc(cursor, node->closeStart, depth + 1);
            Indentation(m_output, depth);
            m_output.Append(m_model.Source().SubString(node->closeStart, node->end - node->closeStart));
            m_output.Append(m_newline);
        }

        const DesignerMarkup& m_model;
        LKT::String m_newline;
        LKT::String m_output;
    };
}

DesignerCodeModel::DesignerCodeModel()
{
    SetText(L"");
}

DesignerCodeModel::~DesignerCodeModel()
{
    for (LKT::usize i = 0; i < m_lines.Count(); ++i)
        delete static_cast<DesignerCodeLine*>(m_lines.At(i));
    for (LKT::usize i = 0; i < m_tokens.Count(); ++i)
        delete static_cast<DesignerCodeToken*>(m_tokens.At(i));
    for (LKT::usize i = 0; i < m_scopes.Count(); ++i)
        delete static_cast<DesignerCodeScope*>(m_scopes.At(i));
    delete[] m_visible;
    ClearHistory();
}

const DesignerCodeLine* DesignerCodeModel::Line(int index) const
{
    return index < 0 ? nullptr : static_cast<DesignerCodeLine*>(m_lines.At(static_cast<LKT::usize>(index)));
}

const DesignerCodeToken* DesignerCodeModel::Token(int index) const
{
    return index < 0 ? nullptr : static_cast<DesignerCodeToken*>(m_tokens.At(static_cast<LKT::usize>(index)));
}

const DesignerCodeScope* DesignerCodeModel::Scope(int index) const
{
    return index < 0 ? nullptr : static_cast<DesignerCodeScope*>(m_scopes.At(static_cast<LKT::usize>(index)));
}

int DesignerCodeModel::ClampOffset(int offset) const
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

int DesignerCodeModel::LineFromOffset(int offset) const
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

void DesignerCodeModel::AddToken(int first, int last, DesignerTokenKind kind)
{
    while (first < last)
    {
        const int lineIndex = LineFromOffset(first);
        DesignerCodeLine* line = static_cast<DesignerCodeLine*>(m_lines.At(static_cast<LKT::usize>(lineIndex)));
        const int lineEnd = line->start + line->length;
        const int end = last < lineEnd ? last : lineEnd;
        if (end > first)
        {
            DesignerCodeToken* token = new DesignerCodeToken();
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

void DesignerCodeModel::Rebuild(int editStart, int removed, int inserted)
{
    LKT::PointerArray oldScopes;
    oldScopes.Swap(m_scopes);
    for (LKT::usize i = 0; i < m_lines.Count(); ++i)
        delete static_cast<DesignerCodeLine*>(m_lines.At(i));
    for (LKT::usize i = 0; i < m_tokens.Count(); ++i)
        delete static_cast<DesignerCodeToken*>(m_tokens.At(i));
    m_lines.Clear();
    m_tokens.Clear();
    const int length = static_cast<int>(m_text.Length());
    const wchar_t* text = m_text.CStr();
    int position = 0;
    m_longestColumns = 0;
    do
    {
        DesignerCodeLine* line = new DesignerCodeLine();
        line->start = position;
        int columns = 0;
        while (position < length && text[position] != L'\n' && text[position] != L'\r')
        {
            columns += text[position] == L'\t' ? 4 - columns % 4 : (text[position] >= 0x2E80 ? 2 : 1);
            ++position;
        }
        line->length = position - line->start;
        m_lines.Add(line);
        if (columns > m_longestColumns)
            m_longestColumns = columns;
        if (position >= length)
            break;
        if (text[position++] == L'\r' && position < length && text[position] == L'\n')
            ++position;
    } while (position <= length);

    int stack[256]{};
    int depth = 0;
    position = 0;
    while (position < length)
    {
        const int begin = position;
        if (At(m_text, position, L"<!--") || At(m_text, position, L"<![CDATA[") || At(m_text, position, L"<?"))
        {
            const bool comment = At(m_text, position, L"<!--");
            const bool data = At(m_text, position, L"<![CDATA[");
            const wchar_t* delimiter = comment ? L"-->" : (data ? L"]]>" : L"?>");
            position = EndOf(m_text, position + 2, delimiter);
            AddToken(begin, position, comment ? DesignerTokenKind::Comment :
                (data ? DesignerTokenKind::CData : DesignerTokenKind::Processing));
            if (LineFromOffset(begin) < LineFromOffset(position - 1))
            {
                DesignerCodeScope* scope = new DesignerCodeScope();
                scope->start = begin;
                scope->headerEnd = begin + (comment ? 4 : 2);
                scope->startLine = LineFromOffset(begin);
                scope->endLine = LineFromOffset(position - 1);
                scope->end = position;
                scope->parent = depth ? stack[depth - 1] : -1;
                scope->name = comment ? L"#comment" : L"#data";
                scope->column = begin - Line(scope->startLine)->start;
                m_scopes.Add(scope);
            }
            continue;
        }
        if (text[position] != L'<')
        {
            if (text[position] == L'&')
            {
                ++position;
                while (position < length && NameCharacter(text[position]))
                    ++position;
                if (position < length && text[position] == L';')
                    ++position;
                AddToken(begin, position, DesignerTokenKind::Entity);
            }
            else
            {
                while (position < length && text[position] != L'<' && text[position] != L'&')
                    ++position;
                AddToken(begin, position, DesignerTokenKind::Text);
            }
            continue;
        }
        ++position;
        const bool closing = position < length && text[position] == L'/';
        if (closing)
            ++position;
        AddToken(begin, position, DesignerTokenKind::Punctuation);
        const int nameStart = position;
        while (position < length && NameCharacter(text[position]))
            ++position;
        const LKT::String name = m_text.SubString(nameStart, position - nameStart);
        AddToken(nameStart, position, DesignerTokenKind::Element);
        bool selfClosing = false;
        bool terminated = false;
        while (position < length)
        {
            if (iswspace(text[position]))
            {
                ++position;
                continue;
            }
            if (text[position] == L'<')
                break; // incomplete input: resynchronize at the next tag
            const int tokenStart = position;
            if (text[position] == L'>')
            {
                AddToken(position, position + 1, DesignerTokenKind::Punctuation);
                ++position;
                terminated = true;
                break;
            }
            if (text[position] == L'/' || text[position] == L'=')
            {
                selfClosing = text[position] == L'/';
                AddToken(position, position + 1, DesignerTokenKind::Punctuation);
                ++position;
                continue;
            }
            if (text[position] == L'\'' || text[position] == L'"')
            {
                const wchar_t quote = text[position++];
                while (position < length && text[position] != quote)
                    ++position;
                if (position < length)
                    ++position;
                // Keep tokens ordered by source position, including braces/entities.
                int part = tokenStart;
                for (int p = tokenStart + 1; p < position - 1; ++p)
                {
                    if (text[p] != L'{' && text[p] != L'&')
                        continue;
                    const bool binding = text[p] == L'{';
                    if (binding && p + 1 < position && text[p + 1] == L'}')
                        continue; // escaped literal markup extension
                    int end = p + 1;
                    const wchar_t stop = binding ? L'}' : L';';
                    while (end < position - 1 && text[end] != stop)
                        ++end;
                    if (end >= position - 1)
                        continue;
                    AddToken(part, p, DesignerTokenKind::Value);
                    AddToken(p, end + 1, binding ? DesignerTokenKind::Binding : DesignerTokenKind::Entity);
                    part = end + 1;
                    p = end;
                }
                AddToken(part, position, DesignerTokenKind::Value);
            }
            else
            {
                while (position < length && NameCharacter(text[position]))
                    ++position;
                if (position == tokenStart)
                    ++position;
                AddToken(tokenStart, position, DesignerTokenKind::Attribute);
            }
        }
        if (closing && terminated)
        {
            // Ignore incomplete/unmatched closers while the user is typing.
            if (depth && Scope(stack[depth - 1])->name == name)
            {
                DesignerCodeScope* scope = static_cast<DesignerCodeScope*>(m_scopes.At(stack[--depth]));
                scope->endLine = LineFromOffset(position - 1);
                scope->end = position;
            }
        }
        else if (!closing && !selfClosing && terminated && !name.IsEmpty() && depth < 256)
        {
            DesignerCodeScope* scope = new DesignerCodeScope();
            scope->name = name;
            scope->start = begin;
            scope->headerEnd = position;
            scope->startLine = LineFromOffset(begin);
            scope->parent = depth ? stack[depth - 1] : -1;
            int column = 0;
            for (int p = Line(scope->startLine)->start; p < begin; ++p)
                column += text[p] == L'\t' ? 4 - column % 4 : 1;
            scope->column = column;
            stack[depth++] = static_cast<int>(m_scopes.Count());
            m_scopes.Add(scope);
        }
    }
    // Source-order scopes and their parent links allow O(lines + scopes) indexing.
    int scopeCursor = 0;
    int current = -1;
    for (int row = 0; row < LineCount(); ++row)
    {
        while (scopeCursor < ScopeCount() && Scope(scopeCursor)->startLine < row)
        {
            const DesignerCodeScope* scope = Scope(scopeCursor);
            if (scope->endLine >= row || scope->endLine < 0)
                current = scopeCursor;
            ++scopeCursor;
        }
        while (current >= 0 && Scope(current)->endLine >= 0 && Scope(current)->endLine < row)
            current = Scope(current)->parent;
        static_cast<DesignerCodeLine*>(m_lines.At(row))->scope = current;
    }
    LKT::usize oldCursor = 0;
    for (int i = 0; i < ScopeCount(); ++i)
    {
        DesignerCodeScope* scope = static_cast<DesignerCodeScope*>(m_scopes.At(i));
        if (scope->endLine <= scope->startLine)
            continue;
        scope->hideEndLine = scope->endLine;
        const DesignerCodeLine* tail = Line(scope->endLine);
        for (int offset = scope->end; offset < tail->start + tail->length; ++offset)
        {
            if (!iswspace(text[offset]))
            {
                scope->hideEndLine = scope->endLine - 1;
                break;
            }
        }
        if (scope->hideEndLine <= scope->startLine)
            continue;
        DesignerCodeLine* header = static_cast<DesignerCodeLine*>(m_lines.At(scope->startLine));
        if (header->fold < 0 || Scope(header->fold)->hideEndLine < scope->hideEndLine)
            header->fold = i;
        // Linear merge by adjusted source offset; no O(scopes^2) pass per key.
        while (editStart >= 0 && oldCursor < oldScopes.Count())
        {
            const DesignerCodeScope* old = static_cast<DesignerCodeScope*>(oldScopes.At(oldCursor));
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
        delete static_cast<DesignerCodeScope*>(oldScopes.At(i));
    BuildVisible();
}

void DesignerCodeModel::BuildVisible()
{
    delete[] m_visible;
    m_visible = new int[static_cast<LKT::usize>(LineCount())];
    m_visibleCount = 0;
    int hideThrough = -1;
    for (int row = 0; row < LineCount(); ++row)
    {
        DesignerCodeLine* line = static_cast<DesignerCodeLine*>(m_lines.At(row));
        line->visibleRow = -1;
        if (row <= hideThrough)
            continue;
        line->visibleRow = m_visibleCount;
        m_visible[m_visibleCount++] = row;
        const DesignerCodeScope* scope = Scope(line->fold);
        if (scope && scope->collapsed)
            hideThrough = scope->hideEndLine;
    }
}

int DesignerCodeModel::PhysicalLine(int visibleRow) const
{
    return visibleRow >= 0 && visibleRow < m_visibleCount ? m_visible[visibleRow] : -1;
}

bool DesignerCodeModel::ToggleFold(int row)
{
    const DesignerCodeLine* line = Line(row);
    if (!line || line->fold < 0)
        return false;
    DesignerCodeScope* scope = static_cast<DesignerCodeScope*>(m_scopes.At(line->fold));
    scope->collapsed = !scope->collapsed;
    if (scope->collapsed)
    {
        const int first = Line(scope->startLine + 1)->start;
        const int last = scope->hideEndLine + 1 < LineCount() ? Line(scope->hideEndLine + 1)->start : static_cast<int>(m_text.Length());
        if ((m_caret >= first && m_caret <= last) || (m_anchor >= first && m_anchor <= last))
            m_anchor = m_caret = line->start + line->length;
    }
    BuildVisible();
    UpdateHistorySelection();
    return true;
}

void DesignerCodeModel::FoldAll(bool collapsed)
{
    for (int i = 0; i < ScopeCount(); ++i)
    {
        DesignerCodeScope* scope = static_cast<DesignerCodeScope*>(m_scopes.At(i));
        scope->collapsed = collapsed && scope->hideEndLine > scope->startLine;
    }
    BuildVisible();
    if (collapsed)
        m_anchor = m_caret = 0;
    UpdateHistorySelection();
}

void DesignerCodeModel::Reveal(int offset)
{
    const int line = LineFromOffset(offset);
    bool changed = false;
    for (int i = 0; i < ScopeCount(); ++i)
    {
        DesignerCodeScope* scope = static_cast<DesignerCodeScope*>(m_scopes.At(i));
        if (scope->collapsed && line > scope->startLine && line <= scope->hideEndLine)
        {
            scope->collapsed = false;
            changed = true;
        }
    }
    if (changed)
        BuildVisible();
}

void DesignerCodeModel::ClearHistory()
{
    for (LKT::usize i = 0; i < m_history.Count(); ++i)
        delete static_cast<DesignerCodeSnapshot*>(m_history.At(i));
    m_history.Clear();
    m_historyIndex = -1;
}

void DesignerCodeModel::UpdateHistorySelection()
{
    DesignerCodeSnapshot* current = m_historyIndex < 0 ? nullptr :
        static_cast<DesignerCodeSnapshot*>(m_history.At(m_historyIndex));
    if (current)
    {
        current->anchor = m_anchor;
        current->caret = m_caret;
    }
}

void DesignerCodeModel::Record()
{
    while (static_cast<int>(m_history.Count()) > m_historyIndex + 1)
    {
        delete static_cast<DesignerCodeSnapshot*>(m_history.At(m_history.Count() - 1));
        m_history.RemoveAt(m_history.Count() - 1);
    }
    DesignerCodeSnapshot* snapshot = new DesignerCodeSnapshot();
    snapshot->text = m_text;
    snapshot->anchor = m_anchor;
    snapshot->caret = m_caret;
    m_history.Add(snapshot);
    LKT::usize characters = 0;
    for (LKT::usize i = 0; i < m_history.Count(); ++i)
        characters += static_cast<DesignerCodeSnapshot*>(m_history.At(i))->text.Length();
    while (m_history.Count() > 2 && (m_history.Count() > 64 || characters > 16u * 1024u * 1024u))
    {
        DesignerCodeSnapshot* first = static_cast<DesignerCodeSnapshot*>(m_history.At(0));
        characters -= first->text.Length();
        delete first;
        m_history.RemoveAt(0);
    }
    m_historyIndex = static_cast<int>(m_history.Count()) - 1;
}

bool DesignerCodeModel::SetText(const LKT::String& text)
{
    if (text.Length() > MaxCharacters)
        return false;
    const LKT::String safe(text);
    m_text = safe;
    m_anchor = m_caret = 0;
    ClearHistory();
    Rebuild();
    Record();
    return true;
}

void DesignerCodeModel::Select(int anchor, int caret, bool reveal)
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

LKT::String DesignerCodeModel::SelectedText() const
{
    return m_text.SubString(SelectionStart(), SelectionEnd() - SelectionStart());
}

bool DesignerCodeModel::ApplyEdit(int first, int last, const LKT::String& text, int anchor, int caret)
{
    const int count = last - first;
    if (first < 0 || last < first || last > static_cast<int>(m_text.Length()) ||
        m_text.Length() - count + text.Length() > MaxCharacters)
        return false;
    if (m_text.SubString(first, count) == text)
        return false;
    UpdateHistorySelection();
    m_text = DesignerMarkup::Replace(m_text, first, last, text);
    m_anchor = ClampOffset(anchor);
    m_caret = ClampOffset(caret);
    Rebuild(first, count, static_cast<int>(text.Length()));
    Reveal(m_caret);
    Record();
    return true;
}

bool DesignerCodeModel::ReplaceSelection(const LKT::String& text)
{
    const int end = SelectionStart() + static_cast<int>(text.Length());
    return ApplyEdit(SelectionStart(), SelectionEnd(), text, end, end);
}

int DesignerCodeModel::NextPosition(int at, bool backwards, bool byWord) const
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

bool DesignerCodeModel::Delete(bool backwards, bool byWord)
{
    if (m_anchor != m_caret)
        return ReplaceSelection(L"");
    const int next = NextPosition(m_caret, backwards, byWord);
    const int first = next < m_caret ? next : m_caret;
    const int last = next > m_caret ? next : m_caret;
    return ApplyEdit(first, last, L"", first, first);
}

bool DesignerCodeModel::Restore(int index)
{
    const DesignerCodeSnapshot* snapshot = index < 0 ? nullptr : static_cast<DesignerCodeSnapshot*>(m_history.At(index));
    if (!snapshot)
        return false;
    m_text = snapshot->text;
    m_anchor = snapshot->anchor;
    m_caret = snapshot->caret;
    m_historyIndex = index;
    Rebuild();
    return true;
}

bool DesignerCodeModel::Undo()
{
    return CanUndo() && Restore(m_historyIndex - 1);
}

bool DesignerCodeModel::Redo()
{
    return CanRedo() && Restore(m_historyIndex + 1);
}

bool DesignerCodeModel::Indent(bool outdent)
{
    if (!outdent && SelectionStart() == SelectionEnd())
    {
        const int column = m_caret - Line(LineFromOffset(m_caret))->start;
        LKT::String spaces;
        for (int i = 0; i < 4 - column % 4; ++i)
            spaces.Append(L' ');
        return ReplaceSelection(spaces);
    }
    const int firstRow = LineFromOffset(SelectionStart());
    int lastRow = LineFromOffset(SelectionEnd());
    if (lastRow > firstRow && Line(lastRow)->start == SelectionEnd())
        --lastRow;
    const int begin = Line(firstRow)->start;
    const int end = lastRow + 1 < LineCount() ? Line(lastRow + 1)->start : static_cast<int>(m_text.Length());
    LKT::String replacement;
    for (int row = firstRow; row <= lastRow; ++row)
    {
        const DesignerCodeLine* line = Line(row);
        int trim = 0;
        if (outdent)
        {
            if (line->length && m_text.CStr()[line->start] == L'\t')
                trim = 1;
            else
            {
                while (trim < 4 && trim < line->length && m_text.CStr()[line->start + trim] == L' ')
                    ++trim;
            }
        }
        else
            replacement.Append(L"    ");
        const int rowEnd = row + 1 < LineCount() ? Line(row + 1)->start : end;
        replacement.Append(m_text.SubString(line->start + trim, rowEnd - line->start - trim));
    }
    return ApplyEdit(begin, end, replacement, begin, begin + static_cast<int>(replacement.Length()));
}

bool DesignerCodeModel::InsertNewLine()
{
    const DesignerCodeLine* line = Line(LineFromOffset(SelectionStart()));
    LKT::String indent;
    for (int offset = line->start; offset < SelectionStart() &&
         (m_text.CStr()[offset] == L' ' || m_text.CStr()[offset] == L'\t'); ++offset)
        indent.Append(m_text.CStr()[offset]);
    const wchar_t* newline = wcsstr(m_text.CStr(), L"\r\n") ? L"\r\n" : L"\n";
    return ReplaceSelection(LKT::String(newline) + indent);
}

bool DesignerCodeModel::FormatDocument(const LKT::String& source, LKT::String& output, LKT::String& error)
{
    DesignerMarkup model;
    if (!model.Parse(source, error))
        return false;
    LKT::String candidate;
    SourceFormatter formatter(model);
    if (!formatter.Run(candidate))
    {
        error = L"Formatting refused: unexpected data outside the Window root.";
        return false;
    }
    DesignerMarkup checked;
    if (!checked.Parse(candidate, error))
        return false;
    output = candidate;
    return true;
}

bool DesignerCodeModel::Format(LKT::String& error)
{
    LKT::String formatted;
    if (!FormatDocument(m_text, formatted, error))
        return false;
    if (formatted == m_text)
        return true;
    return ApplyEdit(0, static_cast<int>(m_text.Length()), formatted, m_anchor, m_caret);
}
