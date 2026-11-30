#pragma once

#include <LumaUI/UI/Control.h>

namespace LUI
{
    enum class BadgeMode
    {
        Standard,
        Ribbon
    };

    enum class BadgePlacement
    {
        TopRight,
        TopLeft,
        BottomRight,
        BottomLeft
    };

    enum class BadgeStatus
    {
        Default,
        Success,
        Processing,
        Error,
        Warning
    };

    // Non-interactive adornment. Window owns Badge; the target owns no Badge memory.
    // Painted after the target subtree, inside the target's ancestor clip/opacity,
    // but outside the target's own content clip. It never consumes pointer input.
    class Badge final : public Control
    {
    public:
        Badge();
        ~Badge() override;
        void SetMode(BadgeMode value);
        BadgeMode Mode() const noexcept
        {
            return m_mode;
        }
        void SetRibbonInset(float value);
        float RibbonInset() const noexcept
        {
            return m_ribbonInset;
        }
        void SetRibbonOverhang(float value);
        float RibbonOverhang() const noexcept
        {
            return m_ribbonOverhang;
        }
        void SetRibbonHeight(float value);
        float RibbonHeight() const noexcept
        {
            return m_ribbonHeight;
        }
        bool SetTarget(UIElement* target);
        UIElement* Target() const noexcept
        {
            return m_target;
        }
        void SetTargetName(const LKT::String& name);
        const LKT::String& TargetName() const noexcept
        {
            return m_targetName;
        }
        void SetCount(int value);
        int Count() const noexcept
        {
            return m_count;
        }
        void SetOverflowCount(int value);
        int OverflowCount() const noexcept
        {
            return m_overflowCount;
        }
        void SetShowZero(bool value);
        bool ShowZero() const noexcept
        {
            return m_showZero;
        }
        void SetDot(bool value);
        bool Dot() const noexcept
        {
            return m_dot;
        }
        void SetText(const LKT::String& value);
        const LKT::String& Text() const noexcept
        {
            return m_text;
        }
        void SetBadgeVisible(bool value);
        bool BadgeVisible() const noexcept
        {
            return m_visible;
        }
        void SetBadgeColor(const Color& value);
        void ClearBadgeColor();
        void SetStatus(BadgeStatus value);
        BadgeStatus Status() const noexcept
        {
            return m_status;
        }
        void SetPlacement(BadgePlacement value);
        BadgePlacement Placement() const noexcept
        {
            return m_placement;
        }
        void SetOffset(Point value);
        Point Offset() const noexcept
        {
            return m_offset;
        }
        void SetSmall(bool value);
        bool Small() const noexcept
        {
            return m_small;
        }
        const LKT::String& DisplayText() const noexcept
        {
            return m_label;
        }
        bool IsDisplayed() const noexcept;
        Rect AdornmentBounds() const noexcept;
        UIElement* HitTest(Point) override
        {
            return nullptr;
        }
        bool AcceptsPointerAction(Point) const noexcept override
        {
            return false;
        }
        void CollectFocusable(LKT::PointerArray&) override {}
        bool ProvidesOpaqueCoverage(Rect&) const noexcept override
        {
            return false;
        }
    private:
        friend class UIElement;
        friend class Window;
        void DrawAttached(RenderContext& context);
        void OnTargetDetached() noexcept;
        bool LinkTarget(UIElement* target);
        void UpdateLabel();
        void Changed();
        Color Tone() const noexcept;
        float RibbonLabelWidth() const noexcept;
        BadgeMode m_mode = BadgeMode::Standard;
        float m_ribbonInset = 8.0f;
        float m_ribbonOverhang = 8.0f;
        float m_ribbonHeight = 24.0f;
        mutable float m_ribbonLabelWidth = -1.0f;
        UIElement* m_target = nullptr;
        LKT::String m_targetName;
        LKT::String m_text;
        LKT::String m_label;
        int m_count = 0;
        int m_overflowCount = 99;
        bool m_showZero = false;
        bool m_dot = false;
        bool m_visible = true;
        bool m_small = false;
        bool m_colorExplicit = false;
        Color m_badgeColor{};
        BadgeStatus m_status = BadgeStatus::Error;
        BadgePlacement m_placement = BadgePlacement::TopRight;
        Point m_offset{};
    };
}
