#pragma once

#include <LumaUI/UI/CollapseItem.h>

namespace LUI
{
    // Vertical expander group. Active keys use '|' separators; keys must be unique.
    class Collapse final : public Panel
    {
    public:
        typedef void (*ChangeHandler)(Collapse& sender, const LKT::String& activeKeys, void* context);
        Collapse();
        // Takes ownership only on success. Prefer this over inherited AddChild.
        CollapseItem* AddItem(CollapseItem* item);
        CollapseItem* FindItem(const LKT::String& key) const noexcept;
        void SetAccordion(bool value);
        bool Accordion() const noexcept;
        bool SetActiveKeys(const LKT::String& keys);
        LKT::String ActiveKeys() const;
        bool SetItemExpanded(const LKT::String& key, bool value);
        void SetGhost(bool value) noexcept;
        bool Ghost() const noexcept;
        void SetBordered(bool value) noexcept;
        bool Bordered() const noexcept;
        void SetCollapsible(CollapseTrigger value) noexcept;
        CollapseTrigger Collapsible() const noexcept;
        void SetExpandIconPlacement(CollapseArrowPlacement value) noexcept;
        CollapseArrowPlacement ExpandIconPlacement() const noexcept;
        void SetHeaderHeight(float value) noexcept;
        float HeaderHeight() const noexcept;
        void SetContentPadding(const Thickness& value) noexcept;
        const Thickness& ContentPadding() const noexcept;
        void SetItemSpacing(float value) noexcept;
        float ItemSpacing() const noexcept;
        void SetAnimationEnabled(bool value) noexcept;
        bool AnimationEnabled() const noexcept;
        void SetAnimationDuration(unsigned int value) noexcept;
        unsigned int AnimationDuration() const noexcept;
        void SetChangeHandler(ChangeHandler handler, void* context = nullptr) noexcept;
        void AttachToWindow(Window* window) override;

    protected:
        Size MeasureOverride(const Size& available) override;
        void ArrangeOverride(const Size& size) override;

    private:
        friend class CollapseItem;
        void RequestExpanded(CollapseItem* item, bool expanded);
        void NotifyChange();
        bool FocusHeader(CollapseItem* from, int direction, bool endpoint);
        bool m_accordion = false;
        bool m_ghost = false;
        bool m_bordered = true;
        bool m_animationEnabled = true;
        bool m_updating = false;
        float m_headerHeight = 44.0f;
        float m_spacing = 1.0f;
        Thickness m_contentPadding{16.0f};
        CollapseTrigger m_collapsible = CollapseTrigger::Header;
        CollapseArrowPlacement m_arrowPlacement = CollapseArrowPlacement::Start;
        unsigned int m_animationDuration = 200;
        ChangeHandler m_change = nullptr;
        void* m_context = nullptr;
    };
}
