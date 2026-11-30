#pragma once

#include <LumaUI/UI/FrameworkElement.h>
#include <LumaUI/Graphics/Brush.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    class Panel : public FrameworkElement
    {
    public:
        ~Panel() override;

        // Takes ownership of child.
        UIElement* AddChild(UIElement* child);
        // Removes and optionally deletes a child. Returns false when index is out of range.
        bool RemoveChildAt(LKT::usize index, bool deleteChild = true);

        LKT::usize ChildCount() const noexcept
        {
            return m_children.Count();
        }

        UIElement* ChildAt(LKT::usize index) const noexcept;

        void SetBackColor(const Color& color) override;
        void SetBackBrush(Brush* brush) override; // takes ownership

        const Brush* BackBrush() const noexcept override
        {
            return m_backBrush;
        }

        Color BackColor() const noexcept override
        {
            return m_backColor;
        }

        bool ProvidesOpaqueCoverage(Rect& coverage) const noexcept override;

        // v1.17.2 compatibility aliases. New API/XAML uses Back/BackColor.
        void SetBackground(const Color& color)
        {
            SetBackColor(color);
        }

        void SetBackgroundBrush(Brush* brush)
        {
            SetBackBrush(brush);
        }

        const Brush* BackgroundBrush() const noexcept
        {
            return BackBrush();
        }

        UIElement* HitTest(Point point) override;
        UIElement* FindName(const LKT::String& name) override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        bool ProcessAccessKey(wchar_t key) override;
        void AttachToWindow(Window* window) override;

        LKT::usize AutomationChildCount() const noexcept override
        {
            return m_children.Count();
        }

        UIElement* AutomationChildAt(LKT::usize index) const noexcept override
        {
            return ChildAt(index);
        }

    protected:
        void OnRender(RenderContext& context) override;

        LKT::PointerArray& Children() noexcept
        {
            return m_children;
        }

        const LKT::PointerArray& Children() const noexcept
        {
            return m_children;
        }

        bool ChildFullyOccludedByLaterSibling(LKT::usize index) const noexcept;

    private:
        LKT::PointerArray m_children;
        Brush* m_backBrush = nullptr;
        Color m_backColor = Color::Transparent();
    };
}
