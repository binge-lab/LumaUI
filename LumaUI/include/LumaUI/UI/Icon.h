#pragma once

#include <LumaUI/UI/FrameworkElement.h>
#include <LumaUI/Graphics/Color.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class RenderContext;

    struct IconDefinition
    {
        const wchar_t* name = nullptr;
        const wchar_t* path = nullptr;
        float viewBoxWidth = 24.0f;
        float viewBoxHeight = 24.0f;
        float strokeWidth = 1.8f;
        bool filled = false;
    };

    class Icon final : public FrameworkElement
    {
    public:
        typedef void (*ClickHandler)(Icon& icon, RoutedEventArgs& args, void* context);

        Icon();
        ~Icon() override;

        // Binding a semantic action enables pointer feedback; decorative icons
        // retain their existing appearance and never take capture for a click.
        void SetClickHandler(ClickHandler handler, void* context = nullptr) noexcept;
        bool AcceptsPointerAction(Point point) const noexcept override;
        CursorKind QueryCursor(Point point) const noexcept override;
        void OnMouseEnter(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseCaptureLost() override;

        void SetIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_icon = value;
                InvalidateVisual();
            }
        }

        void SetIcon(const wchar_t* value)
        {
            SetIcon(LKT::String(value));
        }

        void SetData(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_data = value;
                InvalidateVisual();
            }
        }

        void SetData(const wchar_t* value)
        {
            SetData(LKT::String(value));
        }

        void SetIconSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_iconSize = value > 0.0f ? value : 1.0f;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_color = value;
                m_colorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetHoverColor(const Color& value) noexcept;
        void SetPressedColor(const Color& value) noexcept;
        Color HoverColor() const noexcept;
        Color PressedColor() const noexcept;

        void SetStrokeWidth(float value) noexcept
        {
            if (CheckAccess())
            {
                m_strokeWidth = value >= 0.0f ? value : 0.0f;
                m_strokeWidthExplicit = true;
                InvalidateVisual();
            }
        }

        void SetFilled(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_filled = value;
                m_filledExplicit = true;
                InvalidateVisual();
            }
        }

        void SetViewBox(float width, float height) noexcept;

        void SetViewBoxWidth(float value) noexcept
        {
            SetViewBox(value, m_viewBoxHeight);
        }

        void SetViewBoxHeight(float value) noexcept
        {
            SetViewBox(m_viewBoxWidth, value);
        }

        void SetRotation(float value) noexcept
        {
            if (CheckAccess())
            {
                m_rotation = value;
                InvalidateVisual();
            }
        }

        void SetSpin(bool value) noexcept;

        const LKT::String& IconName() const noexcept
        {
            return m_icon;
        }

        const LKT::String& Data() const noexcept
        {
            return m_data;
        }

        float IconSize() const noexcept
        {
            return m_iconSize;
        }

        float Rotation() const noexcept
        {
            return m_rotation;
        }

        bool Spin() const noexcept
        {
            return m_spin;
        }

        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;

        static const IconDefinition* Find(const LKT::String& name) noexcept;
        static LKT::usize BuiltInCount() noexcept;
        static const IconDefinition* BuiltInAt(LKT::usize index) noexcept;
        static bool DrawNamed(RenderContext& context,
                              const LKT::String& name,
                              const Rect& rect,
                              const Color& color,
                              float rotationDegrees = 0.0f,
                              float strokeWidthOverride = 0.0f);

        static bool DrawNamed(RenderContext& context,
                              const wchar_t* name,
                              const Rect& rect,
                              const Color& color,
                              float rotationDegrees = 0.0f,
                              float strokeWidthOverride = 0.0f)
        {
            return DrawNamed(context, LKT::String(name), rect, color, rotationDegrees, strokeWidthOverride);
        }

        static bool DrawNamedFillAndStroke(RenderContext& context,
                                           const LKT::String& name,
                                           const Rect& rect,
                                           const Color& fillColor,
                                           const Color& strokeColor,
                                           float strokeWidth = 1.0f,
                                           float rotationDegrees = 0.0f);

        static bool DrawNamedFillAndStroke(RenderContext& context,
                                           const wchar_t* name,
                                           const Rect& rect,
                                           const Color& fillColor,
                                           const Color& strokeColor,
                                           float strokeWidth = 1.0f,
                                           float rotationDegrees = 0.0f)
        {
            return DrawNamedFillAndStroke(
                context, LKT::String(name), rect, fillColor, strokeColor, strokeWidth, rotationDegrees);
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        LKT::String m_icon = L"Info";
        LKT::String m_data;
        Color m_color = Color::FromRgb(226, 232, 240);
        bool m_colorExplicit = false;
        Color m_hoverColor = Color::FromRgb(139, 92, 246);
        Color m_pressedColor = Color::FromRgb(124, 58, 237);
        bool m_hoverColorExplicit = false;
        bool m_pressedColorExplicit = false;
        ClickHandler m_click = nullptr;
        void* m_clickContext = nullptr;
        bool m_hovered = false;
        bool m_pressed = false;
        bool m_pointerArmed = false;
        float m_iconSize = 20.0f;
        float m_strokeWidth = 1.8f;
        bool m_strokeWidthExplicit = false;
        bool m_filled = false;
        bool m_filledExplicit = false;
        float m_viewBoxWidth = 24.0f;
        float m_viewBoxHeight = 24.0f;
        float m_rotation = 0.0f;
        bool m_spin = false;
        unsigned long long m_spinEpoch = 0;
    };
}
