#include "DesignerMarkup.h"
#include <wchar.h>
#include <wctype.h>
#include <limits.h>

namespace
{
    bool NameChar(wchar_t ch)
    {
        return iswalnum(ch) != 0 || ch == L'_' || ch == L'-' || ch == L'.' || ch == L':';
    }

    bool Match(const LKT::String& source, LKT::usize at, const wchar_t* text)
    {
        const LKT::usize count = wcslen(text);
        return at + count <= source.Length() && wcsncmp(source.CStr() + at, text, count) == 0;
    }

    LKT::usize FindEnd(const LKT::String& source, LKT::usize at, const wchar_t* delimiter)
    {
        const wchar_t* found = wcsstr(source.CStr() + at, delimiter);
        return found ? static_cast<LKT::usize>(found - source.CStr()) + wcslen(delimiter) : 0;
    }

    bool IsVisual(const LKT::String& tag)
    {
        return wcschr(tag.CStr(), L'.') == nullptr;
    }
}

DesignerNode::~DesignerNode()
{
    for (LKT::usize i = 0; i < attributes.Count(); ++i)
        delete static_cast<DesignerAttribute*>(attributes.At(i));
}

DesignerAttribute* DesignerNode::Attribute(const wchar_t* name) const
{
    for (LKT::usize i = 0; i < attributes.Count(); ++i)
    {
        DesignerAttribute* attr = static_cast<DesignerAttribute*>(attributes.At(i));
        if (attr->name == name)
            return attr;
    }
    return nullptr;
}

LKT::String DesignerNode::Value(const wchar_t* name) const
{
    const DesignerAttribute* attr = Attribute(name);
    return attr ? attr->value : LKT::String();
}

DesignerMarkup::~DesignerMarkup()
{
    Clear();
}

void DesignerMarkup::Clear()
{
    for (LKT::usize i = 0; i < m_nodes.Count(); ++i)
        delete static_cast<DesignerNode*>(m_nodes.At(i));
    m_nodes.Clear();
    m_source.Clear();
}

DesignerNode* DesignerMarkup::Node(int index) const
{
    return index < 0 ? nullptr : static_cast<DesignerNode*>(m_nodes.At(static_cast<LKT::usize>(index)));
}

