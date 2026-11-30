#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/AnchorItem.h>

namespace LUI
{
    class ScrollViewer;

    enum class AnchorDirection
    {
        Vertical,
        Horizontal
    };

    class Anchor final : public Panel
    {
    public:
        typedef void (*ActiveChangedHandler)(Anchor& sender, AnchorItem* item, void* context);
        Anchor();
        ~Anchor() override;

        void SetDirection(AnchorDirection value) noexcept
        {
            if (CheckAccess())
            {
                m_direction = value;
                InvalidateLayout();
            }
        }

        void SetTargetOffset(float value) noexcept
        {
            if (CheckAccess())
                m_targetOffset = value;
        }

        void SetShowIndicator(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showIndicator = value;
                InvalidateVisual();
            }
        }

        void SetActiveChangedHandler(ActiveChangedHandler handler, void* context = nullptr) noexcept
        {
            m_changed = handler;
            m_context = context;
        }

        AnchorDirection Direction() const noexcept
        {
            return m_direction;
        }

        float TargetOffset() const noexcept
        {
            return m_targetOffset;
        }

        AnchorItem* ActiveItem() const noexcept
        {
            return m_active;
        }

        void NavigateTo(AnchorItem* item);
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        void UpdateActiveFromScroll();
        ScrollViewer* ScrollHostFor(UIElement* element) const noexcept;
        AnchorDirection m_direction = AnchorDirection::Vertical;
        float m_targetOffset = 12.0f;
        bool m_showIndicator = true;
        AnchorItem* m_active = nullptr;
        // Keep an explicitly clicked/keyboard-selected item active when the
        // ScrollViewer hits its end and cannot align that target to TargetOffset.
        AnchorItem* m_navigationLockItem = nullptr;
        float m_navigationLockOffset = 0.0f;
        unsigned long long m_lastTrackTick = 0;
        ActiveChangedHandler m_changed = nullptr;
        void* m_context = nullptr;
    };
}
