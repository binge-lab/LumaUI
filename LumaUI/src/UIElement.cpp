#include <LumaUI/UI/UIElement.h>
#include <LumaUI/UI/Badge.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Graphics/Brush.h>
#include <LumaKit/Core/Utility.h>
#include <d2d1helper.h>

namespace LUI
{
    void UIElement::SetCursor(CursorKind value) noexcept
    {
        if (!CheckAccess() || m_cursor == value)
            return;
        m_cursor = value;
        InvalidateCursor();
    }

    void UIElement::InvalidateCursor() noexcept
    {
        if (m_window)
            m_window->RequestPointerRefresh();
    }

    UIElement::~UIElement()
    {
        DetachBadges();
        if (m_window)
            m_window->DetachPlacementTarget(this);
        if (m_cachedClipGeometry)
        {
            m_cachedClipGeometry->Release();
            m_cachedClipGeometry = nullptr;
        }
        for (LKT::usize i = 0; i < m_bindings.Count(); ++i)
            delete static_cast<BindingSpec*>(m_bindings.At(i));
        m_bindings.Clear();
    }

    void UIElement::Measure(const Size& availableSize)
    {
        Size inner = Deflate(availableSize, m_margin);
        // Measure descendants within the same explicit size that Arrange will use.
        // In particular a fixed-width padded parent must not measure wrapped text
        // against the ScrollViewer's unbounded extent or the entire Window width.
        if (m_width >= 0.0f)
            inner.width = LKT::Min(inner.width, m_width);
        if (m_height >= 0.0f)
            inner.height = LKT::Min(inner.height, m_height);
        Size desired = MeasureOverride(inner);
        if (m_width >= 0.0f)
            desired.width = m_width;
        if (m_height >= 0.0f)
            desired.height = m_height;

        m_desiredSize.width = LKT::Max(0.0f, desired.width + m_margin.left + m_margin.right);
        m_desiredSize.height = LKT::Max(0.0f, desired.height + m_margin.top + m_margin.bottom);
    }

    void UIElement::Arrange(const Rect& finalRect)
    {
        Rect arranged{finalRect.x + m_margin.left,
                      finalRect.y + m_margin.top,
                      LKT::Max(0.0f, finalRect.width - m_margin.left - m_margin.right),
                      LKT::Max(0.0f, finalRect.height - m_margin.top - m_margin.bottom)};

        const float availableWidth = arranged.width;
        const float availableHeight = arranged.height;
        const float desiredContentWidth = LKT::Max(0.0f, m_desiredSize.width - m_margin.left - m_margin.right);
        const float desiredContentHeight = LKT::Max(0.0f, m_desiredSize.height - m_margin.top - m_margin.bottom);

        if (m_width >= 0.0f)
            arranged.width = LKT::Min(availableWidth, m_width);
        else if (m_horizontalAlignment != HorizontalAlignment::Stretch)
            arranged.width = LKT::Min(availableWidth, desiredContentWidth);

        if (m_height >= 0.0f)
            arranged.height = LKT::Min(availableHeight, m_height);
        else if (m_verticalAlignment != VerticalAlignment::Stretch)
            arranged.height = LKT::Min(availableHeight, desiredContentHeight);

        if (m_horizontalAlignment == HorizontalAlignment::Center)
            arranged.x += (availableWidth - arranged.width) * 0.5f;
        else if (m_horizontalAlignment == HorizontalAlignment::Right)
            arranged.x += availableWidth - arranged.width;

        if (m_verticalAlignment == VerticalAlignment::Center)
            arranged.y += (availableHeight - arranged.height) * 0.5f;
        else if (m_verticalAlignment == VerticalAlignment::Bottom)
            arranged.y += availableHeight - arranged.height;

        const bool boundsChanged = arranged.x != m_bounds.x || arranged.y != m_bounds.y ||
                                   arranged.width != m_bounds.width || arranged.height != m_bounds.height;
        m_bounds = arranged;
        if (boundsChanged)
            InvalidateClipGeometry();
        ArrangeOverride({arranged.width, arranged.height});
    }