bool DesignerMarkup::Parse(const LKT::String& source, LKT::String& error)
{
    if (&source == &m_source)
    {
        const LKT::String snapshot(source);
        return Parse(snapshot, error);
    }
    Clear();
    error.Clear();
    if (source.Length() > 4u * 1024u * 1024u)
    {
        error = L"XAML exceeds the 4 Mi-character editor limit.";
        return false;
    }
    m_source = source;
    int parents[256]{};
    int depth = 0;
    LKT::usize p = 0;
    const LKT::usize size = source.Length();
    const wchar_t* text = source.CStr();
    while (p < size)
    {
        if (text[p] != L'<')
        {
            ++p;
            continue;
        }
        if (Match(source, p, L"<!--") || Match(source, p, L"<![CDATA[") || Match(source, p, L"<?"))
        {
            const wchar_t* end = Match(source, p, L"<!--") ? L"-->" :
                                 (Match(source, p, L"<?") ? L"?>" : L"]]>");
            const LKT::usize next = FindEnd(source, p + 2, end);
            if (!next)
            {
                error = L"Unclosed XML comment, CDATA or processing instruction.";
                return false;
            }
            p = next;
            continue;
        }
        if (Match(source, p, L"<!"))
        {
            error = L"DTD/entity declarations are not supported in the designer.";
            return false;
        }
        const LKT::usize begin = p++;
        const bool closing = p < size && text[p] == L'/';
        if (closing)
            ++p;
        const LKT::usize tagStart = p;
        while (p < size && NameChar(text[p]))
            ++p;
        if (p == tagStart)
        {
            error = L"Invalid XML element name.";
            return false;
        }
        const LKT::String tag(text + tagStart, p - tagStart);
        if (closing)
        {
            while (p < size && iswspace(text[p]))
                ++p;
            if (!depth || p >= size || text[p] != L'>' || Node(parents[depth - 1])->tag != tag)
            {
                error = L"Mismatched XML closing element.";
                return false;
            }
            DesignerNode* node = Node(parents[--depth]);
            node->closeStart = begin;
            node->end = ++p;
            continue;
        }
        if (depth >= 256 || Count() >= 16000 || (!depth && Count() != 0))
        {
            error = L"XAML must have one root and at most 16000 elements / 256 levels.";
            return false;
        }
        DesignerNode* node = new DesignerNode();
        node->tag = tag;
        node->parent = depth ? parents[depth - 1] : -1;
        node->start = begin;
        m_nodes.Add(node);
        const int index = Count() - 1;
        while (p < size)
        {
            while (p < size && iswspace(text[p]))
                ++p;
            if (p >= size || text[p] == L'>' || text[p] == L'/')
                break;
            const LKT::usize attrStart = p;
            while (p < size && NameChar(text[p]))
                ++p;
            if (p == attrStart)
            {
                error = L"Invalid XML attribute.";
                return false;
            }
            LKT::String name(text + attrStart, p - attrStart);
            while (p < size && iswspace(text[p]))
                ++p;
            if (p >= size || text[p++] != L'=')
            {
                error = L"Attribute requires '='.";
                return false;
            }
            while (p < size && iswspace(text[p]))
                ++p;
            if (p >= size || (text[p] != L'\'' && text[p] != L'\"'))
            {
                error = L"Attribute requires a quoted value.";
                return false;
            }
            const wchar_t quote = text[p++];
            const LKT::usize valueStart = p;
            while (p < size && text[p] != quote)
                ++p;
            if (p >= size || node->Attribute(name.CStr()))
            {
                error = L"Unclosed or duplicate attribute.";
                return false;
            }
            DesignerAttribute* attr = new DesignerAttribute();
            attr->name = name;
            attr->start = attrStart;
            attr->end = p + 1;
            if (!Decode(source.SubString(valueStart, p - valueStart), attr->value))
            {
                delete attr;
                error = L"Invalid XML character entity.";
                return false;
            }
            node->attributes.Add(attr);
            ++p;
        }
        node->selfClosing = p < size && text[p] == L'/';
        if (node->selfClosing)
            ++p;
        if (p >= size || text[p] != L'>')
        {
            error = L"Unclosed XML start element.";
            return false;
        }
        node->openEnd = ++p;
        if (node->selfClosing)
        {
            node->closeStart = p - 2;
            node->end = p;
        }
        else
        {
            parents[depth++] = index;
        }
    }
    if (depth || !Count() || Node(0)->tag != L"Window")
    {
        error = L"The document requires a complete <Window> root.";
        return false;
    }
    // Name is the lookup key used by the live canvas; reject duplicates before
    // resolving anything. Resource Key attributes have their own scope instead.
    for (int i = 0; i < Count(); ++i)
    {
        const LKT::String name = Node(i)->Value(L"Name");
        if (!name.IsEmpty() && FindName(name) != i)
        {
            error = LKT::String(L"Duplicate Name: ") + name;
            return false;
        }
    }
    return true;
}

int DesignerMarkup::FindName(const LKT::String& name) const
{
    if (name.IsEmpty())
        return -1;
    for (int i = 0; i < Count(); ++i)
    {
        if (Node(i)->Value(L"Name") == name)
            return i;
    }
    return -1;
}

int DesignerMarkup::DirectChildCount(int parent) const
{
    int result = 0;
    for (int i = 0; i < Count(); ++i)
    {
        if (Node(i)->parent == parent && IsVisual(Node(i)->tag))
            ++result;
    }
    return result;
}

bool DesignerMarkup::IsDescendant(int node, int parent) const
{
    for (DesignerNode* item = Node(node); item; item = Node(item->parent))
    {
        if (item == Node(parent))
            return true;
    }
    return false;
}

LKT::String DesignerMarkup::UniqueName(const wchar_t* prefix) const
{
    for (unsigned int number = 1; number < 1000000; ++number)
    {
        wchar_t suffix[32]{};
        swprintf(suffix, 32, L"%u", number);
        const LKT::String name = LKT::String(prefix) + suffix;
        if (FindName(name) < 0)
            return name;
    }
    return LKT::String();
}

