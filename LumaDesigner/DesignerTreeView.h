#pragma once
#include <LumaUI/UI/TreeView.h>

// Real LumaUI TreeView with external authoring drag/drop. It never changes its
// own parents: DesignerMarkup validates and commits a source transaction first.
class DesignerTreeView final : public LUI::TreeView
{
public:
    enum class DragPhase
    {
        Begin, Move, End, Cancel, Tick
    };
    typedef bool (*DragHandler)(DesignerTreeView&, DragPhase, int node, LUI::Point, void*);
    typedef void (*ActivateHandler)(DesignerTreeView&, int node, void*);
    DesignerTreeView();
    ~DesignerTreeView() override;
    void SetDragHandler(DragHandler handler, void* context);
    void SetActivateHandler(ActivateHandler handler, void* context);
    void SetDropMark(int node, int edge, bool valid);
    // -1 before, 0 child, +1 after
    void SetDragAllowed(bool allowed);
    void CancelDrag();
    void AttachToWindow(LUI::Window* window) override;
    void OnMasterAnimationTick(unsigned long long now) override;
    void OnMouseDown(LUI::MouseEventArgs& args) override;
    void OnMouseMove(LUI::MouseEventArgs& args) override;
    void OnMouseUp(LUI::MouseEventArgs& args) override;
    void OnMouseDoubleClick(LUI::MouseEventArgs& args) override;
    void OnMouseCaptureLost() override;
    void OnPreviewKeyDown(LUI::KeyEventArgs& args) override;
    LUI::CursorKind QueryCursor(LUI::Point point) const noexcept override;
    LUI::CursorKind QueryCapturedCursor(LUI::Point point) const noexcept override;
    void SetDropAccepted(bool value)
    {
        m_dropAccepted = value;
        InvalidateCursor();
    }
protected:
    void OnRender(LUI::RenderContext& context) override;
private:
    DragHandler m_drag = nullptr;
    ActivateHandler m_activate = nullptr;
    void* m_dragContext = nullptr;
    void* m_activateContext = nullptr;
    int m_pressedNode = -1, m_dropNode = -1, m_dropEdge = 0;
    LUI::Point m_start{}, m_position{};
    bool m_dragAllowed = true, m_dragging = false, m_dropAccepted = false, m_dropValid = false;
};
