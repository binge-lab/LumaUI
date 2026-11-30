#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/Popover.h>

namespace LUI
{
    class TextBlock;
    class ScrollViewer;

    // Private presentation tree. Window owns it, never the trigger's child list.
    class PopoverPopup final : public Panel
    {
    public:
        explicit PopoverPopup(Popover& owner);
        void DetachOwner() noexcept;
        void UpdateContent();
        void UpdateActions();

        void SetPlacement(PopoverPlacement placement) noexcept
        {
            m_placement = placement;
        }

        Button* InitialFocus() const noexcept;
        UIElement* HitTest(Point point) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        Rect BodyRect() const noexcept;
        Size MeasureMessage(float bodyWidth);
        float MeasureActions(float innerWidth);
        static void ConfirmClicked(Button&, RoutedEventArgs&, void* context);
        static void CancelClicked(Button&, RoutedEventArgs&, void* context);
        Popover* m_owner = nullptr;
        ScrollViewer* m_message = nullptr;
        TextBlock* m_title = nullptr;
        TextBlock* m_description = nullptr;
        Button* m_ok = nullptr;
        Button* m_cancel = nullptr;
        PopoverPlacement m_placement = PopoverPlacement::Top;
        bool m_confirm = false;
        float m_iconSpace = 0.0f, m_actionHeight = 0.0f;
        float m_okWidth = 0.0f, m_cancelWidth = 0.0f;
        bool m_stackedActions = false;
    };
}
