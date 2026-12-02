#include <LumaUI/UI/Icon.h>
#include "ControlIconCatalog.h"
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>

namespace
{
    // Built-in icons are SVG path-data, all normalized to a 24x24 viewBox.
    // They are intentionally semantic and reusable by controls; the current color
    // is supplied at draw time instead of being embedded into the SVG data.
    const LUI::IconDefinition kIcons[] = {
        {L"AlertSuccess", L"M12 3 A9 9 0 1 1 12 21 A9 9 0 1 1 12 3 M7.5 12 L10.5 15 L16.5 9", 24, 24, 1.8f, false},
        {L"AlertInfo", L"M12 3 A9 9 0 1 1 12 21 A9 9 0 1 1 12 3 M12 7.5 L12 7.6 M12 11 L12 16.5", 24, 24, 1.8f, false},
        {L"AlertWarning",
         L"M12 3 A9 9 0 1 1 12 21 A9 9 0 1 1 12 3 M12 7 L12 13 M12 16.5 L12 16.6",
         24,
         24,
         1.8f,
         false},
        {L"AlertError",
         L"M12 3 A9 9 0 1 1 12 21 A9 9 0 1 1 12 3 M8.5 8.5 L15.5 15.5 M15.5 8.5 L8.5 15.5",
         24,
         24,
         1.8f,
         false},
        {L"Close", L"M6 6 L18 18 M18 6 L6 18", 24, 24, 2.0f, false},
        {L"Search",
         L"M11 4 C7.134 4 4 7.134 4 11 C4 14.866 7.134 18 11 18 C14.866 18 18 14.866 18 11 C18 7.134 14.866 4 11 4 M16 16 L21 21",
         24,
         24,
         1.9f,
         false},
        {L"Eye",
         L"M2 12 C4.8 7.5 8.1 5.5 12 5.5 C15.9 5.5 19.2 7.5 22 12 C19.2 16.5 15.9 18.5 12 18.5 C8.1 18.5 4.8 16.5 2 12 M9 12 C9 10.343 10.343 9 12 9 C13.657 9 15 10.343 15 12 C15 13.657 13.657 15 12 15 C10.343 15 9 13.657 9 12",
         24,
         24,
         1.8f,
         false},
        {L"EyeInvisible",
         L"M3 3 L21 21 M9.7 5.8 C10.4 5.6 11.2 5.5 12 5.5 C15.9 5.5 19.2 7.5 22 12 C20.9 13.8 19.7 15.2 18.3 16.3 M14.2 14.2 C13.6 14.7 12.8 15 12 15 C10.343 15 9 13.657 9 12 C9 11.2 9.3 10.4 9.8 9.8 M6.1 6.5 C4.6 7.7 3.2 9.5 2 12 C4.8 16.5 8.1 18.5 12 18.5 C13.2 18.5 14.3 18.3 15.3 17.9",
         24,
         24,
         1.8f,
         false},
        {L"Up", L"M6 14 L12 8 L18 14", 24, 24, 2.0f, false},
        {L"Down", L"M6 10 L12 16 L18 10", 24, 24, 2.0f, false},
        {L"Left", L"M14 6 L8 12 L14 18", 24, 24, 2.0f, false},
        {L"Right", L"M10 6 L16 12 L10 18", 24, 24, 2.0f, false},
        {L"Plus", L"M12 5 L12 19 M5 12 L19 12", 24, 24, 2.0f, false},
        {L"Minus", L"M5 12 L19 12", 24, 24, 2.0f, false},
        {L"Check", L"M5 12.5 L10 17 L19 7", 24, 24, 2.1f, false},
        {L"Info",
         L"M12 8 L12 8.1 M12 11 L12 17 M12 3 C7.03 3 3 7.03 3 12 C3 16.97 7.03 21 12 21 C16.97 21 21 16.97 21 12 C21 7.03 16.97 3 12 3",
         24,
         24,
         1.8f,
         false},
        {L"Warning", L"M12 3 L22 20 L2 20 Z M12 9 L12 14 M12 17 L12 17.1", 24, 24, 1.8f, false},
        {L"Question",
         L"M9.5 9 C9.5 7.5 10.6 6.5 12.2 6.5 C13.8 6.5 15 7.4 15 8.9 C15 10.2 14.3 10.9 13.1 11.7 C12.2 12.3 12 12.8 12 14 M12 17 L12 17.1 M12 3 C7.03 3 3 7.03 3 12 C3 16.97 7.03 21 12 21 C16.97 21 21 16.97 21 12 C21 7.03 16.97 3 12 3",
         24,
         24,
         1.8f,
         false},
        {L"Calendar",
         L"M5 4 L19 4 C20.1 4 21 4.9 21 6 L21 19 C21 20.1 20.1 21 19 21 L5 21 C3.9 21 3 20.1 3 19 L3 6 C3 4.9 3.9 4 5 4 Z M7 2 L7 6 M17 2 L17 6 M3 9 L21 9",
         24,
         24,
         1.8f,
         false},
        {L"Clock",
         L"M12 3 C7.03 3 3 7.03 3 12 C3 16.97 7.03 21 12 21 C16.97 21 21 16.97 21 12 C21 7.03 16.97 3 12 3 M12 7 L12 12 L16 14",
         24,
         24,
         1.8f,
         false},
        {L"User",
         L"M12 4 C9.8 4 8 5.8 8 8 C8 10.2 9.8 12 12 12 C14.2 12 16 10.2 16 8 C16 5.8 14.2 4 12 4 M5 21 C5.4 16.8 7.8 14.5 12 14.5 C16.2 14.5 18.6 16.8 19 21",
         24,
         24,
         1.8f,
         false},
        {L"Home", L"M3 11 L12 3 L21 11 M5 9.5 L5 21 L19 21 L19 9.5 M9 21 L9 14 L15 14 L15 21", 24, 24, 1.8f, false},
        {L"Folder",
         L"M3 6 C3 4.9 3.9 4 5 4 H10 L12 6 H19 C20.1 6 21 6.9 21 8 V19 C21 20.1 20.1 21 19 21 H5 C3.9 21 3 20.1 3 19 Z",
         24,
         24,
         1.6f,
         false},
        {L"File", L"M6 3 H14 L19 8 V21 H6 Z M14 3 V8 H19", 24, 24, 1.6f, false},
        {L"Message",
         L"M4 5 H20 C21.1 5 22 5.9 22 7 V15 C22 16.1 21.1 17 20 17 H10 L5 21 V17 H4 C2.9 17 2 16.1 2 15 V7 C2 5.9 2.9 5 4 5 Z M7 11 L7.1 11 M12 11 L12.1 11 M17 11 L17.1 11",
         24,
         24,
         1.8f,
         false},
        {L"Pin", L"M8 3 H16 L15 8 L18 11 V13 H13 L12 21 L11 13 H6 V11 L9 8 Z", 24, 24, 1.5f, false},
        {L"Location",
         L"M12 22 C12 22 19 15.4 19 9 C19 5.13 15.87 2 12 2 C8.13 2 5 5.13 5 9 C5 15.4 12 22 12 22 Z M12 6 C10.34 6 9 7.34 9 9 C9 10.66 10.34 12 12 12 C13.66 12 15 10.66 15 9 C15 7.34 13.66 6 12 6 Z",
         24,
         24,
         1.45f,
         false},
        {L"Flag", L"M6 22 V3 M7 4 H18 L16 8 L18 12 H7 Z", 24, 24, 1.65f, false},
        {L"Settings",
         L"M12 8.5 C10.067 8.5 8.5 10.067 8.5 12 C8.5 13.933 10.067 15.5 12 15.5 C13.933 15.5 15.5 13.933 15.5 12 C15.5 10.067 13.933 8.5 12 8.5 M12 3 L13 5.2 L15.3 5.8 L17.2 4.4 L19.6 6.8 L18.2 8.7 L18.8 11 L21 12 L18.8 13 L18.2 15.3 L19.6 17.2 L17.2 19.6 L15.3 18.2 L13 18.8 L12 21 L11 18.8 L8.7 18.2 L6.8 19.6 L4.4 17.2 L5.8 15.3 L5.2 13 L3 12 L5.2 11 L5.8 8.7 L4.4 6.8 L6.8 4.4 L8.7 5.8 L11 5.2 Z",
         24,
         24,
         1.55f,
         false},
        {L"Edit", L"M4 20 L8.5 19 L19 8.5 L15.5 5 L5 15.5 Z M13.8 6.7 L17.3 10.2", 24, 24, 1.8f, false},
        {L"Delete",
         L"M5 7 L19 7 M9 7 L9 4 L15 4 L15 7 M7 7 L8 21 L16 21 L17 7 M10 11 L10 17 M14 11 L14 17",
         24,
         24,
         1.8f,
         false},
        {L"Download", L"M12 3 L12 15 M7 10 L12 15 L17 10 M4 20 L20 20", 24, 24, 1.9f, false},
        {L"Upload", L"M12 21 L12 9 M7 14 L12 9 L17 14 M4 4 L20 4", 24, 24, 1.9f, false},
        {L"Copy", L"M8 8 L20 8 L20 20 L8 20 Z M4 16 L4 4 L16 4", 24, 24, 1.8f, false},
        {L"Cut",
         L"M8 8 L20 20 M8 16 L20 4 M8 6 A3 3 0 1 1 2 6 A3 3 0 1 1 8 6 M8 18 A3 3 0 1 1 2 18 A3 3 0 1 1 8 18",
         24,
         24,
         1.8f,
         false},
        {L"Paste",
         L"M8 5 L5 5 L5 21 L19 21 L19 5 L16 5 M8 3 L16 3 L16 7 L8 7 Z M9 12 L15 12 M9 16 L15 16",
         24,
         24,
         1.8f,
         false},
        {L"Undo", L"M4 11 L4 5 M4 11 L10 11 M4 11 C7 3 21 4 21 13 C21 18 16 21 11 19", 24, 24, 1.8f, false},
        {L"Redo", L"M20 11 L20 5 M20 11 L14 11 M20 11 C17 3 3 4 3 13 C3 18 8 21 13 19", 24, 24, 1.8f, false},
        {L"SelectAll",
         L"M8 3 L3 3 L3 8 M16 3 L21 3 L21 8 M3 16 L3 21 L8 21 M21 16 L21 21 L16 21 M7 7 L17 7 L17 17 L7 17 Z",
         24,
         24,
         1.8f,
         false},
        {L"Menu", L"M4 7 L20 7 M4 12 L20 12 M4 17 L20 17", 24, 24, 2.0f, false},
        {L"More", L"M6 12 L6.1 12 M12 12 L12.1 12 M18 12 L18.1 12", 24, 24, 3.0f, false},
        {L"Refresh",
         L"M20 7 L20 3 L16 3 M20 3 L16.6 6.4 C15.3 5 13.5 4.2 11.5 4.2 C7.4 4.2 4 7.6 4 11.7 C4 15.8 7.4 19.2 11.5 19.2 C15 19.2 17.9 16.8 18.7 13.6",
         24,
         24,
         1.8f,
         false},
        {L"Palette",
         L"M12 3 C7 3 3 6.6 3 11 C3 15.4 6.6 19 11 19 L12 19 C13.1 19 14 18.1 14 17 C14 16.2 13.5 15.6 12.8 15.3 C12.3 15.1 12 14.6 12 14 C12 12.9 12.9 12 14 12 L16.5 12 C19 12 21 10 21 7.8 C21 5.2 17.2 3 12 3 M7 10 L7.2 10 M9 6.5 L9.2 6.5 M14 6 L14.2 6 M17 9 L17.2 9",
         24,
         24,
         2.0f,
         false},
        {L"Loading",
         L"M12 3 C7.03 3 3 7.03 3 12 C3 16.97 7.03 21 12 21 C16 21 19.4 18.4 20.6 14.8",
         24,
         24,
         2.2f,
         false},
        {L"ArrowUp", L"M12 20 L12 4 M6 10 L12 4 L18 10", 24, 24, 1.9f, false},
        {L"ArrowDown", L"M12 4 L12 20 M6 14 L12 20 L18 14", 24, 24, 1.9f, false},
        {L"Link",
         L"M9 15 L7.5 16.5 C5.6 18.4 2.6 18.4 0.7 16.5 C-1.2 14.6 -1.2 11.6 0.7 9.7 L4 6.4 C5.9 4.5 8.9 4.5 10.8 6.4 M15 9 L16.5 7.5 C18.4 5.6 21.4 5.6 23.3 7.5 C25.2 9.4 25.2 12.4 23.3 14.3 L20 17.6 C18.1 19.5 15.1 19.5 13.2 17.6 M7.5 12 L16.5 12",
         24,
         24,
         1.8f,
         false},
        {L"Code", L"M8 8 L4 12 L8 16 M16 8 L20 12 L16 16 M14 5 L10 19", 24, 24, 1.8f, false},
        {L"TriangleUp", L"M2 10 L12 2 L22 10 Z", 24, 12, 0.0f, true},
        {L"TriangleDown", L"M2 2 L22 2 L12 10 Z", 24, 12, 0.0f, true},
        {L"TriangleLeft", L"M10 2 L2 12 L10 22 Z", 12, 24, 0.0f, true},
        {L"TriangleRight", L"M2 2 L10 12 L2 22 Z", 12, 24, 0.0f, true},
        {L"WindowMinimize", L"M5 16 L19 16", 24, 24, 1.7f, false},
        {L"WindowMaximize", L"M5 5 H19 V19 H5 Z", 24, 24, 1.6f, false},
        {L"WindowRestore", L"M8 4 H19 V15 H8 Z M5 8 H8 M5 8 V19 H16 V15", 24, 24, 1.5f, false},
        {L"Star",
         L"M12 2 L15.1 8.3 L22 9.3 L17 14.1 L18.2 21 L12 17.8 L5.8 21 L7 14.1 L2 9.3 L8.9 8.3 Z",
         24,
         24,
         0.0f,
         true},
        {L"Heart",
         L"M12 21 L10.55 19.68 C5.4 15 2 11.9 2 8.1 C2 5 4.4 2.6 7.5 2.6 C9.2 2.6 10.9 3.4 12 4.7 C13.1 3.4 14.8 2.6 16.5 2.6 C19.6 2.6 22 5 22 8.1 C22 11.9 18.6 15 13.45 19.68 Z",
         24,
         24,
         0.0f,
         true}};

