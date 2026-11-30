#include "DesignerPropertyList.h"
#include "DesignerPlacementTargets.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/UI/PopupMenu.h>
#include <LumaKit/Core/Utility.h>
#include <wchar.h>
#include <math.h>

namespace
{
    const wchar_t* Groups[] = {L"标识", L"窗口", L"尺寸与位置", L"布局", L"外观", L"内容", L"数据",
                               L"按钮", L"交互", L"标签页", L"折叠", L"导航", L"浮层", L"其他已设属性"};
    int GroupIndex(const wchar_t* name)
    {
        for (int i = 0; i < 14; ++i)
        {
            if (wcscmp(name, Groups[i]) == 0)
                return i;
        }
        return 13;
    }
}

DesignerPropertyList::DesignerPropertyList()
{
    SetClipToBounds(true);
    m_list = new LUI::ListView();
    m_list->SetViewMode(LUI::ListViewMode::Details);
    m_list->AddColumn(L"属性", 128);
    m_list->AddColumn(L"值（双击 / F2）", 180);
    m_list->SetRowHeight(30);
    m_list->SetGroupHeaderHeight(28);
    m_list->SetStickyGroupHeaders(true);
    m_list->SetItemDoubleClickHandler(DoubleClick, this);
    m_list->SetInputEventHandler(Input, this);
    AddChild(m_list);
    m_text = new LUI::TextBox();
    m_text->SetSubmitHandler(Submit, this);
    m_text->SetInputEventHandler(Input, this);
    m_text->SetMaxLength(65536);
    m_text->SetPadding({6, 2, 6, 2});
    AddChild(m_text);
    m_choice = new LUI::ComboBox();
    m_choice->SetEditable(false);
    m_choice->SetSelectionChangedHandler(Choice, this);
    m_choice->SetInputEventHandler(Input, this);
    AddChild(m_choice);
}

DesignerPropertyList::~DesignerPropertyList()
{
    delete[] m_targetNodes;
    ClearRows();
}

void DesignerPropertyList::Initialize(ApplyHandler handler, void* context, PlacementTargetHandler targetHandler)
{
    m_apply = handler;
    m_context = context;
    m_applyTarget = targetHandler;
}

void DesignerPropertyList::ClearRows()
{
    for (LKT::usize i = 0; i < m_rows.Count(); ++i)
        delete static_cast<Row*>(m_rows.At(i));
    m_rows.Clear();
}

void DesignerPropertyList::AddRow(int group, const wchar_t* name, const LKT::String& value,
                                 const DesignerPropertyInfo* info, bool isExplicit, bool readOnly)
{
    Row* row = new Row();
    row->name = name;
    row->value = value;
    row->info = info;
    row->explicitValue = isExplicit;
    row->readOnly = readOnly;
    row->group = group;
    if (!m_rows.Add(row))
    {
        delete row;
        return;
    }
    const int index = m_list->AddItem(row->name);
    m_list->SetItemText(index, 1, !isExplicit && !readOnly ? LKT::String(L"(默认) ") + value : value);
}

bool DesignerPropertyList::Group(LUI::ListView&, int index, LKT::String& key, void* context)
{
    const Row* row = static_cast<const Row*>(static_cast<DesignerPropertyList*>(context)->m_rows.At(index));
    if (!row)
        return false;
    key = Groups[row->group];
    return true;
}

