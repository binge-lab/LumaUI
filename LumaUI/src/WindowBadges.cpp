#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Badge.h>

namespace LUI
{
    Badge* Window::AddBadge(Badge* badge)
    {
        if (!CheckAccess() || !badge || badge->Parent() || badge->OwningWindow())
            return nullptr;
        if (badge->Target() && badge->Target()->OwningWindow() != this)
            return nullptr;
        if (!m_badges.Add(badge))
            return nullptr;
        badge->AttachToWindow(this);
        if (!badge->TargetName().IsEmpty())
            badge->LinkTarget(FindName(badge->TargetName()));
        Invalidate();
        return badge;
    }

    LKT::usize Window::BadgeCount() const noexcept
    {
        return m_badges.Count();
    }

    Badge* Window::BadgeAt(LKT::usize index) const noexcept
    {
        return index < m_badges.Count() ? static_cast<Badge*>(m_badges.At(index)) : nullptr;
    }

    void Window::ArrangeBadges()
    {
        for (LKT::usize i = 0; i < m_badges.Count(); ++i)
        {
            Badge* badge = BadgeAt(i);
            if (badge && !badge->TargetName().IsEmpty())
                badge->LinkTarget(FindName(badge->TargetName()));
        }
    }

    void Window::ClearBadges() noexcept
    {
        for (LKT::usize i = 0; i < m_badges.Count(); ++i)
        {
            Badge* badge = BadgeAt(i);
            m_badges.SetAt(i, nullptr);
            if (badge)
            {
                badge->AttachToWindow(nullptr);
                delete badge;
            }
        }
        m_badges.Clear();
    }
}