    void UIElement::Render(RenderContext& context)
    {
        if (m_opacity <= 0.001f || m_bounds.width <= 0.0f || m_bounds.height <= 0.0f)
            return;
        // Skip controls that are completely outside the active Window/ancestor clip.
        // A small inflation preserves focus/chrome that intentionally extends a few DIPs.
        const Rect paintBounds = AdornedBounds();
        if (!context.IsRectVisible(paintBounds, 4.0f))
            return;
        if (context.RenderPassId() != 0)
            m_lastRenderedPassId = context.RenderPassId();
        const bool useOpacity = m_opacity < 0.999f;
        if (useOpacity)
            context.PushOpacity(paintBounds, m_opacity);

        // Back participates in the same opacity lifetime as content, but is drawn before
        // the content clip. Controls draw the Back using their visual geometry, so rounded
        // or custom-path shells do not require an extra clip layer here.
        OnRenderBack(context);

        bool clipped = false;
        bool geometryClip = false;
        if (m_clipToBounds && m_bounds.width > 0.0f && m_bounds.height > 0.0f)
        {
            const float radius = ClipCornerRadius();
            if (radius <= 0.01f && !HasCustomClipGeometry())
            {
                context.PushClip(m_bounds);
                clipped = true;
            }
            else
            {
                ID2D1Geometry* clipGeometry = EnsureClipGeometry(context);
                if (clipGeometry)
                {
                    context.PushGeometryClip(clipGeometry, m_bounds);
                    clipped = true;
                    geometryClip = true;
                }
                else
                {
                    context.PushClip(m_bounds);
                    clipped = true;
                }
            }
        }

        OnRender(context);

        if (clipped)
        {
            if (geometryClip)
                context.PopGeometryClip();
            else
                context.PopClip();
        }

        // Border/focus chrome is drawn after content clipping so child content can never
        // cover it. Control implements this stage; plain UIElement leaves it empty.
        OnRenderBorder(context);

        // Focus is drawn after content clipping so the focus visual is never cut off by
        // a rounded content mask. Chrome borders are also drawn by Control after this call.
        if (m_isFocused && !UsesCustomFocusVisual())
        {
            Rect focusRect{};
            float focusRadius = 0.0f;
            if (GetFocusVisual(focusRect, focusRadius))
            {
                const float padding = LKT::Max(0.0f, FocusVisualPadding());
                focusRect.x -= padding;
                focusRect.y -= padding;
                focusRect.width += padding * 2.0f;
                focusRect.height += padding * 2.0f;
                focusRadius += padding;
                Color focusColor{};
                float focusThickness = m_focusBorderThickness;
                StrokeStyle focusStyle = m_focusBorderStyle;
                GetFocusVisualStyle(focusColor, focusThickness, focusStyle);
                if (focusThickness > 0.0f)
                {
                    // Custom visual shapes keep focus feedback on the same geometry.
                    // Padding is intentionally ignored for arbitrary paths because an
                    // exact robust geometry offset is not universally available in D2D1.
                    ID2D1Geometry* focusGeometry = HasCustomClipGeometry() ? EnsureClipGeometry(context) : nullptr;
                    if (focusGeometry)
                        context.DrawGeometry(focusGeometry, focusColor, focusThickness, focusStyle);
                    else
                        context.DrawRoundedRectangle(
                            focusRect, LKT::Max(0.0f, focusRadius), focusColor, focusThickness, focusStyle);
                }
            }
        }

        // Adornments follow this subtree's Z-order and ancestor clip. The target's
        // own content clip has already been popped, so a corner badge may protrude.
        RenderBadges(context);
        if (useOpacity)
            context.PopOpacity();
    }

    bool UIElement::WasRenderedInCurrentWindowPass() const noexcept
    {
        return m_window && m_lastRenderedPassId != 0 && m_lastRenderedPassId == m_window->CurrentRenderPassId();
    }

    void UIElement::InvalidateAnimationVisual()
    {
        if (WasRenderedInCurrentWindowPass())
            InvalidateVisual();
    }

    void UIElement::GetFocusVisualStyle(Color& color, float& thickness, StrokeStyle& strokeStyle) const noexcept
    {
        color = m_focusBorderColorExplicit ? m_focusBorderColor
                                           : ResolveThemeColor(ThemeColorRole::Focus, m_focusBorderColor);
        thickness = m_focusBorderThickness;
        strokeStyle = m_focusBorderStyle;
    }

    Color UIElement::ResolveThemeColor(ThemeColorRole role, const Color& fallback) const noexcept
    {
        return m_window ? m_window->ThemeColorValue(role) : fallback;
    }

    UIElement* UIElement::HitTest(Point point)
    {
        return IsPointInsideVisualClip(point) ? this : nullptr;
    }

    bool UIElement::IsPointInsideVisualClip(Point point) const noexcept
    {
        if (!m_bounds.Contains(point))
            return false;
        if (!m_clipToBounds)
            return true;
        if (m_cachedClipGeometry)
        {
            BOOL contains = FALSE;
            if (SUCCEEDED(m_cachedClipGeometry->FillContainsPoint(D2D1::Point2F(point.x, point.y), nullptr, &contains)))
                return contains != FALSE;
        }
        return ClipCornerRadius() <= 0.01f || RoundedRectContains(m_bounds, ClipCornerRadius(), point);
    }

