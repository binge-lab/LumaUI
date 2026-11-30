#include "DesignerTreeDrop.h"
#include "DesignerCatalog.h"
#include "DesignerPlacementTargets.h"

DesignerTreeDropTarget DesignerTreeDrop::Resolve(const DesignerMarkup& model, int moving, int hit,
                                                DesignerTreeDropMode mode)
{
    DesignerTreeDropTarget result;
    result.hit = hit;
    result.mode = mode;
    const DesignerNode* item = model.Node(moving);
    const DesignerNode* destination = model.Node(hit);
    if (!item || !destination || moving <= 0 || !DesignerCatalog::IsVisual(item->tag))
    {
        result.error = L"Only a visual element can be moved; select a target row.";
        return result;
    }
    if (moving == hit || model.IsDescendant(hit, moving))
    {
        result.error = L"An element cannot be moved into itself or one of its descendants.";
        return result;
    }
    if (item->tag == L"FloatPanel" && mode == DesignerTreeDropMode::Child &&
        destination->tag != L"Window.FloatPanels")
    {
        if (DesignerPlacementTargets::CanAssign(model, moving, hit, result.error))
        {
            result.parent = hit;
            result.placementTarget = true;
        }
        return result;
    }
    int parent = mode == DesignerTreeDropMode::Child ? hit : destination->parent;
    int before = mode == DesignerTreeDropMode::Before ? hit : -1;
    if (mode == DesignerTreeDropMode::After)
    {
        for (int i = hit + 1; i < model.Count(); ++i)
        {
            if (model.Node(i)->parent == parent)
            {
                before = i;
                break;
            }
        }
    }
    if (!DesignerCatalog::CanInsert(model, parent, item->tag, moving) || before == moving)
    {
        result.error = L"This container does not accept the element (or the order is unchanged). Drop a Button on TabItem, not TabControl.";
        return result;
    }
    if (mode == DesignerTreeDropMode::Child && item->parent == parent)
    {
        bool alreadyLast = true;
        for (int i = moving + 1; i < model.Count(); ++i)
        {
            if (model.Node(i)->parent == parent)
                alreadyLast = false;
        }
        if (alreadyLast)
        {
            result.error = L"The element is already the last child of this container.";
            return result;
        }
    }
    result.parent = parent;
    result.before = before;
    return result;
}

bool DesignerTreeDrop::Move(const DesignerMarkup& model, int moving, const DesignerTreeDropTarget& target,
                           LKT::String& output, int& selection, LKT::String& error)
{
    const DesignerTreeDropTarget checked = Resolve(model, moving, target.hit, target.mode);
    if (checked.parent < 0 || checked.parent != target.parent || checked.before != target.before ||
        checked.placementTarget != target.placementTarget)
    {
        error = checked.error.IsEmpty() ? LKT::String(L"The tree changed during the drag; please retry.") : checked.error;
        return false;
    }
    if (checked.placementTarget)
    {
        selection = moving;
        return DesignerPlacementTargets::Assign(model, moving, target.parent, output, error);
    }
    const DesignerNode* item = model.Node(moving);
    const DesignerNode* destination = model.Node(target.parent);
    const bool differentParent = item->parent != target.parent;
    const LKT::String oldParent = model.Node(item->parent)->tag;
    const LKT::String newParent = destination->tag;
    DesignerMarkup working;
    if (!working.Parse(model.Source(), error))
        return false;
    LKT::String text;
    LKT::String name = item->Value(L"Name");
    if (name.IsEmpty())
    {
        name = working.UniqueName(item->tag.CStr());
        if (!working.SetAttribute(moving, L"Name", name, text) || !working.Parse(text, error))
            return false;
    }
    if (!working.MoveNode(moving, target.parent, target.before, text) || !working.Parse(text, error))
    {
        error = L"Unable to move the source range; the previous document is unchanged.";
        return false;
    }
    selection = working.FindName(name);
    if (differentParent)
    {
        // Spatial coordinates are meaningful only in the corresponding parent.
        // Keep normal properties, events, resources and the moved subtree intact.
        const wchar_t* names[] = {L"Canvas.Left", L"Canvas.Top", L"Grid.Row", L"Grid.Column", L"Grid.RowSpan", L"Grid.ColumnSpan"};
        for (int i = 0; i < 6; ++i)
        {
            const bool remove = i < 2 ? newParent != L"Canvas" : true;
            if (remove && working.Node(selection)->Attribute(names[i]))
            {
                if (!working.SetAttribute(selection, names[i], L"", text, true) || !working.Parse(text, error))
                    return false;
            }
        }
        if (newParent == L"Canvas" && oldParent != L"Canvas")
        {
            for (int i = 0; i < 2; ++i)
            {
                if (!working.SetAttribute(selection, names[i], L"24", text) || !working.Parse(text, error))
                    return false;
            }
        }
        // Dropping by tree into Grid defaults to its first cell. A spatial drop
        // onto the canvas continues to use the existing hit-tested row/column.
    }
    output = working.Source();
    return true;
}
