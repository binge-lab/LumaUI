#include <LumaUI/UI/Collapse.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>

namespace LUI
{
    CollapseItem::CollapseItem()
    {
        SetFocusable(true);
        SetClipToBounds(true);
        SetClipCornerRadius(6.0f);
    }

    CollapseItem::~CollapseItem()
    {
        if (OwningWindow())
        {
            OwningWindow()->UnregisterAnimationClient(this);
        }
        delete m_extra;
    }

    Collapse* CollapseItem::Owner() const noexcept
    {
        return dynamic_cast<Collapse*>(Parent());
    }

    bool CollapseItem::SetKey(const LKT::String& value)
    {
        if (!CheckAccess() || value.IsEmpty())
        {
            return false;
        }
        for (LKT::usize i = 0; i < value.Length(); ++i)
        {
            if (value[i] == L'|')
            {
                return false;
            }
        }
        if (Owner())
        {
            CollapseItem* existing = Owner()->FindItem(value);
            if (existing && existing != this)
            {
                return false;
            }
        }
        m_key = value;
        NotifyPropertyChanged(L"Key");
        return true;
    }

    const LKT::String& CollapseItem::Key() const noexcept
    {
        return m_key;
    }

    void CollapseItem::SetHeader(const LKT::String& value)
    {
        if (!CheckAccess())
        {
            return;
        }
        m_header = value;
        InvalidateVisual();
    }

    const LKT::String& CollapseItem::Header() const noexcept
    {
        return m_header;
    }

    void CollapseItem::SetIcon(const LKT::String& value)
    {
        if (!CheckAccess())
        {
            return;
        }
        m_icon = value;
        InvalidateVisual();
    }

    const LKT::String& CollapseItem::IconName() const noexcept
    {
        return m_icon;
    }

    void CollapseItem::SetExpanded(bool value)
    {
        if (!CheckAccess() || m_changing)
        {
            return;
        }
        if (Collapse* owner = Owner())
        {
            owner->RequestExpanded(this, value);
        }
        else
        {
            ChangeExpanded(value);
        }
    }

    bool CollapseItem::IsExpanded() const noexcept
    {
        return m_expanded;
    }

    float CollapseItem::ExpansionProgress() const noexcept
    {
        return EvaluateProgress(::GetTickCount64());
    }

    void CollapseItem::Toggle()
    {
        if (CanToggle())
        {
            SetExpanded(!m_expanded);
        }
    }

    bool CollapseItem::CanToggle() const noexcept
    {
        return Collapsible() != CollapseTrigger::Disabled &&
               (Collapsible() != CollapseTrigger::Icon || m_showArrow);
    }

    void CollapseItem::SetCollapsible(CollapseTrigger value) noexcept
    {
        if (!CheckAccess())
        {
            return;
        }
        m_trigger = value;
        m_triggerExplicit = true;
        m_hot = false;
        m_down = false;
        InvalidateVisual();
        InvalidateCursor();
    }

    CollapseTrigger CollapseItem::Collapsible() const noexcept
    {
        return !m_triggerExplicit && Owner() ? Owner()->Collapsible() : m_trigger;
    }