    const LKT::usize kIconCount = sizeof(kIcons) / sizeof(kIcons[0]);
}

namespace LUI
{
    Icon::Icon() = default;

    Icon::~Icon()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void Icon::SetClickHandler(ClickHandler handler, void* context) noexcept
    {
        if (!CheckAccess())
            return;
        m_click = handler;
        m_clickContext = context;
        m_pointerArmed = false;
        m_pressed = false;
        m_hovered = handler && IsPointerWithin();
        InvalidateCursor();
        InvalidateVisual();
    }

    bool Icon::AcceptsPointerAction(Point point) const noexcept
    {
        return m_click && Bounds().Contains(point) && IsPointInsideVisualClip(point);
    }

    CursorKind Icon::QueryCursor(Point point) const noexcept
    {
        return AcceptsPointerAction(point) ? CursorKind::Hand : CursorKind::Auto;
    }

    void Icon::OnMouseEnter(MouseEventArgs& args)
    {
        OnMouseMove(args);
    }

    void Icon::OnMouseMove(MouseEventArgs& args)
    {
        const bool hovered = AcceptsPointerAction(args.position);
        const bool pressed = hovered && m_pointerArmed && args.leftButtonDown;
        if (m_hovered != hovered || m_pressed != pressed)
        {
            m_hovered = hovered;
            m_pressed = pressed;
            InvalidateVisual();
        }
    }