LKT::String DesignerMarkup::Replace(const LKT::String& text, LKT::usize first,
                                   LKT::usize last, const LKT::String& replacement)
{
    if (first > last || last > text.Length())
        return text;
    LKT::String result = text.SubString(0, first);
    result.Append(replacement);
    result.Append(text.SubString(last));
    return result;
}

LKT::String DesignerMarkup::Escape(const LKT::String& text)
{
    LKT::String output;
    for (LKT::usize i = 0; i < text.Length(); ++i)
    {
        switch (text.CStr()[i])
        {
        case L'&':
            output.Append(L"&amp;");
            break;
        case L'<':
            output.Append(L"&lt;");
            break;
        case L'>':
            output.Append(L"&gt;");
            break;
        case L'\"':
            output.Append(L"&quot;");
            break;
        case L'\r':
            output.Append(L"&#13;");
            break;
        case L'\n':
            output.Append(L"&#10;");
            break;
        case L'\t':
            output.Append(L"&#9;");
            break;
        default:
            output.Append(text.CStr()[i]);
            break;
        }
    }
    return output;
}

bool DesignerMarkup::Decode(const LKT::String& text, LKT::String& output)
{
    output.Clear();
    for (LKT::usize i = 0; i < text.Length(); ++i)
    {
        wchar_t ch = text.CStr()[i];
        if (ch != L'&')
        {
            if (ch == L'<')
                return false;
            output.Append(ch);
            continue;
        }
        LKT::usize end = i + 1;
        while (end < text.Length() && text.CStr()[end] != L';')
            ++end;
        if (end == text.Length())
            return false;
        const LKT::String entity = text.SubString(i + 1, end - i - 1);
        if (entity == L"amp")
            output.Append(L'&');
        else if (entity == L"lt") output.Append(L'<');
        else if (entity == L"gt") output.Append(L'>');
        else if (entity == L"quot") output.Append(L'\"');
        else if (entity == L"apos") output.Append(L'\'');
        else if (entity.StartsWith(L"#"))
        {
            wchar_t* tail = nullptr;
            const bool hex = entity.Length() > 1 && entity.CStr()[1] == L'x';
            const wchar_t* digits = entity.CStr() + (hex ? 2 : 1);
            const unsigned long code = wcstoul(digits, &tail, hex ? 16 : 10);
            if (tail == digits || *tail || code > 0x10FFFF || code == 0 ||
                (code >= 0xD800 && code <= 0xDFFF))
                return false;
#if WCHAR_MAX <= 0xFFFF
            if (code > 0xFFFF)
            {
                output.Append(static_cast<wchar_t>(0xD800 + ((code - 0x10000) >> 10)));
                output.Append(static_cast<wchar_t>(0xDC00 + ((code - 0x10000) & 0x3FF)));
            }
            else
#endif
            {
                output.Append(static_cast<wchar_t>(code));
            }
        }
        else
            return false;
        i = end;
    }
    return true;
}

bool DesignerMarkup::SetAttribute(int index, const wchar_t* name, const LKT::String& value,
                                  LKT::String& output, bool remove) const
{
    const DesignerNode* node = Node(index);
    if (!node || !name || !*name)
        return false;
    for (const wchar_t* ch = name; *ch; ++ch)
    {
        if (!NameChar(*ch))
            return false;
    }
    const DesignerAttribute* attr = node->Attribute(name);
    const LKT::String encoded = LKT::String(name) + L"=\"" + Escape(value) + L"\"";
    if (attr)
        output = Replace(m_source, attr->start, attr->end, remove ? LKT::String() : encoded);
    else if (remove)
        output = m_source;
    else
    {
        const LKT::usize at = node->openEnd - (node->selfClosing ? 2u : 1u);
        output = Replace(m_source, at, at, LKT::String(L" ") + encoded);
    }
    return true;
}

