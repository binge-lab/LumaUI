#pragma once
#include "DesignerMarkup.h"
#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Xaml/XamlReader.h>

struct DesignerDropSite
{
    int parent = -1, before = -1;
    float x = 0, y = 0;
    int row = 0, column = 0;
};
struct DesignerGesture
{
    int node = -1;
    bool resize = false, move = false;
    float x = 0, y = 0, width = 0, height = 0;
};

// LumaUI windowless authoring surface. A hidden LumaUI Window owns the isolated
// document/resources; its visual tree is painted into the SAME shell D2D frame.
// No child HWND, GDI overlay or native scrollbars can cover popup menus.
class DesignerSurface final : public LUI::Control
{
public:
    static const UINT GestureMessage = WM_APP + 421;
    static const UINT SelectionMessage = WM_APP + 422;
    static const UINT DeleteMessage = WM_APP + 423;
    DesignerSurface();
    ~DesignerSurface() override;
    bool Load(const DesignerMarkup& model, const LUI::XamlWindowLoadOptions& options, LKT::String& error);
    void Clear();
    void Select(int node);
    int Selection() const
    {
        return m_selection;
    }
    LUI::UIElement* Element(int node) const;
    LUI::Window* Window() const
    {
        return m_window;
    }
    bool ContainsScreenPoint(POINT screen) const;
    DesignerDropSite DropSite(POINT screen, const LKT::String& childTag, int moving = -1) const;
    void ShowDropSite(const DesignerDropSite& site);
    void ClearDropSite();
    void SetEditingEnabled(bool enabled);
    bool TakeGesture(DesignerGesture& gesture);
    static LKT::String PreviewName(const DesignerMarkup& model, int node);
    void OnMouseDown(LUI::MouseEventArgs& args) override;
    void OnMouseMove(LUI::MouseEventArgs& args) override;
    void OnMouseUp(LUI::MouseEventArgs& args) override;
    void OnMouseCaptureLost() override;
    void OnMouseWheel(LUI::MouseWheelEventArgs& args) override;
    void OnKeyDown(LUI::KeyEventArgs& args) override;
    void OnPointerWithinChanged(bool value) override;
    LUI::CursorKind QueryCursor(LUI::Point point) const noexcept override;
    LUI::CursorKind QueryCapturedCursor(LUI::Point point) const noexcept override;
protected:
    LUI::Size MeasureOverride(const LUI::Size& available) override;
    void ArrangeOverride(const LUI::Size& size) override;
    void OnRender(LUI::RenderContext& context) override;
private:
    void RevealAncestors(LUI::UIElement* element);
    void LayoutView();
    int Pick(POINT screen) const;
    LUI::Point DocumentPoint(POINT screen) const;
    LUI::Point DocumentPoint(LUI::Point point) const;
    void DrawOverlay(LUI::RenderContext& context);
    void CancelGesture();
    LUI::Rect SelectionBounds() const;
    LUI::Rect ViewRect() const;
    LUI::Window* m_window = nullptr;
    const DesignerMarkup* m_model = nullptr;
    LKT::PointerArray m_elements;
    int m_selection = 0, m_dropParent = -1, m_dropBefore = -1;
    float m_viewWidth = 900, m_viewHeight = 600;
    bool m_enabled = true, m_pressed = false, m_dragging = false, m_resize = false, m_movable = false;
    LUI::Point m_start{};
    float m_startLeft = 0, m_startTop = 0;
    LUI::Rect m_startBounds{}, m_dragBounds{};
    DesignerGesture m_pending{};
    bool m_hasPending = false;
    LUI::ScrollState m_horizontal, m_vertical;
    LUI::OverlayScrollBars m_scrollbars;
};
