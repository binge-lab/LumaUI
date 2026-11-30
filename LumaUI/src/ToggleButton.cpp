#include <LumaUI/UI/ToggleButton.h>

namespace LUI
{
    void ToggleButton::SetChecked(bool value)
    {
        if (!CheckAccess())
            return;
        if (m_checked == value)
            return;
        m_checked = value;
        NotifyPropertyChanged(L"IsChecked");
        InvalidateVisual();
        if (m_checkedChanged)
            m_checkedChanged(*this, m_checked, m_checkedContext);
    }

    void ToggleButton::OnClick()
    {
        SetChecked(!m_checked);
        Button::OnClick();
    }
}