    void Icon::OnMouseLeave(MouseEventArgs&)
    {
        if (m_hovered || m_pressed)
        {
            m_hovered = false;
            m_pressed = false;
            InvalidateVisual();
        }
    }

    void Icon::OnMouseDown(MouseEventArgs& args)
    {
        if (!args.leftButtonDown || !AcceptsPointerAction(args.position))
            return;
        m_pointerArmed = true;
        m_hovered = true;
        m_pressed = true;
        args.handled = true;
        InvalidateVisual();
    }

    void Icon::OnMouseUp(MouseEventArgs& args)
    {
        const bool clicked = m_pointerArmed && AcceptsPointerAction(args.position);
        m_pointerArmed = false;
        m_pressed = false;
        m_hovered = AcceptsPointerAction(args.position);
        InvalidateVisual();
        if (!clicked)
            return;
        args.handled = true;
        RoutedEventArgs clickArgs{};
        clickArgs.source = this;
        // A semantic callback may open a popup and clear Window input state.
        // It may also detach this tree, so do not access members afterward.
        const ClickHandler handler = m_click;
        void* context = m_clickContext;
        handler(*this, clickArgs, context);
    }

    void Icon::OnMouseCaptureLost()
    {
        m_pointerArmed = false;
        m_pressed = false;
        InvalidateVisual();
    }

