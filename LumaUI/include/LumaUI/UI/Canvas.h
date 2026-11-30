#pragma once

#include <LumaUI/UI/Panel.h>

namespace LUI
{
    class Canvas final : public Panel
    {
    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
    };
}
