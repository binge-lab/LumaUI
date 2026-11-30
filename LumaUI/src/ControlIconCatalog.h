#pragma once

#include <LumaUI/UI/Icon.h>

namespace LUI
{
    namespace Detail
    {
        // Stable, read-only definitions. Existing Icon registry indices stay unchanged.
        LKT::usize ControlIconCount() noexcept;
        const IconDefinition* ControlIconAt(LKT::usize index) noexcept;
        const IconDefinition* FindControlIcon(const LKT::String& name) noexcept;
    }
}
