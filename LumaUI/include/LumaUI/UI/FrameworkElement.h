#pragma once

#include <LumaUI/UI/UIElement.h>

namespace LUI
{
    // Semantic extension point for future alignment, style and property metadata behavior.
    class FrameworkElement : public UIElement
    {
    public:
        ~FrameworkElement() override = default;
    };
}
