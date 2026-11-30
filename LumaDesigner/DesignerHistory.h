#pragma once
#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

struct DesignerSnapshot
{
    LKT::String text;
    int selection = 0;
};

class DesignerHistory final
{
public:
    ~DesignerHistory();
    void Clear();
    void Reset(const LKT::String& text, int selection);
    void Record(const LKT::String& text, int selection);
    void SetSelection(int selection);
    const DesignerSnapshot* UndoCandidate() const;
    const DesignerSnapshot* RedoCandidate() const;
    void AcceptUndo();
    void AcceptRedo();
    int Count() const
    {
        return static_cast<int>(m_items.Count());
    }
private:
    LKT::PointerArray m_items;
    int m_cursor = -1;
};
