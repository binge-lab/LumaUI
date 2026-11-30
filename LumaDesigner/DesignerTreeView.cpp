#include "DesignerTreeView.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>

DesignerTreeView::DesignerTreeView()
{
    SetShowIcon(true);
    SetShowLine(true);
    SetBlockNode(true);
    SetDraggable(false);
    SetClipToBounds(true);
    SetPadding({4, 4, 4, 4});
}

DesignerTreeView::~DesignerTreeView()
{
    if (OwningWindow())
        OwningWindow()->UnregisterAnimationClient(this);
}

void DesignerTreeView::SetDragHandler(DragHandler handler, void* context)
{
    m_drag = handler;
    m_dragContext = context;
}

void DesignerTreeView::SetActivateHandler(ActivateHandler handler, void* context)
{
    m_activate = handler;
    m_activateContext = context;
}

void DesignerTreeView::AttachToWindow(LUI::Window* window)
{
    if (OwningWindow())
        OwningWindow()->UnregisterAnimationClient(this);
    LUI::TreeView::AttachToWindow(window);
    if (window)
        window->RegisterAnimationClient(this);
}

void DesignerTreeView::SetDropMark(int node, int edge, bool valid)
{
    if (node == m_dropNode && edge == m_dropEdge && valid == m_dropValid)
        return;
    m_dropNode = node;
    m_dropEdge = edge;
    m_dropValid = valid;
    InvalidateVisual();
}

void DesignerTreeView::SetDragAllowed(bool allowed)
{
    m_dragAllowed = allowed;
    if (!allowed)
        CancelDrag();
}

void DesignerTreeView::CancelDrag()
{
    const bool active = m_dragging;
    const int node = m_pressedNode;
    m_dragging = false;
    m_pressedNode = -1;
    if (active && m_drag)
        m_drag(*this, DragPhase::Cancel, node, m_position, m_dragContext);
    InvalidateCursor();
}

void DesignerTreeView::OnMouseDown(LUI::MouseEventArgs& args)
{
    const bool structural = IsNodeSwitcherAt(args.position) || IsScrollBarAt(args.position);
    LUI::TreeView::OnMouseDown(args);
    m_pressedNode = structural || !m_dragAllowed ? -1 : HitTestNode(args.position);
    m_start = m_position = args.position;
}

void DesignerTreeView::OnMouseMove(LUI::MouseEventArgs& args)
{
    m_position = args.position;
    if (!m_dragging)
    {
        LUI::TreeView::OnMouseMove(args);
        const float dx = args.position.x - m_start.x, dy = args.position.y - m_start.y;
        if (m_pressedNode >= 0 && args.leftButtonDown && m_dragAllowed &&
            dx * dx + dy * dy >= 25.0f && m_drag)
            m_dragging = m_drag(*this, DragPhase::Begin, m_pressedNode, args.position, m_dragContext);
    }
    if (m_dragging && m_drag)
    {
        m_dropAccepted = m_drag(*this, DragPhase::Move, m_pressedNode, args.position, m_dragContext);
        args.handled = true;
        InvalidateCursor();
    }
}

void DesignerTreeView::OnMouseUp(LUI::MouseEventArgs& args)
{
    const bool active = m_dragging;
    const int node = m_pressedNode;
    m_dragging = false;
    m_pressedNode = -1;
    LUI::TreeView::OnMouseUp(args);
    if (active && m_drag)
        m_drag(*this, DragPhase::End, node, args.position, m_dragContext);
    args.handled = true;
    InvalidateCursor();
}

void DesignerTreeView::OnMouseDoubleClick(LUI::MouseEventArgs& args)
{
    if (IsNodeSwitcherAt(args.position) || IsScrollBarAt(args.position))
        return;
    const int node = HitTestNode(args.position);
    if (node >= 0 && m_activate)
        m_activate(*this, node, m_activateContext);
    args.handled = true;
}

void DesignerTreeView::OnMouseCaptureLost()
{
    // Base mouse-up clears its scrollbar/pressed bookkeeping, but the base
    // reparent feature is disabled. No model mutation occurs on cancellation.
    LUI::MouseEventArgs args{};
    LUI::TreeView::OnMouseUp(args);
    CancelDrag();
}

void DesignerTreeView::OnPreviewKeyDown(LUI::KeyEventArgs& args)
{
    if (args.virtualKey == VK_ESCAPE && m_dragging)
    {
        CancelDrag();
        args.handled = true;
    }
}

void DesignerTreeView::OnMasterAnimationTick(unsigned long long)
{
    if (m_dragging && m_drag)
        m_drag(*this, DragPhase::Tick, m_pressedNode, m_position, m_dragContext);
}

LUI::CursorKind DesignerTreeView::QueryCursor(LUI::Point point) const noexcept
{
    if (m_dragging)
        return m_dropAccepted ? LUI::CursorKind::Cross : LUI::CursorKind::No;
    return LUI::TreeView::QueryCursor(point);
}

void DesignerTreeView::OnRender(LUI::RenderContext& context)
{
    LUI::TreeView::OnRender(context);
    const LUI::Rect row = NodeBounds(m_dropNode);
    if (row.width <= 0 || !m_dropValid)
        return;
    const LUI::Color color = ResolveThemeColor(LUI::ThemeColorRole::Accent, LUI::Color::FromRgb(22, 119, 255));
    if (m_dropEdge == 0)
        context.DrawRoundedRectangle(row, 4, color, 2);
    else
    {
        const float y = m_dropEdge < 0 ? row.y : row.y + row.height;
        context.DrawLine({row.x, y}, {row.x + row.width, y}, color, 2);
    }
}

LUI::CursorKind DesignerTreeView::QueryCapturedCursor(LUI::Point point) const noexcept
{
    return m_dragging ? QueryCursor(point) : LUI::CursorKind::Auto;
}
