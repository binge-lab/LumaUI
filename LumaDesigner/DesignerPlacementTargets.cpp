#include "DesignerPlacementTargets.h"
#include "DesignerCatalog.h"
#include <wchar.h>

namespace
{
    bool Update(DesignerMarkup& model, int node, const wchar_t* name,
                const LKT::String& value, bool remove, LKT::String& error)
    {
        LKT::String next;
        if (!model.SetAttribute(node, name, value, next, remove))
        {
            error = L"无法修改依附属性；原文档未改变。";
            return false;
        }
        return model.Parse(next, error);
    }

    bool EnsureName(DesignerMarkup& model, int node, LKT::String& name, LKT::String& error)
    {
        name = model.Node(node)->Value(L"Name");
        if (!name.IsEmpty())
        {
            return true;
        }
        name = model.UniqueName(model.Node(node)->tag.CStr());
        return Update(model, node, L"Name", name, false, error);
    }
}

bool DesignerPlacementTargets::IsTarget(const DesignerMarkup& model, int node)
{
    const DesignerNode* item = model.Node(node);
    if (node <= 0 || !item || !DesignerCatalog::IsVisual(item->tag) || item->tag == L"Badge")
    {
        return false;
    }
    // Matches Window::PlacementTargetViewport: floating panels and anything
    // inside them are NOT eligible. This also prevents self/descendant cycles.
    // Resources and animations describe templates/data, not live placement hosts.
    for (int current = node; current > 0; current = model.Node(current)->parent)
    {
        const LKT::String& tag = model.Node(current)->tag;
        if (tag == L"FloatPanel" || tag == L"Window.FloatPanels" || tag == L"Window.Badges" ||
            tag == L"Window.Caption" ||
            tag == L"Window.Resources" || tag == L"Window.Animations" || tag == L"ResourceDictionary" ||
            tag == L"ControlTemplate" || tag == L"Style")
        {
            return false;
        }
    }
    return true;
}

bool DesignerPlacementTargets::CanAssign(const DesignerMarkup& model, int panel, int target, LKT::String& error)
{
    error.Clear();
    const DesignerNode* item = model.Node(panel);
    if (!item || item->tag != L"FloatPanel")
    {
        error = L"请先选择一个 FloatPanel。";
        return false;
    }
    if (target == -1 || target == 0)
    {
        return true; // Clear association: Window is a host, not a UIElement name.
    }
    if (!IsTarget(model, target))
    {
        error = L"只能依附主页面中的实际控件；不能选择自身、其他浮层、浮层内部控件或资源节点。";
        return false;
    }
    return true;
}

LKT::String DesignerPlacementTargets::ReferenceName(const DesignerNode& panel)
{
    const DesignerAttribute* attribute = panel.Attribute(L"PlacementTarget");
    return attribute ? attribute->value : panel.Value(L"TargetName");
}

LKT::String DesignerPlacementTargets::Label(const DesignerMarkup& model, int node)
{
    if (node < 0 || node == 0)
    {
        return L"（不依附，使用整个 Window）";
    }
    const DesignerNode* item = model.Node(node);
    if (!item)
    {
        return L"（目标已不存在）";
    }
    LKT::String label = item->Value(L"Name");
    if (label.IsEmpty())
    {
        wchar_t number[32]{};
        swprintf(number, 32, L"%d", node);
        label = LKT::String(L"未命名 #") + number;
    }
    label.Append(LKT::String(L"  [") + item->tag + L"]");
    const LKT::String header = item->Value(L"Header");
    if (!header.IsEmpty())
    {
        label.Append(LKT::String(L"  ") + header.SubString(0, 32));
    }
    return label;
}

bool DesignerPlacementTargets::Assign(const DesignerMarkup& model, int panel, int target,
                                     LKT::String& output, LKT::String& error)
{
    output.Clear();
    if (!CanAssign(model, panel, target, error))
    {
        return false;
    }
    DesignerMarkup candidate;
    if (!candidate.Parse(model.Source(), error))
    {
        return false;
    }
    LKT::String name;
    if (target > 0 && !EnsureName(candidate, target, name, error))
    {
        return false;
    }
    // Canonicalize the legacy alias too; otherwise removing PlacementTarget
    // could accidentally reactivate an older TargetName from the same element.
    if (candidate.Node(panel)->Attribute(L"TargetName") &&
        !Update(candidate, panel, L"TargetName", L"", true, error))
    {
        return false;
    }
    if (!Update(candidate, panel, L"PlacementTarget", name, target <= 0, error))
    {
        return false;
    }
    output = candidate.Source();
    return true;
}

bool DesignerPlacementTargets::Insert(const DesignerMarkup& model, int target, const LKT::String& fragment,
                                     LKT::String& output, int& selection, LKT::String& error)
{
    output.Clear();
    selection = -1;
    error.Clear();
    if (target < -1 || (target > 0 && !IsTarget(model, target)))
    {
        error = L"请选择主页面中的依附控件，或选择 Window 创建全窗口浮层。";
        return false;
    }
    DesignerMarkup candidate, piece;
    if (!candidate.Parse(model.Source(), error) ||
        !piece.Parse(LKT::String(L"<Window>") + fragment + L"</Window>", error))
    {
        return false;
    }
    if (!piece.Node(1) || piece.Node(1)->tag != L"FloatPanel" || piece.Node(1)->parent != 0)
    {
        error = L"此插入入口只接受一个 FloatPanel 子树。";
        return false;
    }
    for (int i = 2; i < piece.Count(); ++i)
    {
        if (piece.Node(i)->parent == 0)
        {
            error = L"不能一次插入多个浮层根节点。";
            return false;
        }
    }
    const LKT::String panelName = piece.Node(1)->Value(L"Name");
    if (panelName.IsEmpty() || candidate.FindName(panelName) >= 0)
    {
        error = L"新 FloatPanel 必须有唯一 Name。";
        return false;
    }
    LKT::String targetName;
    if (target > 0)
    {
        // Reserve the panel name when generating a name for an unnamed target.
        targetName = candidate.Node(target)->Value(L"Name");
        if (targetName.IsEmpty())
        {
            targetName = candidate.UniqueName(candidate.Node(target)->tag.CStr());
            while (targetName == panelName || candidate.FindName(targetName) >= 0)
            {
                targetName.Append(L'_');
            }
            if (!Update(candidate, target, L"Name", targetName, false, error))
            {
                return false;
            }
        }
    }
    if (piece.Node(1)->Attribute(L"TargetName") && !Update(piece, 1, L"TargetName", L"", true, error))
    {
        return false;
    }
    if (!Update(piece, 1, L"PlacementTarget", targetName, target <= 0, error))
    {
        return false;
    }
    int collection = -1;
    for (int i = 1; i < candidate.Count(); ++i)
    {
        if (candidate.Node(i)->parent == 0 && candidate.Node(i)->tag == L"Window.FloatPanels")
        {
            collection = i;
            break;
        }
    }
    LKT::String next;
    const LKT::String xml = piece.Fragment(1);
    const bool inserted = collection >= 0
        ? candidate.InsertChild(collection, xml, next)
        : candidate.InsertChild(0, LKT::String(L"<Window.FloatPanels>\r\n") + xml + L"\r\n</Window.FloatPanels>", next);
    if (!inserted || !candidate.Parse(next, error))
    {
        if (error.IsEmpty())
        {
            error = L"无法添加 Window.FloatPanels；原文档未改变。";
        }
        return false;
    }
    selection = candidate.FindName(panelName);
    output = candidate.Source();
    return selection > 0;
}
