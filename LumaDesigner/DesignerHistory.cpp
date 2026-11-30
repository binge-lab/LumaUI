#include "DesignerHistory.h"

DesignerHistory::~DesignerHistory()
{
    Clear();
}

void DesignerHistory::Clear()
{
    for (LKT::usize i = 0; i < m_items.Count(); ++i)
        delete static_cast<DesignerSnapshot*>(m_items.At(i));
    m_items.Clear();
    m_cursor = -1;
}

void DesignerHistory::Reset(const LKT::String& text, int selection)
{
    Clear();
    Record(text, selection);
}

void DesignerHistory::Record(const LKT::String& text, int selection)
{
    if (m_cursor >= 0 && static_cast<DesignerSnapshot*>(m_items.At(m_cursor))->text == text)
    {
        SetSelection(selection);
        return;
    }
    while (static_cast<int>(m_items.Count()) > m_cursor + 1)
    {
        const LKT::usize last = m_items.Count() - 1;
        delete static_cast<DesignerSnapshot*>(m_items.At(last));
        m_items.RemoveAt(last);
    }
    DesignerSnapshot* item = new DesignerSnapshot();
    item->text = text;
    item->selection = selection;
    m_items.Add(item);
    m_cursor = static_cast<int>(m_items.Count()) - 1;
    LKT::usize bytes = 0;
    for (LKT::usize i = 0; i < m_items.Count(); ++i)
        bytes += static_cast<DesignerSnapshot*>(m_items.At(i))->text.Length() * sizeof(wchar_t);
    while (m_items.Count() > 1 && (m_items.Count() > 64 || bytes > 32u * 1024u * 1024u))
    {
        DesignerSnapshot* first = static_cast<DesignerSnapshot*>(m_items.At(0));
        bytes -= first->text.Length() * sizeof(wchar_t);
        delete first;
        m_items.RemoveAt(0);
        --m_cursor;
    }
}

void DesignerHistory::SetSelection(int selection)
{
    if (m_cursor >= 0)
        static_cast<DesignerSnapshot*>(m_items.At(m_cursor))->selection = selection;
}

const DesignerSnapshot* DesignerHistory::UndoCandidate() const
{
    return m_cursor > 0 ? static_cast<DesignerSnapshot*>(m_items.At(m_cursor - 1)) : nullptr;
}

const DesignerSnapshot* DesignerHistory::RedoCandidate() const
{
    return m_cursor + 1 < static_cast<int>(m_items.Count()) ?
        static_cast<DesignerSnapshot*>(m_items.At(m_cursor + 1)) : nullptr;
}

void DesignerHistory::AcceptUndo()
{
    if (UndoCandidate())
        --m_cursor;
}

void DesignerHistory::AcceptRedo()
{
    if (RedoCandidate())
        ++m_cursor;
}
