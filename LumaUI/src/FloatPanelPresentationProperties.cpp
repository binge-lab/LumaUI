#include "FloatPanelPresentationProperties.h"
#include <LumaUI/UI/FloatPanel.h>
#include <LumaKit/Text/StringUtil.h>
#include <wchar.h>

namespace
{
    bool Equal(const LKT::String& text, const wchar_t* expected)
    {
        return LKT::StringUtil::EqualsIgnoreCase(text, expected);
    }

    bool Boolean(const LKT::String& text, bool& value)
    {
        if (Equal(text, L"True") || text == L"1")
        {
            value = true;
            return true;
        }
        if (Equal(text, L"False") || text == L"0")
        {
            value = false;
            return true;
        }
        return false;
    }
}

namespace LUI
{
    bool SetFloatPanelPresentationProperty(FloatPanel& panel, const LKT::String& property, const LKT::String& value)
    {
        bool boolean = false;
        int integer = 0;
        if (Equal(property, L"AnchorTarget"))
        {
            panel.SetAnchorTargetName(value);
            return true;
        }
        if (Equal(property, L"Description"))
        {
            panel.SetDescription(value);
            return true;
        }
        if (Equal(property, L"Content"))
        {
            panel.SetDescription(value);
            return true;
        }
        if (Equal(property, L"OkText"))
        {
            panel.SetOkText(value);
            return true;
        }
        if (Equal(property, L"CancelText"))
        {
            panel.SetCancelText(value);
            return true;
        }
        if (Equal(property, L"Icon"))
        {
            panel.SetIcon(value);
            return true;
        }
        if (Equal(property, L"IconColor"))
        {
            Color color{};
            if (!Color::TryParse(value, color))
            {
                return false;
            }
            panel.SetIconColor(color);
            return true;
        }
        if (Equal(property, L"ActionText"))
        {
            panel.SetActionText(value);
            return true;
        }
        if (Equal(property, L"Arrow") && Boolean(value, boolean))
        {
            panel.SetArrow(boolean);
            return true;
        }
        if (Equal(property, L"AutoAdjustOverflow") && Boolean(value, boolean))
        {
            panel.SetAutoAdjustOverflow(boolean);
            return true;
        }
        if (Equal(property, L"CloseOnOutsideClick") && Boolean(value, boolean))
        {
            panel.SetCloseOnOutsideClick(boolean);
            return true;
        }
        if (Equal(property, L"Disabled") && Boolean(value, boolean))
        {
            panel.SetDisabled(boolean);
            return true;
        }
        if (Equal(property, L"Confirmation") && Boolean(value, boolean))
        {
            panel.SetConfirmation(boolean);
            return true;
        }
        if (Equal(property, L"ShowCancel") && Boolean(value, boolean))
        {
            panel.SetShowCancel(boolean);
            return true;
        }
        if (Equal(property, L"ShowIcon") && Boolean(value, boolean))
        {
            panel.SetShowIcon(boolean);
            return true;
        }
        if (Equal(property, L"OkDanger") && Boolean(value, boolean))
        {
            panel.SetOkDanger(boolean);
            return true;
        }
        if (Equal(property, L"OkDisabled") && Boolean(value, boolean))
        {
            panel.SetOkDisabled(boolean);
            return true;
        }
        if (Equal(property, L"CancelDisabled") && Boolean(value, boolean))
        {
            panel.SetCancelDisabled(boolean);
            return true;
        }
        if (Equal(property, L"Closable") && Boolean(value, boolean))
        {
            panel.SetClosable(boolean);
            return true;
        }
        if (Equal(property, L"Mask") && Boolean(value, boolean))
        {
            panel.SetMask(boolean);
            return true;
        }
        if (Equal(property, L"MaskClosable") && Boolean(value, boolean))
        {
            panel.SetMaskClosable(boolean);
            return true;
        }
        if (Equal(property, L"KeyboardDismiss") && Boolean(value, boolean))
        {
            panel.SetKeyboardDismiss(boolean);
            return true;
        }
        if (Equal(property, L"PauseOnHover") && Boolean(value, boolean))
        {
            panel.SetPauseOnHover(boolean);
            return true;
        }
        if (Equal(property, L"ShowAutoCloseProgress") && Boolean(value, boolean))
        {
            panel.SetShowAutoCloseProgress(boolean);
            return true;
        }
        if (Equal(property, L"AutoCloseDelay") && LKT::StringUtil::TryParseInt(value, integer) && integer >= 0)
        {
            panel.SetAutoCloseDelay(static_cast<unsigned int>(integer));
            return true;
        }
        if (Equal(property, L"TransitionDuration") && LKT::StringUtil::TryParseInt(value, integer) && integer >= 0)
        {
            panel.SetTransitionDuration(static_cast<unsigned int>(integer));
            return true;
        }
        if (Equal(property, L"MaskColor"))
        {
            Color color{};
            if (!Color::TryParse(value, color))
            {
                return false;
            }
            panel.SetMaskColor(color);
            return true;
        }
        if (Equal(property, L"Placement"))
        {
            if (Equal(value, L"Top"))
            {
                panel.SetPlacement(FloatPanelPlacement::Top);
                return true;
            }
            if (Equal(value, L"TopLeft"))
            {
                panel.SetPlacement(FloatPanelPlacement::TopLeft);
                return true;
            }
            if (Equal(value, L"TopRight"))
            {
                panel.SetPlacement(FloatPanelPlacement::TopRight);
                return true;
            }
            if (Equal(value, L"Bottom"))
            {
                panel.SetPlacement(FloatPanelPlacement::Bottom);
                return true;
            }
            if (Equal(value, L"BottomLeft"))
            {
                panel.SetPlacement(FloatPanelPlacement::BottomLeft);
                return true;
            }
            if (Equal(value, L"BottomRight"))
            {
                panel.SetPlacement(FloatPanelPlacement::BottomRight);
                return true;
            }
            if (Equal(value, L"Left"))
            {
                panel.SetPlacement(FloatPanelPlacement::Left);
                return true;
            }
            if (Equal(value, L"LeftTop"))
            {
                panel.SetPlacement(FloatPanelPlacement::LeftTop);
                return true;
            }
            if (Equal(value, L"LeftBottom"))
            {
                panel.SetPlacement(FloatPanelPlacement::LeftBottom);
                return true;
            }
            if (Equal(value, L"Right"))
            {
                panel.SetPlacement(FloatPanelPlacement::Right);
                return true;
            }
            if (Equal(value, L"RightTop"))
            {
                panel.SetPlacement(FloatPanelPlacement::RightTop);
                return true;
            }
            if (Equal(value, L"RightBottom"))
            {
                panel.SetPlacement(FloatPanelPlacement::RightBottom);
                return true;
            }
            return false;
        }
        if (Equal(property, L"Trigger"))
        {
            if (Equal(value, L"Manual"))
            {
                panel.SetTrigger(FloatPanelTrigger::Manual);
                return true;
            }
            if (Equal(value, L"Click"))
            {
                panel.SetTrigger(FloatPanelTrigger::Click);
                return true;
            }
            if (Equal(value, L"Hover"))
            {
                panel.SetTrigger(FloatPanelTrigger::Hover);
                return true;
            }
            if (Equal(value, L"Focus"))
            {
                panel.SetTrigger(FloatPanelTrigger::Focus);
                return true;
            }
            return false;
        }
        if (Equal(property, L"Tone"))
        {
            if (Equal(value, L"Info"))
            {
                panel.SetTone(FloatPanelTone::Info);
                return true;
            }
            if (Equal(value, L"Success"))
            {
                panel.SetTone(FloatPanelTone::Success);
                return true;
            }
            if (Equal(value, L"Warning"))
            {
                panel.SetTone(FloatPanelTone::Warning);
                return true;
            }
            if (Equal(value, L"Error"))
            {
                panel.SetTone(FloatPanelTone::Error);
                return true;
            }
            if (Equal(value, L"Loading"))
            {
                panel.SetTone(FloatPanelTone::Loading);
                return true;
            }
            return false;
        }
        if (Equal(property, L"OkType"))
        {
            if (Equal(value, L"Default"))
            {
                panel.SetOkType(ButtonType::Default);
                return true;
            }
            if (Equal(value, L"Primary"))
            {
                panel.SetOkType(ButtonType::Primary);
                return true;
            }
            if (Equal(value, L"Dashed"))
            {
                panel.SetOkType(ButtonType::Dashed);
                return true;
            }
            if (Equal(value, L"Text"))
            {
                panel.SetOkType(ButtonType::Text);
                return true;
            }
            if (Equal(value, L"Link"))
            {
                panel.SetOkType(ButtonType::Link);
                return true;
            }
            return false;
        }
        return false;
    }

    bool GetFloatPanelPresentationProperty(const FloatPanel& panel, const LKT::String& property, LKT::String& value)
    {
        if (Equal(property, L"Description"))
        {
            value = panel.Description();
            return true;
        }
        if (Equal(property, L"AnchorTarget"))
        {
            value = panel.AnchorTargetName();
            return true;
        }
        if (Equal(property, L"OkText"))
        {
            value = panel.OkText();
            return true;
        }
        if (Equal(property, L"CancelText"))
        {
            value = panel.CancelText();
            return true;
        }
        if (Equal(property, L"IsConfirmPending"))
        {
            value = panel.IsConfirmPending() ? L"True" : L"False";
            return true;
        }
        if (Equal(property, L"Mode"))
        {
            const wchar_t* names[] = {L"Fixed", L"SnapEdges", L"Free", L"Drawer", L"Popover", L"Dialog"};
            value = names[static_cast<unsigned int>(panel.Mode())];
            return true;
        }
        return false;
    }
}