    ID2D1Geometry* UIElement::EnsureClipGeometry(RenderContext& context)
    {
        if (!m_cachedClipGeometry)
        {
            m_cachedClipGeometry = BuildClipGeometry(context);
            m_cachedClipBounds = m_bounds;
            m_cachedClipRadius = ClipCornerRadius();
        }
        return m_cachedClipGeometry;
    }

    ID2D1Geometry* UIElement::BuildClipGeometry(RenderContext& context) const
    {
        if (!m_clipPath.IsEmpty())
        {
            const float viewBoxWidth = m_clipPathViewBoxWidth > 0.01f ? m_clipPathViewBoxWidth : 100.0f;
            const float viewBoxHeight = m_clipPathViewBoxHeight > 0.01f ? m_clipPathViewBoxHeight : 100.0f;
            return context.CreateSvgPathGeometry(m_clipPath.CStr(), m_bounds, viewBoxWidth, viewBoxHeight, true, 0.0f);
        }
        const float radius = ClipCornerRadius();
        return radius > 0.01f ? context.CreateRoundedGeometry(m_bounds, radius) : nullptr;
    }

    void UIElement::SetClipPath(const LKT::String& value)
    {
        if (!CheckAccess() || m_clipPath == value)
            return;
        m_clipPath = value;
        if (!m_clipPath.IsEmpty())
            m_clipToBounds = true;
        InvalidateClipGeometry();
        NotifyPropertyChanged(L"ClipPath");
        InvalidateVisual();
    }

    void UIElement::SetClipPathViewBox(float width, float height) noexcept
    {
        if (!CheckAccess())
            return;
        width = width > 0.01f ? width : 100.0f;
        height = height > 0.01f ? height : 100.0f;
        if (m_clipPathViewBoxWidth == width && m_clipPathViewBoxHeight == height)
            return;
        m_clipPathViewBoxWidth = width;
        m_clipPathViewBoxHeight = height;
        InvalidateClipGeometry();
        NotifyPropertyChanged(L"ClipPathViewBoxWidth");
        NotifyPropertyChanged(L"ClipPathViewBoxHeight");
        InvalidateVisual();
    }

    float UIElement::ClipCornerRadius() const noexcept
    {
        return m_clipCornerRadius >= 0.0f ? m_clipCornerRadius : LKT::Max(0.0f, VisualCornerRadius());
    }

    void UIElement::InvalidateClipGeometry() noexcept
    {
        if (m_cachedClipGeometry)
        {
            m_cachedClipGeometry->Release();
            m_cachedClipGeometry = nullptr;
        }
        m_cachedClipRadius = -1.0f;
        m_cachedClipBounds = {};
    }

    UIElement* UIElement::FindName(const LKT::String& name)
    {
        return (!m_name.IsEmpty() && m_name == name) ? this : nullptr;
    }

    void UIElement::CollectFocusable(LKT::PointerArray& elements)
    {
        if (m_focusable && m_isTabStop)
            elements.Add(this);
    }

