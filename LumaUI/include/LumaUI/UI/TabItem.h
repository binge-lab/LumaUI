#pragma once

#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/TabTypes.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Text/StringArray.h>

namespace LUI
{
    class TabItem final : public StackPanel
    {
    public:
        void SetHoverBackColor(const Color& value) override
        {
            if (CheckAccess())
            {
                m_headerAppearance.hoverBack = value;
                m_headerAppearance.hasHoverBack = true;
                InvalidateVisual();
            }
        }

        Color HoverBackColor() const noexcept override
        {
            return m_headerAppearance.hoverBack;
        }

        void SetHoverTextColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_headerAppearance.hoverText = value;
                m_headerAppearance.hasHoverText = true;
                InvalidateVisual();
            }
        }

        Color HoverTextColor() const noexcept
        {
            return m_headerAppearance.hoverText;
        }

        void SetHoverBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_headerAppearance.hoverBorder = value;
                m_headerAppearance.hasHoverBorder = true;
                InvalidateVisual();
            }
        }

        Color HoverBorderColor() const noexcept
        {
            return m_headerAppearance.hoverBorder;
        }

        void SetPressedBackColor(const Color& value) override
        {
            if (CheckAccess())
            {
                m_headerAppearance.pressedBack = value;
                m_headerAppearance.hasPressedBack = true;
                InvalidateVisual();
            }
        }

        Color PressedBackColor() const noexcept override
        {
            return m_headerAppearance.pressedBack;
        }

        void SetPressedTextColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_headerAppearance.pressedText = value;
                m_headerAppearance.hasPressedText = true;
                InvalidateVisual();
            }
        }

        Color PressedTextColor() const noexcept
        {
            return m_headerAppearance.pressedText;
        }

        void SetPressedBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_headerAppearance.pressedBorder = value;
                m_headerAppearance.hasPressedBorder = true;
                InvalidateVisual();
            }
        }

        Color PressedBorderColor() const noexcept
        {
            return m_headerAppearance.pressedBorder;
        }

        const TabHeaderAppearance& HeaderAppearance() const noexcept
        {
            return m_headerAppearance;
        }

        TabItem()
        {
            SetSpacing(10.0f);
        }

        void SetHeader(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_header = value;
                InvalidateLayout();
            }
        }

        void SetHeader(const wchar_t* value)
        {
            SetHeader(LKT::String(value));
        }

        void SetIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_icon = value;
                InvalidateLayout();
            }
        }

        void SetIcon(const wchar_t* value)
        {
            SetIcon(LKT::String(value));
        }

        void SetTabEnabled(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_enabled = value;
                InvalidateVisual();
                InvalidateCursor();
            }
        }

        void SetClosable(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_closable = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        const LKT::String& Header() const noexcept
        {
            return m_header;
        }

        const LKT::String& IconName() const noexcept
        {
            return m_icon;
        }

        bool TabEnabled() const noexcept
        {
            return m_enabled;
        }

        bool Closable() const noexcept
        {
            return m_closable;
        }

        void SetHeaderWidth(float value) noexcept
        {
            if (CheckAccess())
            {
                m_headerWidth = value;
                InvalidateLayout();
            }
        }

        float HeaderWidth() const noexcept
        {
            return m_headerWidth;
        }

        void SetHeaderMenu(const LKT::String& value);

        const LKT::StringArray& HeaderMenuItems() const noexcept
        {
            return m_headerMenuItems;
        }

        bool HasHeaderMenu() const noexcept
        {
            return !m_headerMenuItems.IsEmpty();
        }

    private:
        TabHeaderAppearance m_headerAppearance;
        LKT::String m_header = L"Tab";
        LKT::String m_icon;
        bool m_enabled = true;
        bool m_closable = true;
        float m_headerWidth = -1.0f;
        LKT::StringArray m_headerMenuItems;
    };
}