    void CollapseItem::SetShowArrow(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_showArrow = value;
            InvalidateVisual();
            InvalidateCursor();
        }
    }

    bool CollapseItem::ShowArrow() const noexcept
    {
        return m_showArrow;
    }

    bool CollapseItem::SetExtra(UIElement* extra)
    {
        if (!CheckAccess() || (extra && (extra == this || extra->Parent() || extra->OwningWindow())))
        {
            return false;
        }
        if (OwningWindow() && m_extra)
        {
            OwningWindow()->DeactivateSubtree(m_extra, this);
        }
        delete m_extra;
        m_extra = extra;
        if (extra)
        {
            extra->SetParent(this);
            extra->AttachToWindow(OwningWindow());
        }
        InvalidateLayout();
        InvalidateVisual();
        return true;
    }

    UIElement* CollapseItem::Extra() const noexcept
    {
        return m_extra;
    }

    void CollapseItem::SetExpandedChangedHandler(ExpandedChangedHandler handler, void* context) noexcept
    {
        m_changed = handler;
        m_context = context;
    }

    void CollapseItem::EvacuateBodyInteraction()
    {
        Window* window = OwningWindow();
        if (!window)
        {
            return;
        }
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            window->DeactivateSubtree(ChildAt(i), this);
        }
    }

    float CollapseItem::EvaluateProgress(unsigned long long now) const noexcept
    {
        if (!m_animating || !m_duration)
        {
            return m_progress;
        }
        const float elapsed = static_cast<float>(now >= m_start ? now - m_start : 0);
        const float t = LKT::Min(1.0f, elapsed / static_cast<float>(m_duration));
        const float ease = t * t * (3.0f - 2.0f * t);
        return m_from + ((m_expanded ? 1.0f : 0.0f) - m_from) * ease;
    }

    void CollapseItem::FinishAnimation()
    {
        m_animating = false;
        m_progress = m_expanded ? 1.0f : 0.0f;
        if (OwningWindow())
        {
            OwningWindow()->UnregisterAnimationClient(this);
        }
    }

    void CollapseItem::ChangeExpanded(bool value)
    {
        if (m_expanded == value || m_changing)
        {
            return;
        }
        m_changing = true;
        const unsigned long long now = ::GetTickCount64();
        m_progress = EvaluateProgress(now);
        m_from = m_progress;
        m_start = now;
        m_expanded = value;
        if (!value)
        {
            // Close owned transient menus and move focus before excluding the body.
            EvacuateBodyInteraction();
        }
        const Collapse* owner = Owner();
        m_duration = owner ? owner->AnimationDuration() : 200u;
        m_animating = OwningWindow() && Bounds().width > 0.0f && m_duration &&
                      (!owner || owner->AnimationEnabled());
        if (m_animating)
        {
            OwningWindow()->RegisterAnimationClient(this);
        }
        else
        {
            FinishAnimation();
        }
        InvalidateLayout();
        InvalidateVisual();
        InvalidateCursor();
        NotifyPropertyChanged(L"IsExpanded");
        if (m_changed)
        {
            m_changed(*this, m_expanded, m_context);
        }
        m_changing = false;
    }

    void CollapseItem::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_animating)
        {
            return;
        }
        m_progress = EvaluateProgress(now);
        const bool finished = now >= m_start && now - m_start >= m_duration;
        const bool visible = WasRenderedInCurrentWindowPass();
        if (finished)
        {
            FinishAnimation();
        }
        // Height animation must reflow siblings, but an offscreen item need not
        // remeasure the whole window on every tick. Commit its final size once.
        if (visible || finished)
        {
            InvalidateLayout();
        }
        InvalidateAnimationVisual();
    }

    void CollapseItem::AttachToWindow(Window* window)
    {
        if (OwningWindow() && OwningWindow() != window)
        {
            OwningWindow()->UnregisterAnimationClient(this);
        }
        Panel::AttachToWindow(window);
        if (m_extra)
        {
            m_extra->AttachToWindow(window);
        }
        if (!window)
        {
            FinishAnimation();
        }
        else if (m_animating)
        {
            window->RegisterAnimationClient(this);
        }
    }

    float CollapseItem::HeaderHeight() const noexcept
    {
        return Owner() ? Owner()->HeaderHeight() : 44.0f;
    }

    Thickness CollapseItem::BodyPadding() const noexcept
    {
        return Owner() ? Owner()->ContentPadding() : Thickness{16.0f};
    }

    CollapseArrowPlacement CollapseItem::ArrowPlacement() const noexcept
    {
        return Owner() ? Owner()->ExpandIconPlacement() : CollapseArrowPlacement::Start;
    }

    bool CollapseItem::Ghost() const noexcept
    {
        return Owner() && Owner()->Ghost();
    }

    bool CollapseItem::Bordered() const noexcept
    {
        return !Ghost() && (!Owner() || Owner()->Bordered());
    }

    Rect CollapseItem::HeaderBounds() const noexcept
    {
        return {Bounds().x, Bounds().y, Bounds().width, LKT::Min(Bounds().height, HeaderHeight())};
    }

    Rect CollapseItem::ArrowBounds() const noexcept
    {
        if (!m_showArrow)
        {
            return {};
        }
        const Rect r = HeaderBounds();
        const float x = ArrowPlacement() == CollapseArrowPlacement::Start ? r.x + 8.0f
                                                                         : r.x + r.width - 32.0f;
        return {x, r.y, 24.0f, r.height};
    }

    Rect CollapseItem::BodyBounds() const noexcept
    {
        const Rect r = Bounds();
        return {r.x, r.y + HeaderHeight(), r.width, LKT::Max(0.0f, r.height - HeaderHeight())};
    }

    Size CollapseItem::MeasureOverride(const Size& available)
    {
        m_progress = EvaluateProgress(::GetTickCount64());
        if (m_extra)
        {
            m_extra->Measure({LKT::Max(0.0f, available.width * 0.45f), LKT::Max(0.0f, HeaderHeight() - 8.0f)});
        }
        if (m_expanded || m_progress > 0.0f)
        {
            const Thickness pad = BodyPadding();
            const float width = LKT::Max(0.0f, available.width - pad.left - pad.right - 2.0f);
            m_bodyHeight = pad.top + pad.bottom + 1.0f;
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                ChildAt(i)->Measure({width, 100000.0f});
                m_bodyHeight += ChildAt(i)->DesiredSize().height;
            }
        }
        return {available.width, HeaderHeight() + m_bodyHeight * m_progress};
    }

    void CollapseItem::ArrangeOverride(const Size& size)
    {
        if (m_extra)
        {
            const float reserve = m_showArrow && ArrowPlacement() == CollapseArrowPlacement::End ? 36.0f : 8.0f;
            const float width = LKT::Min(m_extra->DesiredSize().width, LKT::Max(0.0f, size.width * 0.45f));
            const float height = LKT::Min(m_extra->DesiredSize().height, LKT::Max(0.0f, HeaderHeight() - 8.0f));
            m_extraBounds = {Bounds().x + size.width - reserve - width,
                             Bounds().y + (HeaderHeight() - height) * 0.5f, width, height};
            m_extra->Arrange(m_extraBounds);
        }
        const Thickness pad = BodyPadding();
        float y = Bounds().y + HeaderHeight() + pad.top;
        const float width = LKT::Max(0.0f, size.width - pad.left - pad.right - 2.0f);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            // Full child geometry is retained while the outer viewport animates.
            child->Arrange({Bounds().x + pad.left + 1.0f, y, width, child->DesiredSize().height});
            y += child->DesiredSize().height;
        }
    }

    bool CollapseItem::IsHeaderAction(Point point) const noexcept
    {
        if (!CanToggle() || !HeaderBounds().Contains(point) || (m_extra && m_extraBounds.Contains(point)))
        {
            return false;
        }
        return Collapsible() == CollapseTrigger::Header || ArrowBounds().Contains(point);
    }

    bool CollapseItem::AcceptsPointerAction(Point point) const noexcept
    {
        return IsHeaderAction(point);
    }

    CursorKind CollapseItem::QueryCursor(Point point) const noexcept
    {
        return IsHeaderAction(point) ? CursorKind::Hand : CursorKind::Arrow;
    }

    UIElement* CollapseItem::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point))
        {
            return nullptr;
        }
        if (m_extra && HeaderBounds().Contains(point))
        {
            if (UIElement* hit = m_extra->HitTest(point))
            {
                return hit;
            }
        }
        if (m_expanded && BodyBounds().Contains(point))
        {
            for (LKT::usize i = ChildCount(); i > 0; --i)
            {
                if (UIElement* hit = ChildAt(i - 1)->HitTest(point))
                {
                    return hit;
                }
            }
        }
        return this;
    }

    UIElement* CollapseItem::FindName(const LKT::String& name)
    {
        if (m_extra)
        {
            if (UIElement* found = m_extra->FindName(name))
            {
                return found;
            }
        }
        return Panel::FindName(name);
    }

    bool CollapseItem::PresentsChild(const UIElement* child) const noexcept
    {
        return child == m_extra || m_expanded;
    }

    void CollapseItem::CollectFocusable(LKT::PointerArray& elements)
    {
        if (CanToggle())
        {
            UIElement::CollectFocusable(elements);
        }
        if (m_extra)
        {
            m_extra->CollectFocusable(elements);
        }
        if (m_expanded)
        {
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                ChildAt(i)->CollectFocusable(elements);
            }
        }
    }

    bool CollapseItem::ProcessAccessKey(wchar_t key)
    {
        if (m_extra && m_extra->ProcessAccessKey(key))
        {
            return true;
        }
        return m_expanded && Panel::ProcessAccessKey(key);
    }

    LKT::usize CollapseItem::AutomationChildCount() const noexcept
    {
        return (m_extra ? 1u : 0u) + (m_expanded ? ChildCount() : 0u);
    }

    UIElement* CollapseItem::AutomationChildAt(LKT::usize index) const noexcept
    {
        if (m_extra)
        {
            if (index == 0)
            {
                return m_extra;
            }
            --index;
        }
        return m_expanded && index < ChildCount() ? ChildAt(index) : nullptr;
    }

    bool CollapseItem::ProvidesOpaqueCoverage(Rect&) const noexcept
    {
        return false;
    }

    bool CollapseItem::GetFocusVisual(Rect& rect, float& radius) const noexcept
    {
        const Rect r = HeaderBounds();
        rect = {r.x + 3.0f, r.y + 3.0f, LKT::Max(0.0f, r.width - 6.0f), LKT::Max(0.0f, r.height - 6.0f)};
        radius = 4.0f;
        return CanToggle();
    }

    float CollapseItem::FocusVisualPadding() const noexcept
    {
        return 0.0f;
    }

    void CollapseItem::OnMouseMove(MouseEventArgs& args)
    {
        const bool hot = IsHeaderAction(args.position);
        if (hot != m_hot)
        {
            m_hot = hot;
            InvalidateVisual();
        }
    }

    void CollapseItem::OnMouseLeave(MouseEventArgs&)
    {
        m_hot = false;
        InvalidateVisual();
    }

    void CollapseItem::OnMouseDown(MouseEventArgs& args)
    {
        m_down = IsHeaderAction(args.position);
        args.handled = m_down;
        InvalidateVisual();
    }

    void CollapseItem::OnMouseUp(MouseEventArgs& args)
    {
        const bool activate = m_down && IsHeaderAction(args.position);
        m_down = false;
        if (activate)
        {
            args.handled = true;
            Toggle();
        }
        InvalidateVisual();
    }

    void CollapseItem::OnMouseCaptureLost()
    {
        m_down = false;
        InvalidateVisual();
    }

    void CollapseItem::OnKeyDown(KeyEventArgs& args)
    {
        if (args.control || args.alt || !CanToggle())
        {
            return;
        }
        switch (args.virtualKey)
        {
            case VK_RETURN:
            case VK_SPACE:
                if (!args.repeat)
                {
                    Toggle();
                }
                args.handled = true;
                break;
            case VK_LEFT:
                SetExpanded(false);
                args.handled = true;
                break;
            case VK_RIGHT:
                SetExpanded(true);
                args.handled = true;
                break;
            case VK_UP:
            case VK_DOWN:
            case VK_HOME:
            case VK_END:
                if (Owner())
                {
                    args.handled = Owner()->FocusHeader(this, (args.virtualKey == VK_UP || args.virtualKey == VK_END) ? -1 : 1,
                                                        args.virtualKey == VK_HOME || args.virtualKey == VK_END);
                }
                break;
            default:
                break;
        }
    }

    void CollapseItem::OnRender(RenderContext& context)
    {
        const Rect header = HeaderBounds();
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::White());
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(240, 240, 240));
        Color ink = ResolveThemeColor(CanToggle() ? ThemeColorRole::Text : ThemeColorRole::MutedText,
                                     Color::FromRgb(30, 30, 30));
        if (BackBrush())
        {
            context.FillRectangle(Bounds(), *BackBrush());
        }
        else if (!Ghost())
        {
            context.FillRectangle(Bounds(), surface);
        }
        if (!BackBrush() && (!Ghost() || m_hot || m_down))
        {
            Color fill = m_down && m_hot ? ResolveThemeColor(ThemeColorRole::Selection, hover)
                                       : (m_hot ? hover : surface);
            if (Ghost())
            {
                fill.a *= 0.35f;
            }
            context.FillRectangle(header, fill);
        }
        else if (BackBrush() && m_hot && CanToggle())
        {
            // Do not paint an opaque header over an explicit ARGB/gradient Back.
            // Text and icon feedback stay visible without accumulating Back alpha.
            ink = ResolveThemeColor(m_down ? ThemeColorRole::Focus : ThemeColorRole::Accent, ink);
        }
        if (m_showArrow)
        {
            const Rect a = ArrowBounds();
            const Rect icon{a.x + 4.0f, a.y + (a.height - 16.0f) * 0.5f, 16.0f, 16.0f};
            Icon::DrawNamed(context, L"Right", icon, ink, m_progress * 90.0f);
        }
        float left = header.x + (m_showArrow && ArrowPlacement() == CollapseArrowPlacement::Start ? 40.0f : 12.0f);
        float right = header.x + header.width - (m_showArrow && ArrowPlacement() == CollapseArrowPlacement::End ? 40.0f : 12.0f);
        if (m_extra)
        {
            right = LKT::Min(right, m_extraBounds.x - 8.0f);
        }
        if (!m_icon.IsEmpty())
        {
            Icon::DrawNamed(context, m_icon, {left, header.y + (header.height - 18.0f) * 0.5f, 18.0f, 18.0f}, ink);
            left += 26.0f;
        }
        context.DrawText(m_header, {left, header.y, LKT::Max(0.0f, right - left), header.height}, 14.0f, ink);
        if (m_extra)
        {
            context.PushClip(header);
            m_extra->Render(context);
            context.PopClip();
        }
        const Rect body = BodyBounds();
        if (m_progress > 0.0f && body.height > 0.0f)
        {
            context.PushClip(body);
            for (LKT::usize i = 0; i < ChildCount(); ++i)
            {
                if (!ChildFullyOccludedByLaterSibling(i))
                {
                    ChildAt(i)->Render(context);
                }
            }
            context.PopClip();
        }
    }

    void CollapseItem::OnRenderBorder(RenderContext& context)
    {
        if (!Bordered())
        {
            return;
        }
        const Color color = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(200, 200, 200));
        const Rect r = Bounds();
        context.DrawRoundedRectangle({r.x + 0.5f, r.y + 0.5f, LKT::Max(0.0f, r.width - 1.0f),
                                      LKT::Max(0.0f, r.height - 1.0f)}, 6.0f, color, 1.0f);
        if (m_progress > 0.0f)
        {
            context.DrawLine({r.x, r.y + HeaderHeight()}, {r.x + r.width, r.y + HeaderHeight()}, color, 1.0f);
        }
    }
}