    bool UIElement::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        (void)rect;
        (void)cornerRadius;
        return false;
    }

    void UIElement::SetName(const LKT::String& name)
    {
        if (!CheckAccess())
            return;
        m_name = name;
        NotifyPropertyChanged(L"Name");
    }

    void UIElement::SetName(LKT::String&& name)
    {
        if (!CheckAccess())
            return;
        m_name = name;
        NotifyPropertyChanged(L"Name");
    }

    void UIElement::SetToolTip(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_toolTip = value;
        NotifyPropertyChanged(L"ToolTip");
    }

    void UIElement::SetWidth(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_width = value;
        NotifyPropertyChanged(L"Width");
        InvalidateLayout();
    }

    void UIElement::SetHeight(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_height = value;
        NotifyPropertyChanged(L"Height");
        InvalidateLayout();
    }

    void UIElement::SetMargin(const Thickness& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_margin = value;
        NotifyPropertyChanged(L"Margin");
        InvalidateLayout();
    }

    void UIElement::SetOpacity(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_opacity = LKT::Clamp(value, 0.0f, 1.0f);
        NotifyPropertyChanged(L"Opacity");
        InvalidateVisual();
    }

    void UIElement::SetBackColor(const Color& value)
    {
        (void)value;
    }

    void UIElement::SetHoverBackColor(const Color& value)
    {
        (void)value;
    }

    void UIElement::SetPressedBackColor(const Color& value)
    {
        (void)value;
    }

    void UIElement::SetFocusBackColor(const Color& value)
    {
        (void)value;
    }

    void UIElement::SetDisabledBackColor(const Color& value)
    {
        (void)value;
    }

    void UIElement::SetBackBrush(Brush* brush)
    {
        delete brush;
    }

    bool UIElement::Focus()
    {
        return m_focusable && m_window ? m_window->FocusElement(this) : false;
    }

    bool UIElement::CheckAccess() const noexcept
    {
        return !m_window || m_window->CheckAccess();
    }

    void UIElement::AddBinding(const BindingSpec& spec)
    {
        if (!CheckAccess())
            return;
        BindingSpec* copy = new BindingSpec();
        *copy = spec;
        if (!m_bindings.Add(copy))
        {
            delete copy;
            return;
        }
        if (m_window)
            m_window->Bindings().Register(this, *copy);
    }

    const BindingSpec* UIElement::BindingAt(LKT::usize index) const noexcept
    {
        return index < m_bindings.Count() ? static_cast<const BindingSpec*>(m_bindings.At(index)) : nullptr;
    }

    bool UIElement::BeginAnimation(const LKT::String& property, double to, unsigned int durationMs)
    {
        return m_window ? m_window->Animations().BeginTo(this, property, to, durationMs) : false;
    }

    void UIElement::NotifyPropertyChanged(const wchar_t* property)
    {
        NotifyPropertyChanged(LKT::String(property));
    }

    void UIElement::NotifyPropertyChanged(const LKT::String& property)
    {
        if (m_window)
            m_window->Bindings().NotifyPropertyChanged(this, property);
        if (m_propertyChangedHandler && !m_notifyingProperty)
        {
            m_notifyingProperty = true;
            m_propertyChangedHandler(*this, property, m_propertyChangedContext);
            m_notifyingProperty = false;
        }
    }

    void UIElement::AttachToWindow(Window* window)
    {
        if (m_window && m_window != window)
        {
            DetachBadges();
            m_window->DetachPlacementTarget(this);
        }
        m_window = window;
        if (m_window)
        {
            for (LKT::usize i = 0; i < m_bindings.Count(); ++i)
            {
                BindingSpec* spec = static_cast<BindingSpec*>(m_bindings.At(i));
                if (spec)
                    m_window->Bindings().Register(this, *spec);
            }
        }
    }

    void UIElement::InvalidateVisual()
    {
        if (m_window)
            m_window->Invalidate();
    }

    void UIElement::InvalidateLayout()
    {
        if (m_window)
            m_window->RequestLayout();
    }

    Size UIElement::MeasureOverride(const Size& availableSize)
    {
        return availableSize;
    }

    void UIElement::ArrangeOverride(const Size& finalSize)
    {
        (void)finalSize;
    }

    void UIElement::OnRender(RenderContext& context)
    {
        (void)context;
    }
    bool UIElement::RegisterBadge(Badge* badge)
    {
        for (LKT::usize i = 0; i < m_attachedBadges.Count(); ++i)
        {
            if (m_attachedBadges.At(i) == badge)
                return true;
        }
        return m_attachedBadges.Add(badge);
    }

    Rect UIElement::AdornedBounds() const noexcept
    {
        Rect result = Bounds();
        for (LKT::usize i = 0; i < m_attachedBadges.Count(); ++i)
        {
            const Badge* badge = static_cast<const Badge*>(m_attachedBadges.At(i));
            const Rect rect = badge->AdornmentBounds();
            if (rect.width <= 0.0f || rect.height <= 0.0f)
                continue;
            const float left = LKT::Min(result.x, rect.x);
            const float top = LKT::Min(result.y, rect.y);
            const float right = LKT::Max(result.x + result.width, rect.x + rect.width);
            const float bottom = LKT::Max(result.y + result.height, rect.y + rect.height);
            result = {left, top, right - left, bottom - top};
        }
        return result;
    }

    void UIElement::UnregisterBadge(Badge* badge) noexcept
    {
        for (LKT::usize i = 0; i < m_attachedBadges.Count(); ++i)
        {
            if (m_attachedBadges.At(i) == badge)
            {
                m_attachedBadges.RemoveAt(i);
                InvalidateVisual();
                return;
            }
        }
    }

    void UIElement::DetachBadges() noexcept
    {
        for (LKT::usize i = 0; i < m_attachedBadges.Count(); ++i)
            static_cast<Badge*>(m_attachedBadges.At(i))->OnTargetDetached();
        m_attachedBadges.Clear();
    }

    void UIElement::RenderBadges(RenderContext& context)
    {
        for (LKT::usize i = 0; i < m_attachedBadges.Count(); ++i)
            static_cast<Badge*>(m_attachedBadges.At(i))->DrawAttached(context);
    }

}
