#include <LumaUI/UI/TabControl.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaUI/UI/MenuBar.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    TabHeaderAppearance TabControl::ResolveHeaderAppearance(int index) const noexcept
    {
        TabHeaderAppearance result = m_headerAppearance;
        const TabItem* item = index >= 0 && index < static_cast<int>(ChildCount())
                                  ? dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)))
                                  : nullptr;
        if (!item)
            return result;
        const TabHeaderAppearance& own = item->HeaderAppearance();
        if (own.hasHoverBack)
        {
            result.hoverBack = own.hoverBack;
            result.hasHoverBack = true;
        }
        if (own.hasHoverText)
        {
            result.hoverText = own.hoverText;
            result.hasHoverText = true;
        }
        if (own.hasHoverBorder)
        {
            result.hoverBorder = own.hoverBorder;
            result.hasHoverBorder = true;
        }
        if (own.hasPressedBack)
        {
            result.pressedBack = own.pressedBack;
            result.hasPressedBack = true;
        }
        if (own.hasPressedText)
        {
            result.pressedText = own.pressedText;
            result.hasPressedText = true;
        }
        if (own.hasPressedBorder)
        {
            result.pressedBorder = own.pressedBorder;
            result.hasPressedBorder = true;
        }
        return result;
    }

    float TabControl::HeaderBackAlpha() const noexcept
    {
        if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(BackBrush()))
            return solid->GetColor().a;
        if (const LinearGradientBrush* gradient = dynamic_cast<const LinearGradientBrush*>(BackBrush()))
            return LKT::Max(gradient->StartColor().a, gradient->EndColor().a);
        return 1.0f;
    }

    void TabControl::PaintHeaderBack(
        RenderContext& c, const Rect& rect, int index, bool selected, bool hot, bool pressed, bool auxiliary) const
    {
        if (rect.width <= 0.0f || rect.height <= 0.0f)
            return;
        const TabHeaderAppearance appearance = ResolveHeaderAppearance(index);
        const bool state = hot || pressed;
        const bool explicitState = pressed ? appearance.hasPressedBack : appearance.hasHoverBack;
        Color color = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        if (m_type != TabType::Card)
            color = Color::Transparent();
        else if (!selected || auxiliary)
            color = ResolveThemeColor(ThemeColorRole::SurfaceHover, color);
        Color stateColor = ResolveThemeColor(pressed ? ThemeColorRole::Selection : ThemeColorRole::SurfaceHover, color);
        if (!BackBrush() && m_type == TabType::Line && !explicitState)
            stateColor.a = pressed ? 0.72f : 0.50f;
        if (explicitState)
            stateColor = pressed ? appearance.pressedBack : appearance.hoverBack;

        // Paint each header region exactly once. In particular, never lay a second
        // semitransparent Back over the same Tab Back. Gradient coordinates remain
        // relative to the entire TabControl rather than restarting in each button.
        const Brush* brush = BackBrush();
        c.PushClip(rect);
        if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(brush))
        {
            color = solid->GetColor();
            if (state)
            {
                const float alpha = color.a;
                color = stateColor;
                color.a = LKT::Min(alpha, explicitState ? stateColor.a : alpha);
            }
            c.FillRectangle(rect, color);
        }
        else if (const LinearGradientBrush* gradient = dynamic_cast<const LinearGradientBrush*>(brush))
        {
            Color start = gradient->StartColor();
            Color end = gradient->EndColor();
            if (state)
            {
                const float t = explicitState ? 1.0f : (pressed ? 0.44f : 0.26f);
                start.r += (stateColor.r - start.r) * t;
                start.g += (stateColor.g - start.g) * t;
                start.b += (stateColor.b - start.b) * t;
                end.r += (stateColor.r - end.r) * t;
                end.g += (stateColor.g - end.g) * t;
                end.b += (stateColor.b - end.b) * t;
                if (explicitState)
                {
                    start.a = LKT::Min(start.a, stateColor.a);
                    end.a = LKT::Min(end.a, stateColor.a);
                }
            }
            LinearGradientBrush tinted(start, end, gradient->StartPoint(), gradient->EndPoint());
            c.FillRectangle(Bounds(), tinted);
        }
        else if (brush)
        {
            // Unknown/custom brushes keep their original alpha/geometry; glyph and
            // border feedback is still available without guessing coverage/opacity.
            c.FillRectangle(Bounds(), *brush);
        }
        else
        {
            if (state)
                color = stateColor;
            if (color.a > 0.0f)
                c.FillRectangle(rect, color);
        }
        c.PopClip();
    }

    void TabControl::PaintHeaderGap(RenderContext& c, const Rect& area, const Rect& cut) const
    {
        const float left = LKT::Max(area.x, cut.x), top = LKT::Max(area.y, cut.y);
        const float right = LKT::Min(area.x + area.width, cut.x + cut.width),
                    bottom = LKT::Min(area.y + area.height, cut.y + cut.height);
        if (right <= left || bottom <= top)
        {
            PaintHeaderBack(c, area, -1, false, false, false, true);
            return;
        }
        PaintHeaderBack(c, {area.x, area.y, area.width, top - area.y}, -1, false, false, false, true);
        PaintHeaderBack(c, {area.x, bottom, area.width, area.y + area.height - bottom}, -1, false, false, false, true);
        PaintHeaderBack(c, {area.x, top, left - area.x, bottom - top}, -1, false, false, false, true);
        PaintHeaderBack(c, {right, top, area.x + area.width - right, bottom - top}, -1, false, false, false, true);
    }

    Color TabControl::HeaderStateText(int index, bool selected, bool hot, bool pressed, bool enabled) const noexcept
    {
        const Color text = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, text);
        if (!enabled)
        {
            Color disabled = muted;
            disabled.a *= 0.38f;
            return disabled;
        }
        const TabHeaderAppearance a = ResolveHeaderAppearance(index);
        if (pressed)
            return a.hasPressedText ? a.pressedText : ResolveThemeColor(ThemeColorRole::Focus, text);
        if (hot)
            return a.hasHoverText ? a.hoverText : ResolveThemeColor(ThemeColorRole::AccentHover, text);
        return selected ? text : muted;
    }

    Color TabControl::HeaderStateBorder(int index, bool hot, bool pressed) const noexcept
    {
        const TabHeaderAppearance a = ResolveHeaderAppearance(index);
        Color color = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        if (pressed)
            color = a.hasPressedBorder ? a.pressedBorder : ResolveThemeColor(ThemeColorRole::Focus, color);
        else if (hot)
            color = a.hasHoverBorder ? a.hoverBorder : ResolveThemeColor(ThemeColorRole::Accent, color);
        // A header Border is independent of Back alpha. Only the auxiliary
        // overflow/+ chrome keeps the legacy transparent-border contract.
        if (index < 0 && BackBrush())
            color.a *= HeaderBackAlpha();
        return color;
    }

    bool TabControl::HeaderHitPressed(const TabHeaderHit& hit) const noexcept
    {
        return hit.part != TabHeaderPart::None && m_pressedHeader == hit && m_hoverHeader == hit;
    }

    void TabControl::PaintHeaderButton(RenderContext& c,
                                       const Rect& rect,
                                       const wchar_t* icon,
                                       const TabHeaderHit& hit,
                                       bool enabled,
                                       bool selected,
                                       bool menuOpen) const
    {
        const bool hot = enabled && m_hoverHeader == hit;
        const bool pressed = enabled && (HeaderHitPressed(hit) || menuOpen);
        const bool auxiliary = hit.index < 0;
        // Embedded icon buttons share their header Back. They add only their own
        // outline/glyph feedback, avoiding a second ARGB blend over the header.
        if (auxiliary)
            PaintHeaderBack(c, rect, -1, false, hot, pressed, true);
        Color fg = HeaderStateText(hit.index, selected, hot, pressed, enabled);
        const TabHeaderAppearance a = ResolveHeaderAppearance(hit.index);
        if (hit.part == TabHeaderPart::Close && (hot || pressed) && !(pressed ? a.hasPressedText : a.hasHoverText))
            fg = ResolveThemeColor(ThemeColorRole::Danger, fg);
        if (hot || pressed)
        {
            const Rect borderRect{
                rect.x + 1.0f, rect.y + 1.0f, LKT::Max(0.0f, rect.width - 2.0f), LKT::Max(0.0f, rect.height - 2.0f)};
            c.DrawRoundedRectangle(borderRect, 3.0f, HeaderStateBorder(hit.index, hot, pressed), pressed ? 1.5f : 1.0f);
        }
        const float size = LKT::Min(16.0f, LKT::Min(rect.width, rect.height) - 2.0f);
        if (size <= 0.0f)
            return;
        const float offset = pressed ? 1.0f : 0.0f;
        Icon::DrawNamed(
            c,
            icon,
            {rect.x + (rect.width - size) * 0.5f + offset, rect.y + (rect.height - size) * 0.5f + offset, size, size},
            fg);
    }

    Rect TabControl::HeaderIconRect(int index) const noexcept
    {
        const TabItem* item = index >= 0 && index < static_cast<int>(ChildCount())
                                  ? dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)))
                                  : nullptr;
        if (!item || item->IconName().IsEmpty())
            return {};
        const Rect h = HeaderRect(index);
        const float size = LKT::Min(22.0f, LKT::Max(0.0f, h.height - 8.0f));
        return {h.x + 8.0f, h.y + (h.height - size) * 0.5f, size, size};
    }

    TabHeaderHit TabControl::HeaderHitAt(Point point) const noexcept
    {
        if (!IsPointInsideVisualClip(point) || !HeaderStripRect().Contains(point))
            return {};
        if (AddButtonRect().Contains(point))
            return {TabHeaderPart::Add, -1};
        if (HeaderScrollBackwardRect().Contains(point))
            return {TabHeaderPart::ScrollBackward, -1};
        if (HeaderScrollForwardRect().Contains(point))
            return {TabHeaderPart::ScrollForward, -1};
        const int index = HeaderIndexAt(point);
        if (index < 0)
            return {};
        const TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (item)
        {
            if (m_editable && item->Closable() && HeaderCloseRect(index).Contains(point))
                return {TabHeaderPart::Close, index};
            if (item->HasHeaderMenu() && HeaderMenuButtonRect(index).Contains(point))
                return {TabHeaderPart::Menu, index};
        }
        // The identity icon and label belong to the same header input region.
        // Only explicit close/menu buttons have independent hit targets.
        return {TabHeaderPart::Header, index};
    }

    bool TabControl::HeaderHitEnabled(const TabHeaderHit& hit) const noexcept
    {
        if (hit.part == TabHeaderPart::None || hit.part == TabHeaderPart::Icon || hit.part == TabHeaderPart::MenuIcon)
            return false;
        if (hit.part == TabHeaderPart::Add)
            return m_editable && m_showAddButton;
        if (hit.part == TabHeaderPart::ScrollBackward)
            return HeaderOverflow() && AdjacentEnabledTabIndex(m_selectedIndex, -1) >= 0;
        if (hit.part == TabHeaderPart::ScrollForward)
            return HeaderOverflow() && AdjacentEnabledTabIndex(m_selectedIndex, 1) >= 0;
        if (hit.index < 0 || hit.index >= static_cast<int>(ChildCount()))
            return false;
        const TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(hit.index)));
        if (item && !item->TabEnabled())
            return false;
        if (hit.part == TabHeaderPart::Close)
            return m_editable && item && item->Closable();
        if (hit.part == TabHeaderPart::Menu)
            return item && item->HasHeaderMenu();
        return true;
    }

    CursorKind TabControl::QueryCursor(Point point) const noexcept
    {
        return HeaderHitEnabled(HeaderHitAt(point)) ? CursorKind::Hand : CursorKind::Arrow;
    }

    bool TabControl::AcceptsPointerAction(Point point) const noexcept
    {
        const TabHeaderPart part = HeaderHitAt(point).part;
        return part != TabHeaderPart::Icon && part != TabHeaderPart::MenuIcon;
    }

    void TabControl::QueueHeaderPointerRefresh() noexcept
    {
        if (OwningWindow())
            OwningWindow()->RequestPointerRefresh();
    }

    void TabControl::SetHeaderHover(const TabHeaderHit& requested)
    {
        const TabHeaderHit hit = (requested.part == TabHeaderPart::Icon || requested.part == TabHeaderPart::MenuIcon)
                                     ? TabHeaderHit{}
                                     : requested;
        if (hit == m_hoverHeader)
            return;
        const int old = m_hoverHeader.index;
        m_hoverHeader = hit;
        InvalidateVisual();
        // Notification is outside rendering/layout; callers may add/remove tabs.
        if (old != hit.index && m_headerHoverChanged)
            m_headerHoverChanged(*this, old, hit.index, m_headerHoverContext);
    }

    void TabControl::OnMouseEnter(MouseEventArgs& args)
    {
        SetHeaderHover(HeaderHitAt(args.position));
    }

    void TabControl::OnMouseMove(MouseEventArgs& args)
    {
        SetHeaderHover(HeaderHitAt(args.position));
    }

    void TabControl::OnMouseLeave(MouseEventArgs&)
    {
        SetHeaderHover({});
    }

    void TabControl::OnMouseCaptureLost()
    {
        m_pressedHeader = {};
        m_pressedHeaderItem = nullptr;
        InvalidateVisual();
        QueueHeaderPointerRefresh();
    }

    void TabControl::OnOwnedPopupClosed()
    {
        m_openHeaderMenu = -1;
        OnMouseCaptureLost();
    }

    TabControl::TabControl()
    {
        // No explicit brush: Line is transparent; Card can resolve its theme Surface.
        SetFocusable(true);
        SetClipToBounds(true);
    }

    int TabControl::HeaderColumnCount() const noexcept
    {
        if (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right)
            return 1;
        return LKT::Max(1, static_cast<int>(ChildCount()));
    }

    int TabControl::HeaderRowCount() const noexcept
    {
        if (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right)
            return LKT::Max(1, static_cast<int>(ChildCount()));
        return 1;
    }

    float TabControl::HeaderAreaExtent() const noexcept
    {
        return (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right) ? m_headerMinWidth
                                                                                         : m_headerHeight;
    }

    Rect TabControl::HeaderStripRect() const noexcept
    {
        Rect r = Bounds();
        if (m_placement == TabPlacement::Top)
            r.height = m_headerHeight;
        else if (m_placement == TabPlacement::Bottom)
        {
            r.y = Bounds().y + Bounds().height - m_headerHeight;
            r.height = m_headerHeight;
        }
        else if (m_placement == TabPlacement::Left)
            r.width = m_headerMinWidth;
        else
        {
            r.x = Bounds().x + Bounds().width - m_headerMinWidth;
            r.width = m_headerMinWidth;
        }
        return r;
    }

    Rect TabControl::HeaderRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(ChildCount()))
            return {};
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const Rect viewport = HeaderViewportRect();
        if (side)
        {
            const float x =
                m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            return {x,
                    viewport.y + m_headerHeight * static_cast<float>(index) - m_headerScrollOffset,
                    m_headerMinWidth,
                    m_headerHeight};
        }
        const float total = HeaderContentLength();
        float startX = viewport.x;
        if (m_centered && total < viewport.width)
            startX += (viewport.width - total) * 0.5f;
        const float baseY =
            m_placement == TabPlacement::Bottom ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
        const float extent = HeaderItemExtent(index);
        return {startX + HeaderItemStart(index) - m_headerScrollOffset, baseY, extent, m_headerHeight};
    }

    Rect TabControl::HeaderViewportRect() const noexcept
    {
        Rect r = Bounds();
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const float addReserved = (m_editable && m_showAddButton) ? 42.0f : 0.0f;
        const float rawVisible =
            side ? LKT::Max(0.0f, Bounds().height - addReserved) : LKT::Max(0.0f, Bounds().width - addReserved);
        const bool overflow = HeaderContentLength() > rawVisible + 0.5f;
        const float scrollReserved = overflow ? 64.0f : 0.0f;
        if (side)
        {
            r.x = m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            r.width = m_headerMinWidth;
            r.y += overflow ? 32.0f : 0.0f;
            r.height = LKT::Max(0.0f, Bounds().height - addReserved - scrollReserved);
        }
        else
        {
            r.y = m_placement == TabPlacement::Bottom ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
            r.height = m_headerHeight;
            r.x += overflow ? 32.0f : 0.0f;
            r.width = LKT::Max(0.0f, Bounds().width - addReserved - scrollReserved);
        }
        return r;
    }

    float TabControl::HeaderItemExtent(int index) const noexcept
    {
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        if (side)
            return m_headerHeight;
        if (m_fixedHeaderWidth > 0.0f)
            return m_fixedHeaderWidth;
        TabItem* item = index >= 0 && index < static_cast<int>(ChildCount())
                            ? dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)))
                            : nullptr;
        if (item && item->HeaderWidth() > 0.0f)
            return item->HeaderWidth();
        const LKT::String label = item ? item->Header() : LKT::String(L"Tab");
        float text = 0.0f;
        for (LKT::usize i = 0; i < label.Length(); ++i)
            text += (label[i] >= 0x2E80 ? 14.0f : 7.8f);
        float extra = 28.0f;
        if (item && !item->IconName().IsEmpty())
            extra += 22.0f;
        if (m_editable && item && item->Closable())
            extra += 22.0f;
        if (item && item->HasHeaderMenu())
            extra += 22.0f;
        return LKT::Max(m_headerMinWidth, text + extra);
    }

    float TabControl::HeaderItemStart(int index) const noexcept
    {
        float x = 0.0f;
        for (int i = 0; i < index; ++i)
            x += HeaderItemExtent(i);
        return x;
    }

    float TabControl::HeaderContentLength() const noexcept
    {
        float total = 0.0f;
        for (int i = 0; i < static_cast<int>(ChildCount()); ++i)
            total += HeaderItemExtent(i);
        return total;
    }

    float TabControl::MaximumHeaderScroll() const noexcept
    {
        const Rect viewport = HeaderViewportRect();
        const float visible = (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right)
                                  ? viewport.height
                                  : viewport.width;
        return LKT::Max(0.0f, HeaderContentLength() - visible);
    }

    void TabControl::ClampHeaderScroll() noexcept
    {
        m_headerScrollOffset = LKT::Clamp(m_headerScrollOffset, 0.0f, MaximumHeaderScroll());
    }

    void TabControl::EnsureSelectedHeaderVisible() noexcept
    {
        if (m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(ChildCount()))
            return;
        const Rect viewport = HeaderViewportRect();
        Rect header = HeaderRect(m_selectedIndex);
        if (m_placement == TabPlacement::Left || m_placement == TabPlacement::Right)
        {
            if (header.y < viewport.y)
                m_headerScrollOffset -= viewport.y - header.y;
            else if (header.y + header.height > viewport.y + viewport.height)
                m_headerScrollOffset += header.y + header.height - (viewport.y + viewport.height);
        }
        else
        {
            if (header.x < viewport.x)
                m_headerScrollOffset -= viewport.x - header.x;
            else if (header.x + header.width > viewport.x + viewport.width)
                m_headerScrollOffset += header.x + header.width - (viewport.x + viewport.width);
        }
        ClampHeaderScroll();
        QueueHeaderPointerRefresh();
    }

    bool TabControl::HeaderOverflow() const noexcept
    {
        return MaximumHeaderScroll() > 0.5f;
    }

    Rect TabControl::HeaderScrollBackwardRect() const noexcept
    {
        if (!HeaderOverflow())
            return {};
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        if (side)
        {
            const float x =
                m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            return {x, Bounds().y, m_headerMinWidth, 32.0f};
        }
        const float y =
            m_placement == TabPlacement::Bottom ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
        return {Bounds().x, y, 32.0f, m_headerHeight};
    }

    Rect TabControl::HeaderScrollForwardRect() const noexcept
    {
        if (!HeaderOverflow())
            return {};
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const float addReserved = (m_editable && m_showAddButton) ? 42.0f : 0.0f;
        if (side)
        {
            const float x =
                m_placement == TabPlacement::Left ? Bounds().x : Bounds().x + Bounds().width - m_headerMinWidth;
            return {x, Bounds().y + Bounds().height - addReserved - 32.0f, m_headerMinWidth, 32.0f};
        }
        const float y =
            m_placement == TabPlacement::Bottom ? Bounds().y + Bounds().height - m_headerHeight : Bounds().y;
        return {Bounds().x + Bounds().width - addReserved - 32.0f, y, 32.0f, m_headerHeight};
    }

    int TabControl::AdjacentEnabledTabIndex(int from, int direction) const noexcept
    {
        const int count = static_cast<int>(ChildCount());
        if (count <= 0 || direction == 0)
            return -1;
        const int step = direction < 0 ? -1 : 1;
        int index = from;
        if (index < 0 || index >= count)
            index = step > 0 ? -1 : count;
        for (index += step; index >= 0 && index < count; index += step)
        {
            TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
            if (!item || item->TabEnabled())
                return index;
        }
        return -1;
    }

    int TabControl::PageEnabledTabIndex(int from, int direction) const noexcept
    {
        const int count = static_cast<int>(ChildCount());
        if (count <= 0 || direction == 0)
            return -1;
        if (from < 0 || from >= count)
            from = direction > 0 ? 0 : count - 1;

        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const Rect viewport = HeaderViewportRect();
        const float visible = side ? viewport.height : viewport.width;
        if (visible <= 0.5f)
            return AdjacentEnabledTabIndex(from, direction);

        // A page jump is measured from the tab that was selected when the double
        // click began, not from the current viewport boundary. This guarantees a
        // real multi-tab jump even when the selected header was already near an edge.
        const float origin = HeaderItemStart(from);
        const float target = origin + (direction > 0 ? visible : -visible);
        const int step = direction < 0 ? -1 : 1;
        int fallback = -1;
        for (int index = from + step; index >= 0 && index < count; index += step)
        {
            TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
            if (item && !item->TabEnabled())
                continue;
            fallback = index;
            const float start = HeaderItemStart(index);
            if (direction > 0)
            {
                if (start >= target - 0.5f)
                    return index;
            }
            else if (start <= target + 0.5f)
                return index;
        }
        return fallback;
    }

    bool TabControl::MoveSelectedTab(int direction)
    {
        const int next = AdjacentEnabledTabIndex(m_selectedIndex, direction);
        if (next < 0)
            return false;
        SetSelectedIndex(next);
        return true;
    }

    bool TabControl::MoveSelectedTabPage(int from, int direction)
    {
        const int next = PageEnabledTabIndex(from, direction);
        if (next < 0)
            return false;
        SetSelectedIndex(next);
        return true;
    }

    void TabControl::ClearHeaderClickState() noexcept
    {
        m_lastHeaderStepDirection = 0;
        m_lastHeaderStepBaseIndex = -1;
        m_lastHeaderStepTick = 0;
    }

    Rect TabControl::HeaderCloseRect(int index) const noexcept
    {
        Rect h = HeaderRect(index);
        if (h.width <= 0.0f || h.height <= 0.0f)
            return {};
        const float size = LKT::Min(18.0f, LKT::Max(12.0f, h.height - 14.0f));
        return {h.x + h.width - size - 7.0f, h.y + (h.height - size) * 0.5f, size, size};
    }

    Rect TabControl::HeaderMenuButtonRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(ChildCount()))
            return {};
        TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (!item || !item->HasHeaderMenu())
            return {};

        Rect h = HeaderRect(index);
        if (h.width <= 0.0f || h.height <= 0.0f)
            return {};
        const float size = LKT::Min(18.0f, LKT::Max(12.0f, h.height - 14.0f));
        float right = h.x + h.width - 7.0f;
        // When a closable tab also has a menu, keep the menu as the right-side
        // accessory immediately before the close button instead of overlapping it.
        if (m_editable && item->Closable())
        {
            const Rect close = HeaderCloseRect(index);
            right = close.x - 4.0f;
        }
        return {right - size, h.y + (h.height - size) * 0.5f, size, size};
    }

    void TabControl::OnHeaderMenuCommand(unsigned int commandId, void* context)
    {
        TabControl* self = static_cast<TabControl*>(context);
        if (!self || commandId == 0)
            return;
        const int tabIndex = self->m_openHeaderMenu;
        const int menuIndex = static_cast<int>(commandId - 1);
        if (tabIndex < 0 || tabIndex >= static_cast<int>(self->ChildCount()))
            return;
        TabItem* item = dynamic_cast<TabItem*>(self->ChildAt(static_cast<LKT::usize>(tabIndex)));
        if (!item || menuIndex < 0 || menuIndex >= static_cast<int>(item->HeaderMenuItems().Count()))
            return;
        // Copy data and clear the visual state before external code can remove tabs.
        const LKT::String label = item->HeaderMenuItems()[static_cast<LKT::usize>(menuIndex)];
        HeaderMenuInvokedHandler handler = self->m_headerMenuInvoked;
        void* handlerContext = self->m_headerMenuContext;
        self->m_openHeaderMenu = -1;
        self->InvalidateVisual();
        if (handler)
            handler(*self, tabIndex, menuIndex, label, handlerContext);
    }

    void TabControl::ShowHeaderMenu(int index)
    {
        if (!OwningWindow() || index < 0 || index >= static_cast<int>(ChildCount()))
            return;
        TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (!item || !item->HasHeaderMenu())
            return;

        if (OwningWindow()->IsPopupOpenFor(this) && m_openHeaderMenu == index)
        {
            OwningWindow()->ClosePopup();
            m_openHeaderMenu = -1;
            InvalidateVisual();
            return;
        }

        PopupMenu menu;
        for (LKT::usize i = 0; i < item->HeaderMenuItems().Count(); ++i)
            menu.AddItem(static_cast<unsigned int>(i + 1), item->HeaderMenuItems()[i], true);

        const Rect header = HeaderRect(index);
        const Rect button = HeaderMenuButtonRect(index);
        const float popupWidth = 220.0f;
        const float popupHeight = 8.0f + 32.0f * static_cast<float>(item->HeaderMenuItems().Count());
        Point origin{};
        if (m_placement == TabPlacement::Top)
        {
            origin.x = LKT::Max(Bounds().x, button.x + button.width - popupWidth);
            origin.y = header.y + header.height + 4.0f;
        }
        else if (m_placement == TabPlacement::Bottom)
        {
            origin.x = LKT::Max(Bounds().x, button.x + button.width - popupWidth);
            origin.y = LKT::Max(Bounds().y, header.y - popupHeight - 4.0f);
        }
        else if (m_placement == TabPlacement::Left)
        {
            origin.x = header.x + header.width + 4.0f;
            origin.y = header.y;
        }
        else
        {
            origin.x = LKT::Max(Bounds().x, header.x - popupWidth - 4.0f);
            origin.y = header.y;
        }

        // Show closes the old popup synchronously and calls OnOwnedPopupClosed.
        // Publish the new index afterward, not before that callback clears it.
        m_openHeaderMenu =
            menu.Show(*OwningWindow(), origin, &TabControl::OnHeaderMenuCommand, this, this) ? index : -1;
        InvalidateVisual();
    }

    Rect TabControl::AddButtonRect() const noexcept
    {
        if (!m_editable || !m_showAddButton)
            return {};
        const float size = LKT::Min(30.0f, LKT::Max(24.0f, m_headerHeight - 8.0f));
        if (m_placement == TabPlacement::Left)
            return {
                Bounds().x + (m_headerMinWidth - size) * 0.5f, Bounds().y + Bounds().height - size - 6.0f, size, size};
        if (m_placement == TabPlacement::Right)
            return {Bounds().x + Bounds().width - m_headerMinWidth + (m_headerMinWidth - size) * 0.5f,
                    Bounds().y + Bounds().height - size - 6.0f,
                    size,
                    size};
        const float y = m_placement == TabPlacement::Bottom
                            ? Bounds().y + Bounds().height - m_headerHeight + (m_headerHeight - size) * 0.5f
                            : Bounds().y + (m_headerHeight - size) * 0.5f;
        return {Bounds().x + Bounds().width - size - 6.0f, y, size, size};
    }

    Rect TabControl::ContentRect() const noexcept
    {
        Rect r = Bounds();
        const float extent = HeaderAreaExtent();
        if (m_placement == TabPlacement::Top)
        {
            r.y += extent;
            r.height = LKT::Max(0.0f, r.height - extent);
        }
        else if (m_placement == TabPlacement::Bottom)
            r.height = LKT::Max(0.0f, r.height - extent);
        else if (m_placement == TabPlacement::Left)
        {
            r.x += extent;
            r.width = LKT::Max(0.0f, r.width - extent);
        }
        else
            r.width = LKT::Max(0.0f, r.width - extent);
        return r;
    }

    Rect TabControl::IndicatorTargetRect(int index) const noexcept
    {
        Rect h = HeaderRect(index);
        if (m_type == TabType::Card)
            return {};
        const float line = 3.0f;
        if (m_placement == TabPlacement::Top)
            return {h.x + 10.0f, h.y + h.height - line, LKT::Max(4.0f, h.width - 20.0f), line};
        if (m_placement == TabPlacement::Bottom)
            return {h.x + 10.0f, h.y, LKT::Max(4.0f, h.width - 20.0f), line};
        if (m_placement == TabPlacement::Left)
            return {h.x + h.width - line, h.y + 8.0f, line, LKT::Max(4.0f, h.height - 16.0f)};
        return {h.x, h.y + 8.0f, line, LKT::Max(4.0f, h.height - 16.0f)};
    }

    void TabControl::SyncSelectionIndicator(bool animate)
    {
        if (ChildCount() == 0 || m_selectedIndex < 0 || m_selectedIndex >= static_cast<int>(ChildCount()))
        {
            m_selectionIndicatorValid = false;
            return;
        }
        if (m_type != TabType::Line)
        {
            m_selectionIndicatorValid = false;
            m_selectionAnimationUntil = 0;
            return;
        }
        const Rect target = IndicatorTargetRect(m_selectedIndex);
        if (target.width <= 0.0f || target.height <= 0.0f)
        {
            m_selectionIndicatorValid = false;
            m_selectionAnimationUntil = 0;
            return;
        }
        if (!m_selectionIndicatorValid || !animate || !OwningWindow())
        {
            m_selectionX = target.x;
            m_selectionY = target.y;
            m_selectionWidth = target.width;
            m_selectionHeight = target.height;
            m_selectionIndicatorValid = true;
            m_selectionAnimationUntil = 0;
            InvalidateVisual();
            return;
        }
        m_selectionAnimationUntil = ::GetTickCount64() + 220;
        OwningWindow()->Animations().Begin(
            this, L"TabSelectionX", m_selectionX, target.x, 190, EasingMode::EaseOut, false);
        OwningWindow()->Animations().Begin(
            this, L"TabSelectionY", m_selectionY, target.y, 190, EasingMode::EaseOut, false);
        OwningWindow()->Animations().Begin(
            this, L"TabSelectionWidth", m_selectionWidth, target.width, 190, EasingMode::EaseOut, false);
        OwningWindow()->Animations().Begin(
            this, L"TabSelectionHeight", m_selectionHeight, target.height, 190, EasingMode::EaseOut, false);
    }

    TabItem* TabControl::AddTab(TabItem* item)
    {
        if (!item || !CheckAccess())
        {
            delete item;
            return nullptr;
        }
        ClearHeaderClickState();
        if (!AddChild(item))
            return nullptr;
        if (ChildCount() == 1)
            m_selectedIndex = 0;
        m_selectionIndicatorValid = false;
        ClampHeaderScroll();
        EnsureSelectedHeaderVisible();
        InvalidateLayout();
        InvalidateVisual();
        SyncSelectionIndicator(false);
        return item;
    }

    TabItem* TabControl::AddTab(const LKT::String& header)
    {
        TabItem* item = new TabItem();
        if (!item)
            return nullptr;
        item->SetHeader(header);
        return AddTab(item);
    }

    bool TabControl::CloseTab(int index)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(ChildCount()))
            return false;
        ClearHeaderClickState();
        TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(index)));
        if (!item || !item->Closable())
            return false;
        if (m_closeRequested && !m_closeRequested(*this, index, m_closeContext))
            return false;

        UIElement* focused = OwningWindow() ? OwningWindow()->FocusedElement() : nullptr;
        bool focusedInside = false;
        for (UIElement* current = focused; current; current = current->Parent())
            if (current == item)
            {
                focusedInside = true;
                break;
            }
        if (focusedInside && OwningWindow())
            OwningWindow()->FocusElement(this);

        const int oldSelected = m_selectedIndex;
        if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            OwningWindow()->ClosePopup();
        m_openHeaderMenu = -1;
        m_pressedHeader = {};
        m_pressedHeaderItem = nullptr;
        if (!RemoveChildAt(static_cast<LKT::usize>(index), true))
            return false;
        if (ChildCount() == 0)
            m_selectedIndex = -1;
        else if (oldSelected > index)
            m_selectedIndex = oldSelected - 1;
        else if (oldSelected == index)
            m_selectedIndex = LKT::Min(index, static_cast<int>(ChildCount()) - 1);
        if (m_selectedIndex < 0 && ChildCount() > 0)
            m_selectedIndex = 0;
        m_selectionIndicatorValid = false;
        ClampHeaderScroll();
        EnsureSelectedHeaderVisible();
        SyncSelectionIndicator(false);
        InvalidateLayout();
        InvalidateVisual();
        if (m_changed && oldSelected != m_selectedIndex)
            m_changed(*this, oldSelected, m_selectedIndex, m_context);
        return true;
    }

    void TabControl::SetSelectedIndex(int value)
    {
        if (!CheckAccess())
            return;
        if (ChildCount() == 0)
        {
            m_selectedIndex = value < 0 ? 0 : value;
            m_selectionIndicatorValid = false;
            return;
        }
        if (value < 0)
            value = 0;
        if (value >= static_cast<int>(ChildCount()))
            value = static_cast<int>(ChildCount()) - 1;
        TabItem* requested = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(value)));
        if (requested && !requested->TabEnabled())
            return;
        if (value == m_selectedIndex)
        {
            EnsureSelectedHeaderVisible();
            if (!m_selectionIndicatorValid)
                SyncSelectionIndicator(false);
            InvalidateVisual();
            return;
        }
        const int old = m_selectedIndex;
        UIElement* oldPage =
            old >= 0 && old < static_cast<int>(ChildCount()) ? ChildAt(static_cast<LKT::usize>(old)) : nullptr;
        UIElement* focused = OwningWindow() ? OwningWindow()->FocusedElement() : nullptr;
        bool focusWasInOldPage = false;
        for (UIElement* current = focused; current; current = current->Parent())
        {
            if (current == oldPage)
            {
                focusWasInOldPage = true;
                break;
            }
        }
        m_selectedIndex = value;
        EnsureSelectedHeaderVisible();
        SyncSelectionIndicator(old >= 0);
        InvalidateLayout();
        InvalidateVisual();
        NotifyPropertyChanged(L"SelectedIndex");
        if (focusWasInOldPage && OwningWindow())
        {
            UIElement* newPage = ChildAt(static_cast<LKT::usize>(m_selectedIndex));
            LKT::PointerArray focusable;
            if (newPage)
                newPage->CollectFocusable(focusable);
            OwningWindow()->FocusElement(focusable.IsEmpty() ? nullptr : static_cast<UIElement*>(focusable.At(0)));
        }
        if (m_changed)
            m_changed(*this, old, value, m_context);
    }

    int TabControl::HeaderIndexAt(Point p) const noexcept
    {
        if (!HeaderViewportRect().Contains(p))
            return -1;
        for (int i = 0; i < static_cast<int>(ChildCount()); ++i)
            if (HeaderRect(i).Contains(p))
                return i;
        return -1;
    }

    UIElement* TabControl::HitTest(Point p)
    {
        if (!IsPointInsideVisualClip(p))
            return nullptr;
        if (AddButtonRect().Contains(p) || HeaderScrollBackwardRect().Contains(p) ||
            HeaderScrollForwardRect().Contains(p))
            return this;
        if (HeaderIndexAt(p) >= 0)
            return this;
        const int selected =
            (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(ChildCount())) ? m_selectedIndex : -1;
        if (selected >= 0)
        {
            UIElement* child = ChildAt(static_cast<LKT::usize>(selected));
            if (child)
            {
                UIElement* hit = child->HitTest(p);
                if (hit)
                    return hit;
            }
        }
        return this;
    }

    void TabControl::CollectFocusable(LKT::PointerArray& elements)
    {
        FrameworkElement::CollectFocusable(elements);
        const int selected =
            (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(ChildCount())) ? m_selectedIndex : -1;
        if (selected >= 0)
        {
            UIElement* child = ChildAt(static_cast<LKT::usize>(selected));
            if (child)
                child->CollectFocusable(elements);
        }
    }

    bool TabControl::ProcessAccessKey(wchar_t key)
    {
        if (FrameworkElement::ProcessAccessKey(key))
            return true;
        const int selected =
            (m_selectedIndex >= 0 && m_selectedIndex < static_cast<int>(ChildCount())) ? m_selectedIndex : -1;
        if (selected < 0)
            return false;
        UIElement* child = ChildAt(static_cast<LKT::usize>(selected));
        return child ? child->ProcessAccessKey(key) : false;
    }

    void TabControl::OnMouseDown(MouseEventArgs& a)
    {
        const TabHeaderHit hit = HeaderHitAt(a.position);
        SetHeaderHover(hit);
        m_pressedHeader = {};
        m_pressedHeaderItem = nullptr;
        if (!HeaderHitEnabled(hit))
        {
            a.handled = hit.part != TabHeaderPart::None;
            return;
        }
        m_pressedHeader = hit;
        if (hit.index >= 0)
            m_pressedHeaderItem = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(hit.index)));
        InvalidateVisual();
        a.handled = true;
        int direction =
            hit.part == TabHeaderPart::ScrollBackward ? -1 : (hit.part == TabHeaderPart::ScrollForward ? 1 : 0);
        if (direction)
        {
            m_lastHeaderStepDirection = direction;
            m_lastHeaderStepBaseIndex = m_selectedIndex;
            m_lastHeaderStepTick = ::GetTickCount64();
            MoveSelectedTab(direction);
            return;
        }
        ClearHeaderClickState();
        if (hit.part == TabHeaderPart::Header)
            SetSelectedIndex(hit.index);
        // Destructive and popup actions commit on release over the same target.
        // Leaving the hit region or losing mouse capture cancels the action.
    }

    void TabControl::OnMouseUp(MouseEventArgs& a)
    {
        const TabHeaderHit pressed = m_pressedHeader;
        TabItem* identity = m_pressedHeaderItem;
        const TabHeaderHit hit = HeaderHitAt(a.position);
        m_pressedHeader = {};
        m_pressedHeaderItem = nullptr;
        SetHeaderHover(hit);
        InvalidateVisual();
        a.handled = pressed.part != TabHeaderPart::None;
        if (hit != pressed || !HeaderHitEnabled(hit))
            return;
        if (hit.index >= 0 && ChildAt(static_cast<LKT::usize>(hit.index)) != identity)
            return;
        if (hit.part == TabHeaderPart::Close)
        {
            CloseTab(hit.index);
            return;
        }
        if (hit.part == TabHeaderPart::Menu)
        {
            ShowHeaderMenu(hit.index);
            return;
        }
        if (hit.part == TabHeaderPart::Add)
        {
            TabItem* item = m_addRequested ? m_addRequested(*this, m_addContext) : nullptr;
            if (!item)
            {
                item = new TabItem();
                if (item)
                    item->SetHeader(L"New Tab");
            }
            if (item && AddTab(item))
                SetSelectedIndex(static_cast<int>(ChildCount()) - 1);
        }
    }

    void TabControl::OnMouseDoubleClick(MouseEventArgs& a)
    {
        const TabHeaderHit hit = HeaderHitAt(a.position);
        const int direction =
            hit.part == TabHeaderPart::ScrollBackward ? -1 : (hit.part == TabHeaderPart::ScrollForward ? 1 : 0);
        if (!direction)
        {
            OnMouseDown(a);
            return;
        }
        const unsigned long long now = ::GetTickCount64();
        int baseIndex = m_selectedIndex;
        if (m_lastHeaderStepDirection == direction && m_lastHeaderStepBaseIndex >= 0 && now >= m_lastHeaderStepTick &&
            now - m_lastHeaderStepTick <= static_cast<unsigned long long>(::GetDoubleClickTime()) + 50ULL)
            baseIndex = m_lastHeaderStepBaseIndex;
        ClearHeaderClickState();
        SetHeaderHover(hit);
        m_pressedHeader = hit;
        m_pressedHeaderItem = nullptr;
        // The first click already moved one tab. A double-click must finish one
        // viewport page away from the original index, never one step plus a page.
        MoveSelectedTabPage(baseIndex, direction);
        InvalidateVisual();
        a.handled = true;
    }

    void TabControl::OnMouseWheel(MouseWheelEventArgs& a)
    {
        if (ChildCount() <= 1 || a.delta == 0 || !HeaderStripRect().Contains(a.position))
            return;
        ClearHeaderClickState();
        const int magnitude = a.delta < 0 ? -a.delta : a.delta;
        int steps = magnitude / WHEEL_DELTA;
        if (steps < 1)
            steps = 1;
        const int direction = a.delta > 0 ? -1 : 1;
        for (int i = 0; i < steps; ++i)
            if (!MoveSelectedTab(direction))
                break;
        a.handled = true;
    }

    void TabControl::OnKeyDown(KeyEventArgs& a)
    {
        const int count = static_cast<int>(ChildCount());
        if (count <= 0)
            return;
        ClearHeaderClickState();
        if (a.virtualKey == VK_HOME || a.virtualKey == VK_END)
        {
            const int start = a.virtualKey == VK_HOME ? 0 : count - 1;
            const int step = a.virtualKey == VK_HOME ? 1 : -1;
            for (int i = start; i >= 0 && i < count; i += step)
            {
                TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(i)));
                if (!item || item->TabEnabled())
                {
                    SetSelectedIndex(i);
                    break;
                }
            }
            a.handled = true;
            return;
        }
        if (a.virtualKey != VK_LEFT && a.virtualKey != VK_RIGHT && a.virtualKey != VK_UP && a.virtualKey != VK_DOWN)
            return;
        const int step = (a.virtualKey == VK_LEFT || a.virtualKey == VK_UP) ? -1 : 1;
        for (int n = 1; n <= count; ++n)
        {
            int i = (m_selectedIndex + step * n) % count;
            if (i < 0)
                i += count;
            TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(i)));
            if (!item || item->TabEnabled())
            {
                SetSelectedIndex(i);
                break;
            }
        }
        a.handled = true;
    }

    bool TabControl::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        (void)rect;
        (void)cornerRadius;
        return false;
    }

    Size TabControl::MeasureOverride(const Size& a)
    {
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const float extent = side ? m_headerMinWidth : m_headerHeight;
        Size d{side ? extent : 220.0f, side ? 220.0f : extent};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            child->Measure(
                {LKT::Max(0.0f, a.width - (side ? extent : 0.0f)), LKT::Max(0.0f, a.height - (side ? 0.0f : extent))});
            d.width = LKT::Max(d.width, child->DesiredSize().width + (side ? extent : 0.0f));
            d.height = LKT::Max(d.height, child->DesiredSize().height + (side ? 0.0f : extent));
        }
        return {LKT::Min(a.width, d.width), LKT::Min(a.height, d.height)};
    }

    void TabControl::ArrangeOverride(const Size&)
    {
        if (ChildCount() > 0 && m_selectedIndex >= static_cast<int>(ChildCount()))
            m_selectedIndex = static_cast<int>(ChildCount()) - 1;
        ClampHeaderScroll();
        EnsureSelectedHeaderVisible();
        const Rect r = ContentRect();
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child)
                child->Arrange(r);
        }
        const unsigned long long now = ::GetTickCount64();
        if (!m_selectionIndicatorValid || m_selectionAnimationUntil == 0 || now >= m_selectionAnimationUntil)
            SyncSelectionIndicator(false);
    }

    void TabControl::OnRender(RenderContext& c)
    {
        const bool side = m_placement == TabPlacement::Left || m_placement == TabPlacement::Right;
        const Rect strip = HeaderStripRect(), viewport = HeaderViewportRect(), body = ContentRect();
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const int count = static_cast<int>(ChildCount());
        const int selected = m_selectedIndex >= 0 && m_selectedIndex < count ? m_selectedIndex : -1;
        const bool headerPopupOpen = OwningWindow() && OwningWindow()->IsPopupOpenFor(this);

        if (BackBrush())
        {
            c.PushClip(body);
            c.FillRectangle(Bounds(), *BackBrush());
            c.PopClip();
        }
        else if (m_type == TabType::Card)
            c.FillRectangle(body, surface);

        // Keep the Card body/header shared edge open; clip the opening to the real
        // viewport so offscreen headers never erase a border below arrow buttons.
        if (m_type == TabType::Card)
        {
            const Rect h = selected >= 0 ? HeaderRect(selected) : Rect{};
            const float begin = side ? LKT::Max(h.y, viewport.y) : LKT::Max(h.x, viewport.x);
            const float end = side ? LKT::Min(h.y + h.height, viewport.y + viewport.height)
                                   : LKT::Min(h.x + h.width, viewport.x + viewport.width);
            const bool joins = selected >= 0 && end > begin;
            if (m_placement != TabPlacement::Top)
                c.DrawLine({body.x, body.y}, {body.x + body.width, body.y}, border, 1.0f);
            if (m_placement != TabPlacement::Bottom)
                c.DrawLine({body.x, body.y + body.height}, {body.x + body.width, body.y + body.height}, border, 1.0f);
            if (m_placement != TabPlacement::Left)
                c.DrawLine({body.x, body.y}, {body.x, body.y + body.height}, border, 1.0f);
            if (m_placement != TabPlacement::Right)
                c.DrawLine({body.x + body.width, body.y}, {body.x + body.width, body.y + body.height}, border, 1.0f);
            if (side)
            {
                const float x = m_placement == TabPlacement::Left ? body.x : body.x + body.width;
                if (joins)
                {
                    c.DrawLine({x, body.y}, {x, begin}, border, 1.0f);
                    c.DrawLine({x, end}, {x, body.y + body.height}, border, 1.0f);
                }
                else
                    c.DrawLine({x, body.y}, {x, body.y + body.height}, border, 1.0f);
            }
            else
            {
                const float y = m_placement == TabPlacement::Top ? body.y : body.y + body.height;
                if (joins)
                {
                    c.DrawLine({body.x, y}, {begin, y}, border, 1.0f);
                    c.DrawLine({end, y}, {body.x + body.width, y}, border, 1.0f);
                }
                else
                    c.DrawLine({body.x, y}, {body.x + body.width, y}, border, 1.0f);
            }
        }

        c.PushClip(viewport);
        // Only unoccupied ends need gap fills; each header paints its own single Back.
        if (count == 0)
            PaintHeaderBack(c, viewport, -1, false, false, false, true);
        else
        {
            const Rect first = HeaderRect(0), last = HeaderRect(count - 1);
            if (side)
            {
                PaintHeaderBack(c,
                                {viewport.x, viewport.y, viewport.width, LKT::Max(0.0f, first.y - viewport.y)},
                                -1,
                                false,
                                false,
                                false,
                                true);
                const float tail = last.y + last.height;
                PaintHeaderBack(c,
                                {viewport.x, tail, viewport.width, LKT::Max(0.0f, viewport.y + viewport.height - tail)},
                                -1,
                                false,
                                false,
                                false,
                                true);
            }
            else
            {
                PaintHeaderBack(c,
                                {viewport.x, viewport.y, LKT::Max(0.0f, first.x - viewport.x), viewport.height},
                                -1,
                                false,
                                false,
                                false,
                                true);
                const float tail = last.x + last.width;
                PaintHeaderBack(c,
                                {tail, viewport.y, LKT::Max(0.0f, viewport.x + viewport.width - tail), viewport.height},
                                -1,
                                false,
                                false,
                                false,
                                true);
            }
        }
        for (int i = 0; i < count; ++i)
        {
            const Rect h = HeaderRect(i);
            if (h.x + h.width <= viewport.x || h.x >= viewport.x + viewport.width || h.y + h.height <= viewport.y ||
                h.y >= viewport.y + viewport.height)
                continue;
            const TabItem* item = dynamic_cast<TabItem*>(ChildAt(static_cast<LKT::usize>(i)));
            const bool enabled = !item || item->TabEnabled();
            const bool hot = enabled && m_hoverHeader.index == i;
            const bool pressed = hot && m_pressedHeader == m_hoverHeader && m_pressedHeader.part != TabHeaderPart::None;
            const bool current = i == selected;
            PaintHeaderBack(c, h, i, current, hot, pressed, false);
            const Color edge = HeaderStateBorder(i, hot, pressed);
            if (m_type == TabType::Card || hot || pressed)
            {
                const float inset = m_type == TabType::Card ? 0.5f : 1.5f;
                const Rect b{h.x + inset,
                             h.y + inset,
                             LKT::Max(0.0f, h.width - 2 * inset),
                             LKT::Max(0.0f, h.height - 2 * inset)};
                const bool connected = m_type == TabType::Card && current;
                if (!connected || m_placement != TabPlacement::Bottom)
                    c.DrawLine({b.x, b.y}, {b.x + b.width, b.y}, edge, 1.0f);
                if (!connected || m_placement != TabPlacement::Top)
                    c.DrawLine({b.x, b.y + b.height}, {b.x + b.width, b.y + b.height}, edge, 1.0f);
                if (!connected || m_placement != TabPlacement::Right)
                    c.DrawLine({b.x, b.y}, {b.x, b.y + b.height}, edge, 1.0f);
                if (!connected || m_placement != TabPlacement::Left)
                    c.DrawLine({b.x + b.width, b.y}, {b.x + b.width, b.y + b.height}, edge, 1.0f);
            }
            const bool close = m_editable && item && item->Closable();
            const bool menu = item && item->HasHeaderMenu();
            const Rect iconRect = HeaderIconRect(i);
            Rect content{h.x + 10.0f, h.y, LKT::Max(0.0f, h.width - 20.0f), h.height};
            float right = content.x + content.width;
            if (close)
                right = LKT::Min(right, HeaderCloseRect(i).x - 4.0f);
            if (menu)
                right = LKT::Min(right, HeaderMenuButtonRect(i).x - 4.0f);
            if (iconRect.width > 0.0f)
                content.x = iconRect.x + iconRect.width + 4.0f;
            content.width = LKT::Max(0.0f, right - content.x);
            const Color fg = HeaderStateText(i, current, hot, pressed, enabled);
            c.DrawText(item ? item->Header() : LKT::String(L"Tab"),
                       content,
                       14.0f,
                       fg,
                       iconRect.width > 0.0f ? DWRITE_TEXT_ALIGNMENT_LEADING : DWRITE_TEXT_ALIGNMENT_CENTER,
                       DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (iconRect.width > 0.0f && item)
            {
                // Identity artwork shares its header state; it is not a separate
                // button and has no outline or one-pixel pressed displacement.
                const float size = LKT::Min(16.0f, LKT::Min(iconRect.width, iconRect.height) - 2.0f);
                if (size > 0.0f)
                    Icon::DrawNamed(c,
                                    item->IconName(),
                                    {iconRect.x + (iconRect.width - size) * 0.5f,
                                     iconRect.y + (iconRect.height - size) * 0.5f,
                                     size,
                                     size},
                                    fg);
            }
            if (close)
                PaintHeaderButton(c, HeaderCloseRect(i), L"Close", {TabHeaderPart::Close, i}, enabled, current);
            if (menu)
                PaintHeaderButton(c,
                                  HeaderMenuButtonRect(i),
                                  headerPopupOpen && m_openHeaderMenu == i ? L"Up" : L"Down",
                                  {TabHeaderPart::Menu, i},
                                  enabled,
                                  current,
                                  headerPopupOpen && m_openHeaderMenu == i);
        }
        c.PopClip();

        if (m_type == TabType::Line)
        {
            const float x = m_placement == TabPlacement::Left ? strip.x + strip.width - 0.5f : strip.x + 0.5f;
            const float y = m_placement == TabPlacement::Top ? strip.y + strip.height - 0.5f : strip.y + 0.5f;
            if (side)
                c.DrawLine({x, strip.y}, {x, strip.y + strip.height}, border, 1.0f);
            else
                c.DrawLine({strip.x, y}, {strip.x + strip.width, y}, border, 1.0f);
            const unsigned long long now = ::GetTickCount64();
            if (!m_selectionIndicatorValid || (m_selectionAnimationUntil != 0 && now >= m_selectionAnimationUntil))
                SyncSelectionIndicator(false);
            if (m_selectionIndicatorValid)
            {
                c.PushClip(viewport);
                c.FillRoundedRectangle({m_selectionX, m_selectionY, m_selectionWidth, m_selectionHeight},
                                       1.5f,
                                       ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237)));
                c.PopClip();
            }
        }
        if (HeaderOverflow())
        {
            PaintHeaderButton(c,
                              HeaderScrollBackwardRect(),
                              side ? L"Up" : L"Left",
                              {TabHeaderPart::ScrollBackward, -1},
                              AdjacentEnabledTabIndex(m_selectedIndex, -1) >= 0,
                              false);
            PaintHeaderButton(c,
                              HeaderScrollForwardRect(),
                              side ? L"Down" : L"Right",
                              {TabHeaderPart::ScrollForward, -1},
                              AdjacentEnabledTabIndex(m_selectedIndex, 1) >= 0,
                              false);
        }
        if (m_editable && m_showAddButton)
        {
            const Rect area = side ? Rect{strip.x, strip.y + strip.height - 42.0f, strip.width, 42.0f}
                                   : Rect{strip.x + strip.width - 42.0f, strip.y, 42.0f, strip.height};
            PaintHeaderGap(c, area, AddButtonRect());
            PaintHeaderButton(c, AddButtonRect(), L"Plus", {TabHeaderPart::Add, -1}, true, true);
        }
        if (selected >= 0)
        {
            // Content cannot paint over header buttons even if a child forgets its own clip.
            c.PushClip(body);
            UIElement* child = ChildAt(static_cast<LKT::usize>(selected));
            if (child)
                child->Render(c);
            c.PopClip();
        }
    }
}
