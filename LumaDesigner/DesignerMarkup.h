#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

// Lexical XML model. Offsets are wchar_t offsets into Source(). Edits replace
// only selected spans, so comments, resources, bindings and unknown XML survive.
// Full XML/XAML validation remains the responsibility of XamlReader at commit.
struct DesignerAttribute
{
    LKT::String name;
    LKT::String value;
    LKT::usize start = 0;
    LKT::usize end = 0;
};

class DesignerNode final
{
public:
    ~DesignerNode();
    DesignerAttribute* Attribute(const wchar_t* name) const;
    LKT::String Value(const wchar_t* name) const;

    LKT::String tag;
    int parent = -1;
    LKT::usize start = 0;
    LKT::usize openEnd = 0;
    LKT::usize closeStart = 0;
    LKT::usize end = 0;
    bool selfClosing = false;
    LKT::PointerArray attributes;
};

class DesignerMarkup final
{
public:
    ~DesignerMarkup();
    bool Parse(const LKT::String& source, LKT::String& error);
    void Clear();
    const LKT::String& Source() const
    {
        return m_source;
    }
    int Count() const
    {
        return static_cast<int>(m_nodes.Count());
    }
    DesignerNode* Node(int index) const;
    int FindName(const LKT::String& name) const;
    int DirectChildCount(int parent) const;
    bool IsDescendant(int node, int parent) const;
    LKT::String UniqueName(const wchar_t* prefix) const;

    bool SetAttribute(int node, const wchar_t* name, const LKT::String& value,
                      LKT::String& output, bool remove = false) const;
    bool InsertChild(int parent, const LKT::String& fragment, LKT::String& output,
                     int before = -1) const;
    bool RemoveNode(int node, LKT::String& output) const;
    bool MoveNode(int node, int parent, int before, LKT::String& output) const;
    bool Rename(int node, const LKT::String& newName, LKT::String& output) const;
    LKT::String Fragment(int node) const;

    static LKT::String Escape(const LKT::String& text);
    static bool Decode(const LKT::String& text, LKT::String& output);
    static LKT::String Replace(const LKT::String& text, LKT::usize first,
                               LKT::usize last, const LKT::String& replacement);
private:
    LKT::String m_source;
    LKT::PointerArray m_nodes;
};