void DesignerPropertyList::Show(const DesignerMarkup* model, int node, const LKT::String& bounds)
{
    CancelEdit();
    m_node = node;
    m_model = model;
    m_loading = true;
    m_list->SetGroupKeyHandler(nullptr);
    m_list->ClearItems();
    ClearRows();
    const DesignerNode* element = model ? model->Node(node) : nullptr;
    if (element)
    {
        AddRow(0, L"类型", element->tag, nullptr, true, true);
        AddRow(0, L"实际 Bounds", bounds, nullptr, true, true);
        for (int i = 0; i < DesignerCatalog::PropertyCount(); ++i)
        {
            const DesignerPropertyInfo* info = DesignerCatalog::PropertyAt(i);
            if (!DesignerCatalog::Supports(*info, element->tag))
                continue;
            const DesignerAttribute* attr = element->Attribute(info->name);
            if (!attr && info->kind == DesignerValueKind::PlacementTarget)
            {
                attr = element->Attribute(L"TargetName");
            }
            AddRow(GroupIndex(info->category), info->name, attr ? attr->value : LKT::String(info->defaultValue),
                   info, attr != nullptr);
        }
        if (element->tag == L"FloatPanel")
        {
            const LKT::String reference = DesignerPlacementTargets::ReferenceName(*element);
            const int target = reference.IsEmpty() ? -1 : model->FindName(reference);
            const LKT::String status = reference.IsEmpty() ? LKT::String(L"整个 Window") :
                (DesignerPlacementTargets::IsTarget(*model, target) ? DesignerPlacementTargets::Label(*model, target) :
                 LKT::String(L"未找到可用目标：") + reference);
            AddRow(GroupIndex(L"浮层"), L"依附状态", status, nullptr, true, true);
            AddRow(GroupIndex(L"浮层"), L"依附操作", L"双击 PlacementTarget 选择控件；树中拖到目标行中部也可依附。", nullptr, true, true);
        }
        for (LKT::usize i = 0; i < element->attributes.Count(); ++i)
        {
            const DesignerAttribute* attr = static_cast<DesignerAttribute*>(element->attributes.At(i));
            if (element->tag == L"FloatPanel" && attr->name == L"TargetName")
            {
                continue; // Present the legacy alias in the canonical placement row.
            }
            if (!DesignerCatalog::Property(element->tag, attr->name.CStr()))
                AddRow(13, attr->name.CStr(), attr->value, nullptr, true, attr->name.StartsWith(L"xmlns"));
        }
    }
    m_list->SetGrouping(Group, LUI::ListViewGroupDirection::Ascending, this);
    m_list->ScrollToOffset(0);
    m_loading = false;
    InvalidateLayout();
    InvalidateVisual();
}

void DesignerPropertyList::SetEditingEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!enabled)
        CancelEdit();
}

void DesignerPropertyList::Post(unsigned int command)
{
    if (OwningWindow())
        ::PostMessageW(OwningWindow()->Handle(), CommandMessage, command, static_cast<LPARAM>(m_serial));
}

void DesignerPropertyList::DoubleClick(LUI::ListView& sender, int row, void* context)
{
    sender.SetSelectedIndex(row);
    static_cast<DesignerPropertyList*>(context)->Post(Begin);
}

void DesignerPropertyList::Submit(LUI::TextBox&, const LKT::String&, void* context)
{
    static_cast<DesignerPropertyList*>(context)->Post(Commit);
}

void DesignerPropertyList::Choice(LUI::Selector&, int, int, void* context)
{
    DesignerPropertyList* self = static_cast<DesignerPropertyList*>(context);
    if (!self->m_loading && self->m_editRow >= 0)
        self->Post(Commit);
}

void DesignerPropertyList::MenuCommand(unsigned int command, void* context)
{
    static_cast<DesignerPropertyList*>(context)->Post(command);
}

void DesignerPropertyList::Input(LUI::UIElement& sender, LUI::InputEventKind kind,
                                const LUI::RoutedEventArgs& args, void* context)
{
    DesignerPropertyList* self = static_cast<DesignerPropertyList*>(context);
    if (kind == LUI::InputEventKind::KeyDown)
    {
        const LUI::KeyEventArgs& key = static_cast<const LUI::KeyEventArgs&>(args);
        if (&sender == self->m_list && (key.virtualKey == VK_F2 || key.virtualKey == VK_RETURN))
            self->Post(Begin);
        else if (self->IsEditing(&sender) && key.virtualKey == VK_ESCAPE)
            self->Post(Cancel);
        else if (&sender == self->m_choice && key.virtualKey == VK_RETURN && !self->m_choice->IsOpen())
            self->Post(Commit);
    }
    if (kind == LUI::InputEventKind::ContextMenu && &sender == self->m_list && self->OwningWindow())
    {
        const LUI::ContextMenuEventArgs& menuArgs = static_cast<const LUI::ContextMenuEventArgs&>(args);
        if (!menuArgs.keyboard)
        {
            const int item = self->m_list->HitTestItem(menuArgs.position);
            if (item >= 0)
                self->m_list->SetSelectedIndex(item);
        }
        LUI::PopupMenu menu;
        const Row* row = static_cast<Row*>(self->m_rows.At(self->m_list->SelectedIndex()));
        menu.AddItem(Begin, L"编辑值", L"Edit", L"F2", self->m_enabled && row && !row->readOnly);
        menu.AddItem(Reset, L"恢复默认", L"Refresh", L"", self->m_enabled && row && !row->readOnly && row->explicitValue);
        const LUI::Rect item = self->m_list->ItemBounds(self->m_list->SelectedIndex());
        const LUI::Point point = menuArgs.keyboard ? LUI::Point{item.x, item.y + item.height} : menuArgs.position;
        menu.Show(*self->OwningWindow(), point, MenuCommand, self, self->m_list, true);
    }
}