    void Icon::SetHoverColor(const Color& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_hoverColor = value;
        m_hoverColorExplicit = true;
        InvalidateVisual();
        NotifyPropertyChanged(L"HoverColor");
    }

    void Icon::SetPressedColor(const Color& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_pressedColor = value;
        m_pressedColorExplicit = true;
        InvalidateVisual();
        NotifyPropertyChanged(L"PressedColor");
    }

    Color Icon::HoverColor() const noexcept
    {
        return m_hoverColorExplicit ? m_hoverColor : ResolveThemeColor(ThemeColorRole::AccentHover, m_hoverColor);
    }

    Color Icon::PressedColor() const noexcept
    {
        return m_pressedColorExplicit ? m_pressedColor : ResolveThemeColor(ThemeColorRole::Accent, m_pressedColor);
    }

    void Icon::SetViewBox(float width, float height) noexcept
    {
        if (!CheckAccess())
            return;
        m_viewBoxWidth = width > 0.0f ? width : 24.0f;
        m_viewBoxHeight = height > 0.0f ? height : 24.0f;
        InvalidateVisual();
    }

    void Icon::SetSpin(bool value) noexcept
    {
        if (!CheckAccess() || m_spin == value)
            return;
        m_spin = value;
        m_spinEpoch = 0;
        if (OwningWindow())
        {
            if (m_spin)
                OwningWindow()->RegisterAnimationClient(this);
            else
                OwningWindow()->UnregisterAnimationClient(this);
        }
        InvalidateVisual();
    }

