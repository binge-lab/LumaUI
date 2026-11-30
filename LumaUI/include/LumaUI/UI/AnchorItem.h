#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class AnchorItem final : public Control
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        AnchorItem();

        void SetTitle(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_title = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetTitle(const wchar_t* value)
        {
            SetTitle(LKT::String(value));
        }

        void SetTargetName(const LKT::String& value)
        {
            if (CheckAccess())
                m_targetName = value;
        }

        void SetTargetName(const wchar_t* value)
        {
            SetTargetName(LKT::String(value));
        }

        void SetTargetOffset(float value) noexcept
        {
            if (CheckAccess())
                m_targetOffset = value;
        }

        void SetLevel(int value) noexcept
        {
            if (CheckAccess())
            {
                m_level = value < 0 ? 0 : value;
                InvalidateLayout();
            }
        }

        const LKT::String& Title() const noexcept
        {
            return m_title;
        }

        const LKT::String& TargetName() const noexcept
        {
            return m_targetName;
        }

        float TargetOffset() const noexcept
        {
            return m_targetOffset;
        }

        int Level() const noexcept
        {
            return m_level;
        }

        bool IsActive() const noexcept
        {
            return m_active;
        }

        void SetActive(bool value) noexcept
        {
            if (m_active != value)
            {
                m_active = value;
                InvalidateVisual();
            }
        }

        void OnMouseEnter(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        LKT::String m_title = L"Anchor";
        LKT::String m_targetName;
        float m_targetOffset = -1.0f;
        int m_level = 0;
        bool m_active = false;
        bool m_hovered = false;
    };
}