void DesignerPropertyList::ProcessCommand(unsigned int command, unsigned int serial)
{
    if (serial != m_serial)
        return;
    switch (command)
    {
    case Begin:
        BeginEdit(m_list->SelectedIndex());
        break;
    case Commit:
        CommitEdit();
        break;
    case Cancel:
        CancelEdit();
        break;
    case Reset:
        ResetSelected();
        break;
    default:
        break;
    }
}

void DesignerPropertyList::BeginEdit(int index)
{
    CancelEdit();
    if (!m_enabled || index < 0 || static_cast<LKT::usize>(index) >= m_rows.Count())
        return;
    Row* row = static_cast<Row*>(m_rows.At(index));
    if (row->readOnly)
        return;
    m_list->ScrollToIndex(index);
    m_editNode = m_node;
    m_editRow = index;
    m_reference = row->info && row->info->kind == DesignerValueKind::PlacementTarget;
    m_combo = m_reference || (row->info &&
        (row->info->kind == DesignerValueKind::Choice || row->info->kind == DesignerValueKind::Boolean) &&
        !row->value.StartsWith(L"{"));
    if (m_reference && !m_model)
    {
        CancelEdit();
        return;
    }
    m_loading = true;
    if (m_reference)
    {
        delete[] m_targetNodes;
        m_targetNodes = new int[(m_model ? m_model->Count() : 0) + 2];
        m_targetCount = 1;
        m_targetNodes[0] = -1;
        m_choice->ClearItems();
        m_choice->AddItem(DesignerPlacementTargets::Label(*m_model, -1));
        int chosen = row->value.IsEmpty() ? 0 : -1;
        for (int target = 1; m_model && target < m_model->Count(); ++target)
        {
            if (!DesignerPlacementTargets::IsTarget(*m_model, target))
            {
                continue;
            }
            m_targetNodes[m_targetCount] = target;
            m_choice->AddItem(DesignerPlacementTargets::Label(*m_model, target));
            if (!row->value.IsEmpty() && m_model->Node(target)->Value(L"Name") == row->value)
            {
                chosen = m_targetCount;
            }
            ++m_targetCount;
        }
        if (chosen < 0)
        {
            // Preserve unresolved/dynamic references. Opening the editor must
            // never silently attach to the first control or erase a saved value.
            chosen = m_targetCount;
            m_targetNodes[m_targetCount++] = -2;
            m_choice->AddItem(LKT::String(L"（保留原引用） ") + row->value);
        }
        m_choice->SetSelectedIndex(chosen);
    }
    else if (m_combo)
    {
        m_choice->ClearItems();
        const wchar_t* start = row->info->choices;
        int chosen = -1, indexValue = 0;
        while (*start)
        {
            const wchar_t* end = wcschr(start, L'|');
            if (!end)
                end = start + wcslen(start);
            const LKT::String option(start, static_cast<LKT::usize>(end - start));
            m_choice->AddItem(option);
            if (row->value == option)
                chosen = indexValue;
            ++indexValue;
            start = *end ? end + 1 : end;
        }
        // Preserve expressions/unknown enum tokens instead of silently choosing the first.
        if (chosen < 0)
        {
            m_choice->AddItem(row->value);
            chosen = indexValue;
        }
        m_choice->SetSelectedIndex(chosen);
    }
    else
        m_text->SetText(row->value);
    m_loading = false;
    ArrangeEditor();
    if (m_combo)
        m_choice->Focus();
    else
    {
        m_text->Focus();
        m_text->SelectAll();
    }
    InvalidateVisual();
}

void DesignerPropertyList::CancelEdit()
{
    ++m_serial;
    const bool active = m_editRow >= 0;
    LUI::UIElement* editor = m_combo ? static_cast<LUI::UIElement*>(m_choice) : m_text;
    m_editRow = -1;
    m_visibleEditor = false;
    if (active && OwningWindow())
        OwningWindow()->DeactivateSubtree(editor, m_list);
    // Editors remain alive, including while their menu's posted close runs.
    InvalidateVisual();
}

bool DesignerPropertyList::IsEditing(const LUI::UIElement* element) const
{
    return m_editRow >= 0 && (element == m_text || element == m_choice);
}

void DesignerPropertyList::Error(const LKT::String& message)
{
    ::MessageBoxW(OwningWindow() ? OwningWindow()->Handle() : nullptr, message.CStr(), L"属性修改未应用", MB_OK | MB_ICONWARNING);
}

