#pragma once

#include <LumaUI/UI/ToggleButton.h>

namespace LUI
{
    enum class CheckState
    {
        Unchecked = 0,
        Checked = 1,
        Indeterminate = 2
    };

    class CheckBox final : public ToggleButton
    {
    public:
        typedef void (*StateChangedHandler)(CheckBox& sender, CheckState state, void* context);

        CheckBox();
        ~CheckBox() override = default;

        void SetState(CheckState value);

        CheckState State() const noexcept
        {
            return m_indeterminate ? CheckState::Indeterminate
                                   : (IsChecked() ? CheckState::Checked : CheckState::Unchecked);
        }

        void SetIndeterminate(bool value);

        bool IsIndeterminate() const noexcept
        {
            return m_indeterminate;
        }

        void SetThreeState(bool value) noexcept
        {
            if (CheckAccess())
                m_threeState = value;
        }

        bool IsThreeState() const noexcept
        {
            return m_threeState;
        }

        void SetStateChangedHandler(StateChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_stateChanged = handler;
                m_stateContext = context;
            }
        }

        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        void OnClick() override;
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;
        void OnRenderBorder(RenderContext& context) override;
        void ResolveAppearanceState(ControlAppearanceState& state) const noexcept override;

        bool UsesFocusBorder() const noexcept override
        {
            return true;
        }

    private:
        void RaiseStateChanged();
        bool m_indeterminate = false;
        bool m_threeState = false;
        StateChangedHandler m_stateChanged = nullptr;
        void* m_stateContext = nullptr;
    };
}
