#include <LumaUI/UI/Panel.h>
#include <LumaUI/Graphics/RenderContext.h>

namespace LUI
{
    Panel::~Panel()
    {
        for (LKT::usize i = 0; i < m_children.Count(); ++i)
            delete static_cast<UIElement*>(m_children.At(i));
        m_children.Clear();
        delete m_backBrush;
        m_backBrush = nullptr;
    }

    UIElement* Panel::AddChild(UIElement* child)
    {
        if (!child)
            return nullptr;
        if (!CheckAccess())
        {
            delete child;
            return nullptr;
        }
        child->SetParent(this);
        if (OwningWindow())
            child->AttachToWindow(OwningWindow());
        if (!m_children.Add(child))
        {
            delete child;
            return nullptr;
        }
        return child;
    }

    bool Panel::RemoveChildAt(LKT::usize index, bool deleteChild)
    {
        if (!CheckAccess() || index >= m_children.Count())
            return false;
        UIElement* child = static_cast<UIElement*>(m_children.At(index));
        if (!m_children.RemoveAt(index))
            return false;
        if (child)
        {
            child->SetParent(nullptr);
            child->AttachToWindow(nullptr);
            if (deleteChild)
                delete child;
        }
        InvalidateLayout();
        InvalidateVisual();
        return true;
    }

    UIElement* Panel::ChildAt(LKT::usize index) const noexcept
    {
        return static_cast<UIElement*>(m_children.At(index));
    }

    void Panel::SetBackColor(const Color& color)
    {
        if (!CheckAccess())
            return;
        m_backColor = color;
        SetBackBrush(new SolidColorBrush(color));
    }

    void Panel::SetBackBrush(Brush* brush)
    {
        if (!CheckAccess())
        {
            delete brush;
            return;
        }
        if (m_backBrush != brush)
        {
            delete m_backBrush;
            m_backBrush = brush;
        }
        InvalidateVisual();
    }

    UIElement* Panel::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point))
            return nullptr;

        for (LKT::usize i = m_children.Count(); i > 0; --i)
        {
            UIElement* child = static_cast<UIElement*>(m_children.At(i - 1));
            if (child)
            {
                if (UIElement* hit = child->HitTest(point))
                    return hit;
            }
        }
        return this;
    }

    UIElement* Panel::FindName(const LKT::String& name)
    {
        if (UIElement* own = FrameworkElement::FindName(name))
            return own;
        for (LKT::usize i = 0; i < m_children.Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(m_children.At(i));
            if (child)
            {
                if (UIElement* found = child->FindName(name))
                    return found;
            }
        }
        return nullptr;
    }

    void Panel::CollectFocusable(LKT::PointerArray& elements)
    {
        FrameworkElement::CollectFocusable(elements);
        for (LKT::usize i = 0; i < m_children.Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(m_children.At(i));
            if (child)
                child->CollectFocusable(elements);
        }
    }

    bool Panel::ProcessAccessKey(wchar_t key)
    {
        if (FrameworkElement::ProcessAccessKey(key))
            return true;
        for (LKT::usize i = 0; i < m_children.Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(m_children.At(i));
            if (child && child->ProcessAccessKey(key))
                return true;
        }
        return false;
    }

    void Panel::AttachToWindow(Window* window)
    {
        FrameworkElement::AttachToWindow(window);
        for (LKT::usize i = 0; i < m_children.Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(m_children.At(i));
            if (child)
                child->AttachToWindow(window);
        }
    }

    bool Panel::ProvidesOpaqueCoverage(Rect& coverage) const noexcept
    {
        if (Opacity() < 0.999f || !m_backBrush || !ClipToBounds() || !ClipPath().IsEmpty())
            return false;
        if (ClipCornerRadius() > 0.01f)
            return false;
        bool opaque = false;
        if (const SolidColorBrush* solid = dynamic_cast<const SolidColorBrush*>(m_backBrush))
            opaque = solid->GetColor().a >= 0.999f;
        else if (const LinearGradientBrush* gradient = dynamic_cast<const LinearGradientBrush*>(m_backBrush))
            opaque = gradient->StartColor().a >= 0.999f && gradient->EndColor().a >= 0.999f;
        if (!opaque || Bounds().width <= 0.0f || Bounds().height <= 0.0f)
            return false;
        coverage = Bounds();
        return true;
    }

    bool Panel::ChildFullyOccludedByLaterSibling(LKT::usize index) const noexcept
    {
        if (index >= m_children.Count())
            return false;
        const UIElement* child = static_cast<const UIElement*>(m_children.At(index));
        if (!child)
            return false;
        const Rect target = child->AdornedBounds();
        if (target.width <= 0.0f || target.height <= 0.0f)
            return true;
        for (LKT::usize i = index + 1; i < m_children.Count(); ++i)
        {
            const UIElement* later = static_cast<const UIElement*>(m_children.At(i));
            if (!later)
                continue;
            Rect cover{};
            if (!later->ProvidesOpaqueCoverage(cover))
                continue;
            if (cover.x <= target.x && cover.y <= target.y && cover.x + cover.width >= target.x + target.width &&
                cover.y + cover.height >= target.y + target.height)
                return true;
        }
        return false;
    }

    void Panel::OnRender(RenderContext& context)
    {
        if (m_backBrush)
        {
            const float radius = ClipToBounds() ? ClipCornerRadius() : 0.0f;
            if (radius > 0.01f)
                context.FillRoundedRectangle(Bounds(), radius, *m_backBrush);
            else
                context.FillRectangle(Bounds(), *m_backBrush);
        }
        for (LKT::usize i = 0; i < m_children.Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(m_children.At(i));
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(context);
        }
    }
}