void DesignerPropertyList::CommitEdit()
{
    if (!m_enabled || m_editRow < 0 || static_cast<LKT::usize>(m_editRow) >= m_rows.Count())
        return;
    const Row* row = static_cast<Row*>(m_rows.At(m_editRow));
    if (m_reference)
    {
        const int choice = m_choice->SelectedIndex();
        if (choice < 0 || choice >= m_targetCount)
        {
            return;
        }
        const int target = m_targetNodes[choice];
        const int node = m_editNode;
        LKT::String error;
        if (target == -2)
        {
            CancelEdit(); // Keep an unresolved/expression value unchanged.
            return;
        }
        if (!m_model || !DesignerPlacementTargets::CanAssign(*m_model, node, target, error))
        {
            Error(error);
            return;
        }
        CancelEdit();
        if (m_applyTarget)
        {
            if (!m_applyTarget(m_context, node, target, error))
            {
                Error(error);
            }
        }
        else
        {
            Error(L"当前宿主未连接依附编辑回调，未修改文档。");
        }
        return;
    }
    const LKT::String name = row->name;
    const int node = m_editNode;
    const LKT::String* selected = m_choice->SelectedItem();
    const LKT::String value = m_combo ? (selected ? *selected : row->value) : m_text->Text();
    LKT::String error;
    if (row->info && !DesignerCatalog::Validate(*row->info, value, error))
    {
        Error(error);
        return;
    }
    const bool remove = row->info && row->info->kind == DesignerValueKind::Dimension && value == L"Auto";
    const bool same = !remove && row->explicitValue && value == row->value;
    CancelEdit();
    if (!same && m_apply && !m_apply(m_context, node, name, value, remove, error))
        Error(error);
}

void DesignerPropertyList::ResetSelected()
{
    const Row* row = static_cast<Row*>(m_rows.At(m_list->SelectedIndex()));
    if (!m_enabled || !row || row->readOnly || !row->explicitValue)
        return;
    const LKT::String name = row->name;
    const int node = m_node;
    const bool placement = row->info && row->info->kind == DesignerValueKind::PlacementTarget;
    CancelEdit();
    LKT::String error;
    if (placement && m_applyTarget)
    {
        if (!m_applyTarget(m_context, node, -1, error))
        {
            Error(error);
        }
        return;
    }
    if (m_apply && !m_apply(m_context, node, name, LKT::String(), true, error))
        Error(error);
}

bool DesignerPropertyList::ArrangeEditor()
{
    m_visibleEditor = false;
    if (m_editRow < 0)
        return false;
    LUI::Rect rect = m_list->ItemBounds(m_editRow);
    rect.x += m_list->ColumnWidth(0);
    rect.width -= m_list->ColumnWidth(0);
    // Do not put an editor over a header, clipped row or outside the inspector.
    if (rect.width <= 16 || rect.y < Bounds().y + 32 || rect.y + rect.height > Bounds().y + Bounds().height)
        return false;
    rect.width = LKT::Min(rect.width, Bounds().x + Bounds().width - rect.x - 2);
    LUI::UIElement* editor = m_combo ? static_cast<LUI::UIElement*>(m_choice) : m_text;
    editor->Measure({rect.width, rect.height});
    editor->Arrange(rect);
    m_visibleEditor = true;
    return true;
}

LUI::Size DesignerPropertyList::MeasureOverride(const LUI::Size& available)
{
    m_list->Measure(available);
    return m_list->DesiredSize();
}

void DesignerPropertyList::ArrangeOverride(const LUI::Size&)
{
    const float width = Bounds().width;
    const float first = width > 330 ? 142.0f : 120.0f;
    const float second = LKT::Max(80.0f, width - first - 12.0f);
    if (fabsf(m_list->ColumnWidth(0) - first) > 0.1f)
        m_list->SetColumnWidth(0, first);
    if (fabsf(m_list->ColumnWidth(1) - second) > 0.1f)
        m_list->SetColumnWidth(1, second);
    m_list->Arrange(Bounds());
    ArrangeEditor();
}

void DesignerPropertyList::OnRender(LUI::RenderContext& context)
{
    m_list->Render(context);
    if (ArrangeEditor())
        (m_combo ? static_cast<LUI::UIElement*>(m_choice) : m_text)->Render(context);
}

LUI::UIElement* DesignerPropertyList::HitTest(LUI::Point point)
{
    if (!Bounds().Contains(point))
        return nullptr;
    if (m_visibleEditor)
    {
        LUI::UIElement* editor = m_combo ? static_cast<LUI::UIElement*>(m_choice) : m_text;
        if (LUI::UIElement* hit = editor->HitTest(point))
            return hit;
    }
    return m_list->HitTest(point);
}

void DesignerPropertyList::CollectFocusable(LKT::PointerArray& elements)
{
    m_list->CollectFocusable(elements);
    if (m_editRow >= 0 && m_visibleEditor)
        (m_combo ? static_cast<LUI::UIElement*>(m_choice) : m_text)->CollectFocusable(elements);
}
