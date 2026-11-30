#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>
#include <Windows.h>

namespace LUI
{
    class UIElement;
    class Window;

    enum class EasingMode
    {
        Linear,
        EaseIn,
        EaseOut,
        EaseInOut
    };

    struct DoubleAnimation
    {
        UIElement* target = nullptr;
        LKT::String property;
        double from = 0.0;
        double to = 0.0;
        unsigned int durationMs = 250;
        ULONGLONG startTick = 0;
        EasingMode easing = EasingMode::EaseInOut;
        bool autoReverse = false;
        bool reversing = false;
    };

    class AnimationManager final
    {
    public:
        AnimationManager() = default;
        ~AnimationManager();

        void SetOwner(Window* owner) noexcept
        {
            m_owner = owner;
        }

        bool Begin(UIElement* target,
                   const LKT::String& property,
                   double from,
                   double to,
                   unsigned int durationMs,
                   EasingMode easing = EasingMode::EaseInOut,
                   bool autoReverse = false);
        bool BeginTo(UIElement* target,
                     const LKT::String& property,
                     double to,
                     unsigned int durationMs,
                     EasingMode easing = EasingMode::EaseInOut);
        void Tick(ULONGLONG now);
        void Stop(UIElement* target, const LKT::String& property);
        void Clear();
        void RemoveForTree(UIElement* root);

        bool HasAnimations() const noexcept
        {
            return !m_animations.IsEmpty();
        }

    private:
        double ApplyEasing(double t, EasingMode easing) const noexcept;
        Window* m_owner = nullptr;
        LKT::PointerArray m_animations;
    };
}
