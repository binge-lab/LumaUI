#include <LumaUI/UI/ModalDialog.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    ModalDialog::ModalDialog()
    {
        SetFocusable(false);
    }

    void ModalDialog::SetContent(UIElement* content)
    {
        if (!content)
            return;
        if (!CheckAccess())
        {
            delete content;
            return;
        }
        if (ChildCount() != 0)
        {
            // A modal layer has exactly one visual content root.
            delete content;
            return;
        }
        AddChild(content);
        InvalidateLayout();
    }

    void ModalDialog::SetDialogWidth(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_dialogWidth = value < 120.0f ? 120.0f : value;
        InvalidateLayout();
    }

    void ModalDialog::SetDialogHeight(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_dialogHeight = value < 80.0f ? 80.0f : value;
        InvalidateLayout();
    }

    void ModalDialog::SetOuterMargin(float value) noexcept
    {
        if (!CheckAccess())
            return;
        m_outerMargin = value < 0.0f ? 0.0f : value;
        InvalidateLayout();
    }

    void ModalDialog::SetPadding(const Thickness& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_padding = value;
        InvalidateLayout();
    }

    UIElement* ModalDialog::HitTest(Point point)
    {
        if (!Bounds().Contains(point))
            return nullptr;

        UIElement* content = Content();
        if (content)
        {
            UIElement* hit = content->HitTest(point);
            if (hit)
                return hit;
        }

        // Returning the modal layer itself blocks hit testing from reaching
        // the normal Window content beneath the semi-transparent overlay.
        return this;
    }

    Size ModalDialog::MeasureOverride(const Size& availableSize)
    {
        UIElement* content = Content();
        if (content)
        {
            const float maxWidth =
                LKT::Max(0.0f, availableSize.width - m_outerMargin * 2.0f - m_padding.left - m_padding.right);
            const float maxHeight =
                LKT::Max(0.0f, availableSize.height - m_outerMargin * 2.0f - m_padding.top - m_padding.bottom);
            content->Measure({maxWidth, maxHeight});
        }
        return availableSize;
    }

    void ModalDialog::ArrangeOverride(const Size& finalSize)
    {
        const float maxWidth = LKT::Max(0.0f, finalSize.width - m_outerMargin * 2.0f);
        const float maxHeight = LKT::Max(0.0f, finalSize.height - m_outerMargin * 2.0f);
        const float width = LKT::Min(m_dialogWidth, maxWidth);
        const float height = LKT::Min(m_dialogHeight, maxHeight);

        m_dialogBounds = {Bounds().x + (finalSize.width - width) * 0.5f,
                          Bounds().y + (finalSize.height - height) * 0.5f,
                          width,
                          height};

        UIElement* content = Content();
        if (content)
        {
            content->Arrange({m_dialogBounds.x + m_padding.left,
                              m_dialogBounds.y + m_padding.top,
                              LKT::Max(0.0f, m_dialogBounds.width - m_padding.left - m_padding.right),
                              LKT::Max(0.0f, m_dialogBounds.height - m_padding.top - m_padding.bottom)});
        }
    }

    void ModalDialog::OnRender(RenderContext& context)
    {
        Color overlay = m_overlayColor;
        if (!m_overlayColorExplicit)
        {
            overlay = ResolveThemeColor(ThemeColorRole::WindowBack, m_overlayColor);
            overlay.a = 0.72f;
        }
        const Color dialogBack =
            m_dialogBackExplicit ? m_dialogBackColor : ResolveThemeColor(ThemeColorRole::Surface, m_dialogBackColor);
        const Color border =
            m_borderColorExplicit ? m_borderColor : ResolveThemeColor(ThemeColorRole::Border, m_borderColor);

        context.FillRectangle(Bounds(), overlay);
        context.FillRoundedRectangle(m_dialogBounds, m_cornerRadius, dialogBack);
        context.DrawRoundedRectangle(m_dialogBounds, m_cornerRadius, border, 1.0f);

        UIElement* content = Content();
        if (content)
            content->Render(context);
    }
}
