#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/Graphics/Color.h>

namespace LUI
{
    // A windowless modal layer rendered inside the owning Window.
    // The layer covers the entire client area, blocks input to content below it,
    // and centers one owned content element inside a dialog surface.
    class ModalDialog final : public Panel
    {
    public:
        ModalDialog();

        // Takes ownership of content. ModalDialog supports one content element.
        void SetContent(UIElement* content);

        UIElement* Content() const noexcept
        {
            return ChildCount() > 0 ? ChildAt(0) : nullptr;
        }

        void SetDialogWidth(float value) noexcept;
        void SetDialogHeight(float value) noexcept;
        void SetOuterMargin(float value) noexcept;
        void SetPadding(const Thickness& value) noexcept;

        void SetOverlayColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_overlayColor = value;
                m_overlayColorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetDialogBackColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_dialogBackColor = value;
                m_dialogBackExplicit = true;
                InvalidateVisual();
            }
        }

        void SetDialogBackground(const Color& value) noexcept
        {
            SetDialogBackColor(value);
        } // legacy alias

        void SetBorderColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_borderColor = value;
                m_borderColorExplicit = true;
                InvalidateVisual();
            }
        }

        void SetCornerRadius(float value) noexcept
        {
            if (CheckAccess())
            {
                m_cornerRadius = value < 0.0f ? 0.0f : value;
                InvalidateVisual();
            }
        }

        float DialogWidth() const noexcept
        {
            return m_dialogWidth;
        }

        float DialogHeight() const noexcept
        {
            return m_dialogHeight;
        }

        const Rect& DialogBounds() const noexcept
        {
            return m_dialogBounds;
        }

        UIElement* HitTest(Point point) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        float m_dialogWidth = 560.0f;
        float m_dialogHeight = 360.0f;
        float m_outerMargin = 24.0f;
        Thickness m_padding{24.0f};
        Color m_overlayColor = Color::FromArgb(150, 0, 0, 0);
        Color m_dialogBackColor = Color::FromRgb(15, 23, 42);
        Color m_borderColor = Color::FromRgb(71, 85, 105);
        bool m_overlayColorExplicit = false;
        bool m_dialogBackExplicit = false;
        bool m_borderColorExplicit = false;
        float m_cornerRadius = 14.0f;
        Rect m_dialogBounds{};
    };
}
