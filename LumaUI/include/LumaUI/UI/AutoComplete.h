#pragma once

#include <LumaUI/UI/TextBox.h>

namespace LUI
{
    // Compatibility alias control. Auto-complete behavior now lives in TextBox.
    // New XAML should use <TextBox Suggestions="..." />.
    class AutoComplete final : public TextBox
    {
    public:
        AutoComplete()
        {
            SetSuggestionsEnabled(true);
        }

        ~AutoComplete() override = default;
    };
}
