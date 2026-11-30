#pragma once

#include <LumaUI/UI/Panel.h>

namespace LUI
{
    class Collapse;

    enum class CollapseTrigger
    {
        Header,
        Icon,
        Disabled
    };

    enum class CollapseArrowPlacement
    {
        Start,
        End
    };

    // An expander is a real multi-child layout container, not a text-only menu row.
    // Collapsing preserves its children, values and ownership.
    class CollapseItem final : public Panel
    {
    public:
        typedef void (*ExpandedChangedHandler)(CollapseItem&, bool expanded, void* context);

        CollapseItem();
        ~CollapseItem() override;
        bool SetKey(const LKT::String& value);
        const LKT::String& Key() const noexcept;
        void SetHeader(const LKT::String& value);
        const LKT::String& Header() const noexcept;
        void SetIcon(const LKT::String& value);
        const LKT::String& IconName() const noexcept;
        void SetExpanded(bool value);
        bool IsExpanded() const noexcept;
        void Toggle();
        void SetCollapsible(CollapseTrigger value) noexcept;
        CollapseTrigger Collapsible() const noexcept;
        void SetShowArrow(bool value) noexcept;
        bool ShowArrow() const noexcept;
        // On success this item owns extra; rejected elements remain caller-owned.
        // Use before showing the Window, not while an extra's event is dispatching.
        bool SetExtra(UIElement* extra);
        UIElement* Extra() const noexcept;
        void SetExpandedChangedHandler(ExpandedChangedHandler handler, void* context = nullptr) noexcept;
        Rect HeaderBounds() const noexcept;
        Rect ArrowBounds() const noexcept;
        Rect BodyBounds() const noexcept;
        float ExpansionProgress() const noexcept;

        void AttachToWindow(Window* window) override;
        UIElement* FindName(const LKT::String& name) override;
        UIElement* HitTest(Point point) override;
        bool AcceptsPointerAction(Point point) const noexcept override;
        CursorKind QueryCursor(Point point) const noexcept override;
        bool PresentsChild(const UIElement* child) const noexcept override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        bool ProcessAccessKey(wchar_t key) override;
        LKT::usize AutomationChildCount() const noexcept override;
        UIElement* AutomationChildAt(LKT::usize index) const noexcept override;
        bool GetFocusVisual(Rect& rect, float& radius) const noexcept override;
        float FocusVisualPadding() const noexcept override;
        bool ProvidesOpaqueCoverage(Rect& coverage) const noexcept override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseCaptureLost() override;
        void OnKeyDown(KeyEventArgs& args) override;
        void OnMasterAnimationTick(unsigned long long now) override;

    protected:
        Size MeasureOverride(const Size& available) override;
        void ArrangeOverride(const Size& size) override;
        void OnRender(RenderContext& context) override;
        void OnRenderBorder(RenderContext& context) override;

    private:
        friend class Collapse;
        Collapse* Owner() const noexcept;
        void ChangeExpanded(bool value);
        void FinishAnimation();
        void EvacuateBodyInteraction();
        bool CanToggle() const noexcept;
        bool IsHeaderAction(Point point) const noexcept;
        float HeaderHeight() const noexcept;
        Thickness BodyPadding() const noexcept;
        CollapseArrowPlacement ArrowPlacement() const noexcept;
        bool Ghost() const noexcept;
        bool Bordered() const noexcept;
        float EvaluateProgress(unsigned long long now) const noexcept;
        LKT::String m_key;
        LKT::String m_header;
        LKT::String m_icon;
        UIElement* m_extra = nullptr;
        CollapseTrigger m_trigger = CollapseTrigger::Header;
        bool m_triggerExplicit = false;
        bool m_expanded = false;
        bool m_showArrow = true;
        bool m_hot = false;
        bool m_down = false;
        bool m_changing = false;
        bool m_animating = false;
        float m_progress = 0.0f;
        float m_from = 0.0f;
        float m_bodyHeight = 0.0f;
        unsigned int m_duration = 0;
        unsigned long long m_start = 0;
        Rect m_extraBounds{};
        ExpandedChangedHandler m_changed = nullptr;
        void* m_context = nullptr;
    };
}
