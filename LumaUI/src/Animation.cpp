#include <LumaUI/Core/Animation.h>
#include <LumaUI/Core/Property.h>
#include <LumaUI/UI/UIElement.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    AnimationManager::~AnimationManager()
    {
        Clear();
    }

    bool AnimationManager::Begin(UIElement* target,
                                 const LKT::String& property,
                                 double from,
                                 double to,
                                 unsigned int durationMs,
                                 EasingMode easing,
                                 bool autoReverse)
    {
        if (!m_owner || !target || target->OwningWindow() != m_owner || !m_owner->CheckAccess())
            return false;
        Stop(target, property);
        DoubleAnimation* animation = new DoubleAnimation();
        animation->target = target;
        animation->property = property;
        animation->from = from;
        animation->to = to;
        animation->durationMs = durationMs < 1 ? 1 : durationMs;
        animation->startTick = ::GetTickCount64();
        animation->easing = easing;
        animation->autoReverse = autoReverse;
        if (!m_animations.Add(animation))
        {
            delete animation;
            return false;
        }
        PropertyEngine::SetDouble(*target, property, from);
        return true;
    }

    bool AnimationManager::BeginTo(
        UIElement* target, const LKT::String& property, double to, unsigned int durationMs, EasingMode easing)
    {
        if (!target)
            return false;
        double from = 0.0;
        if (!PropertyEngine::GetDouble(*target, property, from))
            return false;
        return Begin(target, property, from, to, durationMs, easing, false);
    }

    double AnimationManager::ApplyEasing(double t, EasingMode easing) const noexcept
    {
        t = LKT::Clamp(t, 0.0, 1.0);
        switch (easing)
        {
            case EasingMode::EaseIn:
                return t * t;
            case EasingMode::EaseOut:
                return 1.0 - (1.0 - t) * (1.0 - t);
            case EasingMode::EaseInOut:
                return t < 0.5 ? 2.0 * t * t : 1.0 - ((-2.0 * t + 2.0) * (-2.0 * t + 2.0)) * 0.5;
            default:
                return t;
        }
    }

    void AnimationManager::Tick(ULONGLONG now)
    {
        if (!m_owner || !m_owner->CheckAccess())
            return;
        LKT::usize i = 0;
        while (i < m_animations.Count())
        {
            DoubleAnimation* animation = static_cast<DoubleAnimation*>(m_animations.At(i));
            if (!animation)
            {
                m_animations.RemoveAt(i);
                continue;
            }
            const ULONGLONG elapsed = now >= animation->startTick ? now - animation->startTick : 0;
            const double raw = static_cast<double>(elapsed) / static_cast<double>(animation->durationMs);
            const double t = ApplyEasing(raw, animation->easing);
            const double start = animation->reversing ? animation->to : animation->from;
            const double end = animation->reversing ? animation->from : animation->to;
            PropertyEngine::SetDouble(*animation->target, animation->property, start + (end - start) * t);
            if (raw >= 1.0)
            {
                if (animation->autoReverse && !animation->reversing)
                {
                    animation->reversing = true;
                    animation->startTick = now;
                    ++i;
                }
                else
                {
                    delete animation;
                    m_animations.RemoveAt(i);
                }
            }
            else
                ++i;
        }
    }

    void AnimationManager::Stop(UIElement* target, const LKT::String& property)
    {
        for (LKT::usize i = m_animations.Count(); i > 0; --i)
        {
            const LKT::usize index = i - 1;
            DoubleAnimation* animation = static_cast<DoubleAnimation*>(m_animations.At(index));
            if (animation && animation->target == target && animation->property == property)
            {
                delete animation;
                m_animations.RemoveAt(index);
            }
        }
    }

    void AnimationManager::RemoveForTree(UIElement* root)
    {
        if (!root)
            return;
        for (LKT::usize i = m_animations.Count(); i > 0; --i)
        {
            const LKT::usize index = i - 1;
            DoubleAnimation* animation = static_cast<DoubleAnimation*>(m_animations.At(index));
            if (!animation)
                continue;
            UIElement* current = animation->target;
            bool remove = false;
            while (current)
            {
                if (current == root)
                {
                    remove = true;
                    break;
                }
                current = current->Parent();
            }
            if (remove)
            {
                delete animation;
                m_animations.RemoveAt(index);
            }
        }
    }

    void AnimationManager::Clear()
    {
        for (LKT::usize i = 0; i < m_animations.Count(); ++i)
            delete static_cast<DoubleAnimation*>(m_animations.At(i));
        m_animations.Clear();
    }
}