bool DesignerMarkup::InsertChild(int parent, const LKT::String& fragment,
                                 LKT::String& output, int before) const
{
    const DesignerNode* node = Node(parent);
    if (!node || fragment.IsEmpty())
        return false;
    int depth = 0;
    for (const DesignerNode* p = node; p; p = Node(p->parent))
        ++depth;
    LKT::String indent;
    for (int i = 0; i < depth; ++i)
        indent.Append(L"  ");
    LKT::String inserted = LKT::String(L"\r\n") + indent + fragment + L"\r\n";
    if (node->selfClosing)
    {
        LKT::String closeIndent;
        for (int i = 1; i < depth; ++i)
            closeIndent.Append(L"  ");
        output = Replace(m_source, node->openEnd - 2, node->openEnd,
            LKT::String(L">") + inserted + closeIndent + L"</" + node->tag + L">");
        return true;
    }
    LKT::usize at = node->closeStart;
    if (before >= 0)
    {
        if (!Node(before) || Node(before)->parent != parent)
            return false;
        at = Node(before)->start;
    }
    output = Replace(m_source, at, at, inserted);
    return true;
}

bool DesignerMarkup::RemoveNode(int index, LKT::String& output) const
{
    const DesignerNode* node = Node(index);
    if (!node || index == 0)
        return false;
    output = Replace(m_source, node->start, node->end, LKT::String());
    return true;
}

LKT::String DesignerMarkup::Fragment(int index) const
{
    const DesignerNode* node = Node(index);
    return node ? m_source.SubString(node->start, node->end - node->start) : LKT::String();
}

bool DesignerMarkup::MoveNode(int index, int parent, int before, LKT::String& output) const
{
    if (index <= 0 || !Node(parent) || IsDescendant(parent, index) || before == index)
        return false;
    LKT::String intermediate;
    if (!RemoveNode(index, intermediate))
        return false;
    int removed = 0;
    for (int i = index; i < Count() && IsDescendant(i, index); ++i)
        ++removed;
    const int newParent = parent > index ? parent - removed : parent;
    const int newBefore = before > index ? before - removed : before;
    DesignerMarkup updated;
    LKT::String error;
    return updated.Parse(intermediate, error) && updated.InsertChild(newParent, Fragment(index), output, newBefore);
}

bool DesignerMarkup::Rename(int index, const LKT::String& name, LKT::String& output) const
{
    const DesignerNode* node = Node(index);
    if (!node || name.IsEmpty() || (FindName(name) >= 0 && FindName(name) != index))
        return false;
    if (!(iswalpha(name.CStr()[0]) || name.CStr()[0] == L'_'))
        return false;
    for (LKT::usize i = 0; i < name.Length(); ++i)
    {
        if (!(iswalnum(name.CStr()[i]) || name.CStr()[i] == L'_'))
            return false;
    }
    const LKT::String old = node->Value(L"Name");
    SetAttribute(index, L"Name", name, output);
    // Rewrite only known name references, never arbitrary strings or resource keys.
    if (old.IsEmpty())
        return true;
    DesignerMarkup current;
    LKT::String error;
    if (!current.Parse(output, error))
        return false;
    for (int n = current.Count() - 1; n >= 0; --n)
    {
        for (int a = static_cast<int>(current.Node(n)->attributes.Count()) - 1; a >= 0; --a)
        {
            DesignerAttribute* attr = static_cast<DesignerAttribute*>(current.Node(n)->attributes.At(a));
            LKT::String value = attr->value;
            bool changed = false;
            if ((attr->name == L"TargetName" || attr->name == L"PlacementTarget" || attr->name == L"AnchorTarget") && value == old)
            {
                value = name;
                changed = true;
            }
            else if (value.StartsWith(L"{Binding"))
            {
                const wchar_t* found = wcsstr(value.CStr(), L"ElementName=");
                if (found)
                {
                    LKT::usize first = static_cast<LKT::usize>(found - value.CStr()) + 12u;
                    while (first < value.Length() && iswspace(value.CStr()[first]))
                        ++first;
                    LKT::usize last = first;
                    while (last < value.Length() && value.CStr()[last] != L',' && value.CStr()[last] != L'}' && !iswspace(value.CStr()[last]))
                        ++last;
                    if (value.SubString(first, last - first) == old)
                    {
                        value = Replace(value, first, last, name);
                        changed = true;
                    }
                }
            }
            if (changed)
            {
                current.SetAttribute(n, attr->name.CStr(), value, output);
                if (!current.Parse(output, error))
                    return false;
            }
        }
    }
    return true;
}