    void Icon::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous != window)
        {
            m_pointerArmed = false;
            m_pressed = false;
            m_hovered = false;
        }
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        FrameworkElement::AttachToWindow(window);
        if (window && m_spin)
            window->RegisterAnimationClient(this);
    }

    void Icon::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_spin)
            return;
        if (m_spinEpoch == 0)
            m_spinEpoch = now;
        InvalidateAnimationVisual();
    }

    const IconDefinition* Icon::Find(const LKT::String& name) noexcept
    {
        for (LKT::usize i = 0; i < kIconCount; ++i)
            if (LKT::StringUtil::EqualsIgnoreCase(name, kIcons[i].name))
                return &kIcons[i];
        return Detail::FindControlIcon(name);
    }

    LKT::usize Icon::BuiltInCount() noexcept
    {
        return kIconCount + Detail::ControlIconCount();
    }

    const IconDefinition* Icon::BuiltInAt(LKT::usize index) noexcept
    {
        return index < kIconCount ? &kIcons[index] : Detail::ControlIconAt(index - kIconCount);
    }

    bool Icon::DrawNamed(RenderContext& context,
                         const LKT::String& name,
                         const Rect& rect,
                         const Color& color,
                         float rotationDegrees,
                         float strokeWidthOverride)
    {
        const IconDefinition* def = Find(name);
        if (!def || !def->path)
            return false;
        const float stroke = strokeWidthOverride > 0.0f ? strokeWidthOverride : def->strokeWidth;
        return context.DrawSvgPath(
            def->path, rect, def->viewBoxWidth, def->viewBoxHeight, color, stroke, def->filled, rotationDegrees);
    }

    bool Icon::DrawNamedFillAndStroke(RenderContext& context,
                                      const LKT::String& name,
                                      const Rect& rect,
                                      const Color& fillColor,
                                      const Color& strokeColor,
                                      float strokeWidth,
                                      float rotationDegrees)
    {
        const IconDefinition* def = Find(name);
        if (!def || !def->path)
            return false;
        bool ok = context.DrawSvgPath(
            def->path, rect, def->viewBoxWidth, def->viewBoxHeight, fillColor, 0.0f, true, rotationDegrees);
        if (strokeWidth > 0.0f && strokeColor.a > 0.0f)
            ok = context.DrawSvgPath(def->path,
                                     rect,
                                     def->viewBoxWidth,
                                     def->viewBoxHeight,
                                     strokeColor,
                                     strokeWidth,
                                     false,
                                     rotationDegrees) &&
                 ok;
        return ok;
    }

    Size Icon::MeasureOverride(const Size& availableSize)
    {
        const float size = LKT::Min(m_iconSize, LKT::Min(availableSize.width, availableSize.height));
        return {size, size};
    }

    void Icon::OnRender(RenderContext& context)
    {
        Color color = m_colorExplicit ? m_color : ResolveThemeColor(ThemeColorRole::Text, m_color);
        if (m_click && m_pressed)
            color = PressedColor();
        else if (m_click && m_hovered)
            color = HoverColor();
        float rotation = m_rotation;
        if (m_spin)
        {
            const unsigned long long now = ::GetTickCount64();
            if (m_spinEpoch == 0)
                m_spinEpoch = now;
            rotation += static_cast<float>((now - m_spinEpoch) % 1000ull) * 0.36f;
        }

        Rect target = Bounds();
        const float side = LKT::Min(m_iconSize, LKT::Min(target.width, target.height));
        target.x += (target.width - side) * 0.5f;
        target.y += (target.height - side) * 0.5f;
        target.width = side;
        target.height = side;

        if (!m_data.IsEmpty())
        {
            context.DrawSvgPath(
                m_data.CStr(), target, m_viewBoxWidth, m_viewBoxHeight, color, m_strokeWidth, m_filled, rotation);
            return;
        }

        const IconDefinition* def = Find(m_icon);
        if (!def)
            return;
        const float stroke = m_strokeWidthExplicit ? m_strokeWidth : def->strokeWidth;
        const bool filled = m_filledExplicit ? m_filled : def->filled;
        context.DrawSvgPath(def->path, target, def->viewBoxWidth, def->viewBoxHeight, color, stroke, filled, rotation);
    }
}
