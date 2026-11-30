#pragma once

#include <LumaUI/UI/Button.h>

namespace LUI
{
    class ToggleButton : public Button
    {
    public:
        typedef void (*CheckedChangedHandler)(ToggleButton& sender, bool checked, void* context);
        ToggleButton() = default;
        ~ToggleButton() override = default;

        void SetChecked(bool value);

        bool IsChecked() const noexcept
        {
            return m_checked;
        }

        void SetCheckedChangedHandler(CheckedChangedHandler handler, void* context = nullptr) noexcept
        {
            if (!CheckAccess())
                return;
            m_checkedChanged = handler;
            m_checkedContext = context;
        }

    protected:
        void OnClick() override;
        bool m_checked = false;

    private:
        CheckedChangedHandler m_checkedChanged = nullptr;
        void* m_checkedContext = nullptr;
    };
}
