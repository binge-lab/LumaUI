#pragma once

#include <LumaUI/UI/Panel.h>

namespace LUI
{
    enum class CarouselEffect
    {
        None,
        Fade
    };
    enum class CarouselDotPosition
    {
        Bottom,
        Top,
        Left,
        Right
    };

    class Carousel final : public Panel
    {
    public:
        bool PresentsChild(const UIElement* child) const noexcept override
        {
            return ChildAt(static_cast<LKT::usize>(SelectedIndex())) == child;
        }
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*SelectionChangedHandler)(Carousel& sender, int oldIndex, int newIndex, void* context);
        Carousel();
        ~Carousel() override;
        void SetSelectedIndex(int value);

        int SelectedIndex() const noexcept
        {
            return m_selectedIndex;
        }
        void SetAutoPlay(bool value) noexcept;

        void SetAutoPlayInterval(unsigned int value) noexcept
        {
            if (CheckAccess())
                m_autoPlayInterval = value < 500u ? 500u : value;
        }

        void SetLoop(bool value) noexcept
        {
            if (CheckAccess())
                m_loop = value;
        }

        void SetShowDots(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showDots = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetShowArrows(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showArrows = value;
                InvalidateVisual();
            }
        }

        void SetEffect(CarouselEffect value) noexcept
        {
            if (CheckAccess())
                m_effect = value;
        }

        void SetDotPosition(CarouselDotPosition value) noexcept
        {
            if (CheckAccess())
            {
                m_dotPosition = value;
                InvalidateVisual();
            }
        }

        void SetSelectionChangedHandler(SelectionChangedHandler handler, void* context = nullptr) noexcept
        {
            m_changed = handler;
            m_context = context;
        }

        void Next();
        void Previous();
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        UIElement* HitTest(Point point) override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        Rect ContentRect() const noexcept;
        int DotIndexAt(Point point) const noexcept;
        Rect PreviousArrowRect() const noexcept;
        Rect NextArrowRect() const noexcept;
        void EnsureAnimationRegistration();
        void SetSelectedIndexCore(int value, bool invalidateVisual);
        int m_selectedIndex = 0;
        int m_previousIndex = -1;
        bool m_autoPlay = false;
        bool m_loop = true;
        bool m_showDots = true;
        bool m_showArrows = true;
        unsigned int m_autoPlayInterval = 3000;
        unsigned int m_transitionDuration = 220;
        unsigned long long m_lastAutoTick = 0;
        unsigned long long m_transitionStart = 0;
        CarouselEffect m_effect = CarouselEffect::Fade;
        CarouselDotPosition m_dotPosition = CarouselDotPosition::Bottom;
        SelectionChangedHandler m_changed = nullptr;
        void* m_context = nullptr;
    };
}
