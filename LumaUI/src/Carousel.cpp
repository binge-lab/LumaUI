#include <LumaUI/UI/Carousel.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    Carousel::Carousel()
    {
        SetFocusable(true);
        SetClipToBounds(true);
    }

    Carousel::~Carousel()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void Carousel::EnsureAnimationRegistration()
    {
        if (OwningWindow())
            OwningWindow()->RegisterAnimationClient(this);
    }

    void Carousel::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if (window)
            window->RegisterAnimationClient(this);
        m_lastAutoTick = ::GetTickCount64();
    }

    void Carousel::SetAutoPlay(bool value) noexcept
    {
        if (!CheckAccess())
            return;
        m_autoPlay = value;
        m_lastAutoTick = ::GetTickCount64();
        EnsureAnimationRegistration();
    }

    void Carousel::SetSelectedIndexCore(int value, bool invalidateVisual)
    {
        if (!CheckAccess())
            return;
        if (ChildCount() == 0)
        {
            m_selectedIndex = value < 0 ? 0 : value;
            return;
        }
        const int count = static_cast<int>(ChildCount());
        if (value < 0)
            value = m_loop ? count - 1 : 0;
        if (value >= count)
            value = m_loop ? 0 : count - 1;
        if (value == m_selectedIndex)
            return;
        const int old = m_selectedIndex;
        m_previousIndex = old;
        m_selectedIndex = value;
        m_transitionStart = m_effect == CarouselEffect::Fade ? ::GetTickCount64() : 0;
        m_lastAutoTick = ::GetTickCount64();
        EnsureAnimationRegistration();
        if (invalidateVisual)
            InvalidateVisual();
        NotifyPropertyChanged(L"SelectedIndex");
        if (m_changed)
            m_changed(*this, old, value, m_context);
    }

    void Carousel::SetSelectedIndex(int value)
    {
        SetSelectedIndexCore(value, true);
    }

    void Carousel::Next()
    {
        SetSelectedIndexCore(m_selectedIndex + 1, true);
    }

    void Carousel::Previous()
    {
        SetSelectedIndexCore(m_selectedIndex - 1, true);
    }

    void Carousel::OnMasterAnimationTick(unsigned long long now)
    {
        const bool renderActive = WasRenderedInCurrentWindowPass();
        bool redraw = false;
        if (m_transitionStart)
        {
            if (now - m_transitionStart >= m_transitionDuration)
            {
                m_transitionStart = 0;
                m_previousIndex = -1;
            }
            redraw = true;
        }
        if (m_autoPlay && ChildCount() > 1 && now - m_lastAutoTick >= m_autoPlayInterval)
        {
            m_lastAutoTick = now;
            SetSelectedIndexCore(m_selectedIndex + 1, renderActive);
            redraw = true;
        }
        if (redraw && renderActive)
            InvalidateAnimationVisual();
    }

    Rect Carousel::ContentRect() const noexcept
    {
        Rect r = Bounds();
        if (m_showDots)
        {
            if (m_dotPosition == CarouselDotPosition::Bottom)
                r.height = LKT::Max(0.0f, r.height - 28.0f);
            else if (m_dotPosition == CarouselDotPosition::Top)
            {
                r.y += 28.0f;
                r.height = LKT::Max(0.0f, r.height - 28.0f);
            }
            else if (m_dotPosition == CarouselDotPosition::Left)
            {
                r.x += 28.0f;
                r.width = LKT::Max(0.0f, r.width - 28.0f);
            }
            else
                r.width = LKT::Max(0.0f, r.width - 28.0f);
        }
        return r;
    }

    Size Carousel::MeasureOverride(const Size& availableSize)
    {
        Size desired{240.0f, 160.0f};
        const float dotReserve = m_showDots ? 28.0f : 0.0f;
        const bool verticalDots =
            m_dotPosition == CarouselDotPosition::Top || m_dotPosition == CarouselDotPosition::Bottom;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            child->Measure({LKT::Max(0.0f, availableSize.width - (verticalDots ? 0.0f : dotReserve)),
                            LKT::Max(0.0f, availableSize.height - (verticalDots ? dotReserve : 0.0f))});
            desired.width = LKT::Max(desired.width, child->DesiredSize().width + (verticalDots ? 0.0f : dotReserve));
            desired.height = LKT::Max(desired.height, child->DesiredSize().height + (verticalDots ? dotReserve : 0.0f));
        }
        return {LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height)};
    }

    void Carousel::ArrangeOverride(const Size&)
    {
        if (ChildCount() > 0 && m_selectedIndex >= static_cast<int>(ChildCount()))
            m_selectedIndex = static_cast<int>(ChildCount()) - 1;
        const Rect r = ContentRect();
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child)
                child->Arrange(r);
        }
    }

    Rect Carousel::PreviousArrowRect() const noexcept
    {
        const Rect c = ContentRect();
        return {c.x + 10.0f, c.y + c.height * 0.5f - 18.0f, 36.0f, 36.0f};
    }

    Rect Carousel::NextArrowRect() const noexcept
    {
        const Rect c = ContentRect();
        return {c.x + c.width - 46.0f, c.y + c.height * 0.5f - 18.0f, 36.0f, 36.0f};
    }

    int Carousel::DotIndexAt(Point point) const noexcept
    {
        if (!m_showDots || ChildCount() == 0)
            return -1;
        const float step = 18.0f;
        const float total = step * static_cast<float>(ChildCount());
        if (m_dotPosition == CarouselDotPosition::Bottom || m_dotPosition == CarouselDotPosition::Top)
        {
            const float start = Bounds().x + (Bounds().width - total) * 0.5f;
            const float y =
                m_dotPosition == CarouselDotPosition::Bottom ? Bounds().y + Bounds().height - 23.0f : Bounds().y + 5.0f;
            if (point.y < y || point.y >= y + 18.0f || point.x < start || point.x >= start + total)
                return -1;
            return static_cast<int>((point.x - start) / step);
        }
        const float start = Bounds().y + (Bounds().height - total) * 0.5f;
        const float x =
            m_dotPosition == CarouselDotPosition::Left ? Bounds().x + 5.0f : Bounds().x + Bounds().width - 23.0f;
        if (point.x < x || point.x >= x + 18.0f || point.y < start || point.y >= start + total)
            return -1;
        return static_cast<int>((point.y - start) / step);
    }

    UIElement* Carousel::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point))
            return nullptr;
        if (m_showArrows && (PreviousArrowRect().Contains(point) || NextArrowRect().Contains(point)))
            return this;
        if (DotIndexAt(point) >= 0)
            return this;
        if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(ChildCount()))
        {
            UIElement* child = ChildAt(static_cast<LKT::usize>(m_selectedIndex));
            if (child)
            {
                UIElement* hit = child->HitTest(point);
                if (hit)
                    return hit;
            }
        }
        return this;
    }

    void Carousel::CollectFocusable(LKT::PointerArray& elements)
    {
        FrameworkElement::CollectFocusable(elements);
        if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(ChildCount()))
        {
            UIElement* child = ChildAt(static_cast<LKT::usize>(m_selectedIndex));
            if (child)
                child->CollectFocusable(elements);
        }
    }

    void Carousel::OnMouseDown(MouseEventArgs& args)
    {
        if (m_showArrows && PreviousArrowRect().Contains(args.position))
        {
            Previous();
            args.handled = true;
            return;
        }
        if (m_showArrows && NextArrowRect().Contains(args.position))
        {
            Next();
            args.handled = true;
            return;
        }
        const int dot = DotIndexAt(args.position);
        if (dot >= 0)
        {
            SetSelectedIndex(dot);
            args.handled = true;
        }
    }

    void Carousel::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_LEFT || args.virtualKey == VK_UP)
        {
            Previous();
            args.handled = true;
        }
        else if (args.virtualKey == VK_RIGHT || args.virtualKey == VK_DOWN)
        {
            Next();
            args.handled = true;
        }
    }

    void Carousel::OnRender(RenderContext& context)
    {
        if (BackBrush())
            context.FillRectangle(Bounds(), *BackBrush());
        if (ChildCount() == 0)
            return;
        const Rect content = ContentRect();
        float t = 1.0f;
        if (m_transitionStart && m_effect == CarouselEffect::Fade)
        {
            const unsigned long long elapsed = ::GetTickCount64() - m_transitionStart;
            t = LKT::Clamp(static_cast<float>(elapsed) / static_cast<float>(m_transitionDuration), 0.0f, 1.0f);
            if (m_previousIndex >= 0 && m_previousIndex < static_cast<int>(ChildCount()))
            {
                UIElement* previous = ChildAt(static_cast<LKT::usize>(m_previousIndex));
                if (previous)
                {
                    context.PushOpacity(content, 1.0f - t);
                    previous->Render(context);
                    context.PopOpacity();
                }
            }
        }
        if (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(ChildCount()))
        {
            UIElement* selected = ChildAt(static_cast<LKT::usize>(m_selectedIndex));
            if (selected)
            {
                if (t < 1.0f)
                {
                    context.PushOpacity(content, t);
                    selected->Render(context);
                    context.PopOpacity();
                }
                else
                    selected->Render(context);
            }
        }
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        if (m_showArrows)
        {
            Rect p = PreviousArrowRect(), n = NextArrowRect();
            context.FillRoundedRectangle(p, 18.0f, Color::FromArgb(150, 15, 23, 42));
            context.FillRoundedRectangle(n, 18.0f, Color::FromArgb(150, 15, 23, 42));
            Icon::DrawNamed(context, L"Left", {p.x + 8, p.y + 8, 20, 20}, Color::White());
            Icon::DrawNamed(context, L"Right", {n.x + 8, n.y + 8, 20, 20}, Color::White());
        }
        if (m_showDots)
        {
            const float step = 18.0f, total = step * static_cast<float>(ChildCount());
            for (int i = 0; i < static_cast<int>(ChildCount()); ++i)
            {
                Rect d{};
                if (m_dotPosition == CarouselDotPosition::Bottom || m_dotPosition == CarouselDotPosition::Top)
                {
                    const float start = Bounds().x + (Bounds().width - total) * 0.5f;
                    const float y = m_dotPosition == CarouselDotPosition::Bottom ? Bounds().y + Bounds().height - 18.0f
                                                                                 : Bounds().y + 10.0f;
                    d = {start + i * step, y, 10, 4};
                }
                else
                {
                    const float start = Bounds().y + (Bounds().height - total) * 0.5f;
                    const float x = m_dotPosition == CarouselDotPosition::Left ? Bounds().x + 10.0f
                                                                               : Bounds().x + Bounds().width - 14.0f;
                    d = {x, start + i * step, 4, 10};
                }
                context.FillRoundedRectangle(d, 2.0f, i == m_selectedIndex ? accent : muted);
            }
        }
    }

    CursorKind Carousel::QueryCursor(Point point) const noexcept
    {
        if (m_showDots && DotIndexAt(point) >= 0)
            return CursorKind::Hand;
        if (m_showArrows && ChildCount() > 1)
        {
            if (PreviousArrowRect().Contains(point) && (m_loop || m_selectedIndex > 0))
                return CursorKind::Hand;
            if (NextArrowRect().Contains(point) && (m_loop || m_selectedIndex + 1 < static_cast<int>(ChildCount())))
                return CursorKind::Hand;
        }
        return CursorKind::Arrow;
    }

}
