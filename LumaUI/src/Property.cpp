#include "FloatPanelPresentationProperties.h"
#include <LumaUI/Core/Property.h>
#include <LumaUI/Core/Resources.h>
#include <LumaUI/UI/UIElement.h>
#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/UI/ImageControl.h>
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/Badge.h>
#include "ComponentExtensionProperties.h"
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/CodeEditor.h>
#include <LumaUI/UI/ToggleButton.h>
#include <LumaUI/UI/CheckBox.h>
#include <LumaUI/UI/ItemsControl.h>
#include <LumaUI/UI/Selector.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/ComboBox.h>
#include <LumaUI/UI/AutoComplete.h>
#include <LumaUI/UI/ColorPicker.h>
#include <LumaUI/UI/DatePicker.h>
#include <LumaUI/UI/TreeView.h>
#include <LumaUI/UI/DataGrid.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaUI/UI/Navigation.h>
#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/WrapPanel.h>
#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/UI/Grid.h>
#include <LumaUI/UI/Canvas.h>
#include <LumaUI/UI/Border.h>
#include <LumaUI/UI/SplitterPanel.h>
#include <LumaUI/UI/Splitter.h>
#include <LumaUI/UI/Separator.h>
#include <LumaUI/UI/RadioButton.h>
#include <LumaUI/UI/RadioGroup.h>
#include <LumaUI/UI/ToggleSwitch.h>
#include <LumaUI/UI/Slider.h>
#include <LumaUI/UI/ProgressBar.h>
#include <LumaUI/UI/GroupBox.h>
#include <LumaUI/UI/TabItem.h>
#include <LumaUI/UI/TabControl.h>
#include <LumaUI/UI/Breadcrumb.h>
#include <LumaUI/UI/Map.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaKit/Core/Utility.h>
#include <wchar.h>
#include <stdlib.h>

namespace
{
    struct CursorName
    {
        const wchar_t* name;
        LUI::CursorKind value;
    };

    const CursorName CursorNames[] = {{L"Auto", LUI::CursorKind::Auto},
                                      {L"Arrow", LUI::CursorKind::Arrow},
                                      {L"Hand", LUI::CursorKind::Hand},
                                      {L"IBeam", LUI::CursorKind::IBeam},
                                      {L"SizeWE", LUI::CursorKind::SizeWE},
                                      {L"SizeNS", LUI::CursorKind::SizeNS},
                                      {L"SizeNWSE", LUI::CursorKind::SizeNWSE},
                                      {L"SizeNESW", LUI::CursorKind::SizeNESW},
                                      {L"SizeAll", LUI::CursorKind::SizeAll},
                                      {L"Cross", LUI::CursorKind::Cross},
                                      {L"Wait", LUI::CursorKind::Wait},
                                      {L"No", LUI::CursorKind::No}};

    LKT::String ColorString(const LUI::Color& color)
    {
        wchar_t buffer[16]{};
        swprintf_s(buffer,
                   16,
                   L"#%02X%02X%02X%02X",
                   static_cast<unsigned int>(LKT::Clamp(color.a, 0.0f, 1.0f) * 255.0f + 0.5f),
                   static_cast<unsigned int>(LKT::Clamp(color.r, 0.0f, 1.0f) * 255.0f + 0.5f),
                   static_cast<unsigned int>(LKT::Clamp(color.g, 0.0f, 1.0f) * 255.0f + 0.5f),
                   static_cast<unsigned int>(LKT::Clamp(color.b, 0.0f, 1.0f) * 255.0f + 0.5f));
        return LKT::String(buffer);
    }

    bool ParseBool(const LKT::String& text, bool& value)
    {
        if (LKT::StringUtil::EqualsIgnoreCase(text, L"True") || text == L"1" ||
            LKT::StringUtil::EqualsIgnoreCase(text, L"Yes"))
        {
            value = true;
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(text, L"False") || text == L"0" ||
            LKT::StringUtil::EqualsIgnoreCase(text, L"No"))
        {
            value = false;
            return true;
        }
        return false;
    }

    bool ParseStrokeStyle(const LKT::String& text, LUI::StrokeStyle& value)
    {
        if (LKT::StringUtil::EqualsIgnoreCase(text, L"Dash") || LKT::StringUtil::EqualsIgnoreCase(text, L"Dashed"))
            value = LUI::StrokeStyle::Dash;
        else if (LKT::StringUtil::EqualsIgnoreCase(text, L"Dot") || LKT::StringUtil::EqualsIgnoreCase(text, L"Dotted"))
            value = LUI::StrokeStyle::Dot;
        else if (LKT::StringUtil::EqualsIgnoreCase(text, L"DashDot"))
            value = LUI::StrokeStyle::DashDot;
        else if (LKT::StringUtil::EqualsIgnoreCase(text, L"DashDotDot"))
            value = LUI::StrokeStyle::DashDotDot;
        else if (LKT::StringUtil::EqualsIgnoreCase(text, L"Solid"))
            value = LUI::StrokeStyle::Solid;
        else
            return false;
        return true;
    }

    bool ParseDouble(const LKT::String& text, double& value)
    {
        const LKT::String input = LKT::StringUtil::Trim(text);
        if (input.IsEmpty())
            return false;
        wchar_t* end = nullptr;
        const double parsed = wcstod(input.CStr(), &end);
        if (!end || end == input.CStr() || *end != 0)
            return false;
        value = parsed;
        return true;
    }

    bool ParseThickness(const LKT::String& text, LUI::Thickness& value)
    {
        const LKT::StringArray parts = LKT::StringUtil::Split(text, L',');
        float values[4]{};
        if (parts.Count() == 1)
        {
            if (!LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[0]), values[0]))
                return false;
            value = LUI::Thickness(values[0]);
            return true;
        }
        if (parts.Count() == 2)
        {
            if (!LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[0]), values[0]) ||
                !LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[1]), values[1]))
                return false;
            value = LUI::Thickness(values[0], values[1], values[0], values[1]);
            return true;
        }
        if (parts.Count() == 4)
        {
            for (LKT::usize i = 0; i < 4; ++i)
                if (!LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[i]), values[i]))
                    return false;
            value = LUI::Thickness(values[0], values[1], values[2], values[3]);
            return true;
        }
        return false;
    }

    LKT::String Number(double value)
    {
        wchar_t buffer[64]{};
        swprintf(buffer, 64, L"%.8g", value);
        return LKT::String(buffer);
    }

    LKT::String Integer(int value)
    {
        wchar_t buffer[32]{};
        swprintf(buffer, 32, L"%d", value);
        return LKT::String(buffer);
    }

    bool StartsWithText(const LKT::String& value, const wchar_t* prefix)
    {
        if (!prefix)
            return false;
        const LKT::usize length = static_cast<LKT::usize>(wcslen(prefix));
        return value.Length() >= length && wcsncmp(value.CStr(), prefix, length) == 0;
    }

    LKT::String Resolve(const LKT::String& input, const LUI::ResourceDictionary* resources)
    {
        if (!resources)
            return input;
        LKT::String resolved;
        return resources->ResolveValue(input, resolved) ? resolved : input;
    }
}

namespace LUI
{
    bool PropertyEngine::Set(UIElement& element,
                             const LKT::String& property,
                             const LKT::String& rawValue,
                             const ResourceDictionary* resources)
    {
        const LKT::String value = Resolve(rawValue, resources);
        if (SetComponentExtensionProperty(element, property, value))
            return true;
        float number = 0.0f;
        double decimal = 0.0;
        int integer = 0;
        bool boolean = false;

        if (WrapPanel* wrap = dynamic_cast<WrapPanel*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Orientation"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Horizontal"))
                {
                    wrap->SetOrientation(Orientation::Horizontal);
                }
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Vertical"))
                {
                    wrap->SetOrientation(Orientation::Vertical);
                }
                else
                {
                    return false;
                }
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemWidth") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Auto"))
                {
                    number = -1.0f;
                }
                else if (!LKT::StringUtil::TryParseFloat(value, number))
                {
                    return false;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemWidth"))
                {
                    wrap->SetItemWidth(number);
                }
                else
                {
                    wrap->SetItemHeight(number);
                }
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalSpacing"))
            {
                if (!LKT::StringUtil::TryParseFloat(value, number))
                {
                    return false;
                }
                wrap->SetHorizontalSpacing(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalSpacing"))
            {
                if (!LKT::StringUtil::TryParseFloat(value, number))
                {
                    return false;
                }
                wrap->SetVerticalSpacing(number);
                return true;
            }
        }

        if (Navigation* nav = dynamic_cast<Navigation*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Width") && LKT::StringUtil::TryParseFloat(value, number))
            {
                nav->SetWidth(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Mode"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Horizontal"))
                    nav->SetMode(NavigationMode::Horizontal);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Inline"))
                    nav->SetMode(NavigationMode::Inline);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Vertical"))
                    nav->SetMode(NavigationMode::Vertical);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Theme"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Light"))
                    nav->SetTheme(NavigationTheme::Light);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Dark"))
                    nav->SetTheme(NavigationTheme::Dark);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Inherit"))
                    nav->SetTheme(NavigationTheme::Inherit);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TriggerSubMenuAction"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Click"))
                    nav->SetTriggerSubMenuAction(NavigationSubMenuTrigger::Click);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Hover"))
                    nav->SetTriggerSubMenuAction(NavigationSubMenuTrigger::Hover);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedKey"))
                return nav->SetSelectedKey(value);
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedKeys") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"OpenKeys"))
            {
                LKT::StringArray keys;
                const LKT::StringArray parts = LKT::StringUtil::Split(value, L'|');
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    const LKT::String key = LKT::StringUtil::Trim(parts[i]);
                    if (!key.IsEmpty())
                        keys.Add(key);
                }
                return LKT::StringUtil::EqualsIgnoreCase(property, L"OpenKeys") ? nav->SetOpenKeys(keys)
                                                                                : nav->SetSelectedKeys(keys);
            }
            if (ParseBool(value, boolean))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"Collapsed") ||
                    LKT::StringUtil::EqualsIgnoreCase(property, L"InlineCollapsed"))
                {
                    nav->SetCollapsed(boolean);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"Accordion"))
                {
                    nav->SetAccordion(boolean);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"Multiple"))
                {
                    nav->SetMultiple(boolean);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"Selectable"))
                {
                    nav->SetSelectable(boolean);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled"))
                {
                    nav->SetEnabled(boolean);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"CollapsedToolTips"))
                {
                    nav->SetCollapsedToolTips(boolean);
                    return true;
                }
            }
            if (LKT::StringUtil::TryParseFloat(value, number))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight"))
                {
                    nav->SetItemHeight(number);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"InlineIndent"))
                {
                    nav->SetInlineIndent(number);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"CollapsedWidth"))
                {
                    nav->SetCollapsedWidth(number);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
                {
                    nav->SetFontSize(number);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"IconSize"))
                {
                    nav->SetIconSize(number);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemCornerRadius"))
                {
                    nav->SetItemCornerRadius(number);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemMargin"))
                {
                    nav->SetItemMargin(number);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalOffset"))
                {
                    nav->SetVerticalOffset(number);
                    return true;
                }
            }
            if (LKT::StringUtil::TryParseInt(value, integer))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"SubMenuOpenDelay"))
                {
                    nav->SetSubMenuOpenDelay(integer < 0 ? 0u : static_cast<unsigned int>(integer));
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"SubMenuCloseDelay"))
                {
                    nav->SetSubMenuCloseDelay(integer < 0 ? 0u : static_cast<unsigned int>(integer));
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"OverflowIcon"))
            {
                nav->SetOverflowIcon(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ExpandIcon"))
            {
                nav->SetExpandIcon(value);
                return true;
            }
            Color color{};
            if (Color::TryParse(value, color))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedBackColor"))
                {
                    nav->SetSelectedBackColor(color);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedTextColor"))
                {
                    nav->SetSelectedTextColor(color);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverTextColor"))
                {
                    nav->SetHoverTextColor(color);
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"PressedTextColor"))
                {
                    nav->SetPressedTextColor(color);
                    return true;
                }
            }
        }

        if (LKT::StringUtil::EqualsIgnoreCase(property, L"CaptionHitTest"))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"Auto"))
                element.SetCaptionHitTest(CaptionHitTest::Auto);
            else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Drag"))
                element.SetCaptionHitTest(CaptionHitTest::Drag);
            else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Client"))
                element.SetCaptionHitTest(CaptionHitTest::Client);
            else
                return false;
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Cursor"))
        {
            for (unsigned int i = 0; i < sizeof(CursorNames) / sizeof(CursorNames[0]); ++i)
                if (LKT::StringUtil::EqualsIgnoreCase(value, CursorNames[i].name))
                {
                    element.SetCursor(CursorNames[i].value);
                    return true;
                }
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"I-Beam") ||
                LKT::StringUtil::EqualsIgnoreCase(value, L"Text"))
            {
                element.SetCursor(CursorKind::IBeam);
                return true;
            }
            return false;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverTextColor") ||
            LKT::StringUtil::EqualsIgnoreCase(property, L"PressedTextColor"))
        {
            Color color{};
            if (!Color::TryParse(value, color))
                return false;
            const bool pressed = LKT::StringUtil::EqualsIgnoreCase(property, L"PressedTextColor");
            if (TabControl* tabs = dynamic_cast<TabControl*>(&element))
            {
                if (pressed)
                    tabs->SetPressedTextColor(color);
                else
                    tabs->SetHoverTextColor(color);
                return true;
            }
            if (TabItem* item = dynamic_cast<TabItem*>(&element))
            {
                if (pressed)
                    item->SetPressedTextColor(color);
                else
                    item->SetHoverTextColor(color);
                return true;
            }
            return false;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Name"))
        {
            element.SetName(value);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ToolTip"))
        {
            element.SetToolTip(value);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ToolTipDelay") &&
            LKT::StringUtil::TryParseInt(value, integer))
        {
            element.SetToolTipDelay(integer < 0 ? 0u : static_cast<unsigned int>(integer));
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Width") && LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetWidth(number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Height") && LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetHeight(number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Opacity") && LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetOpacity(number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalAlignment"))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"Left"))
                element.SetHorizontalAlignment(HorizontalAlignment::Left);
            else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Center"))
                element.SetHorizontalAlignment(HorizontalAlignment::Center);
            else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Right"))
                element.SetHorizontalAlignment(HorizontalAlignment::Right);
            else
                element.SetHorizontalAlignment(HorizontalAlignment::Stretch);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalAlignment"))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"Top"))
                element.SetVerticalAlignment(VerticalAlignment::Top);
            else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Center"))
                element.SetVerticalAlignment(VerticalAlignment::Center);
            else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Bottom"))
                element.SetVerticalAlignment(VerticalAlignment::Bottom);
            else
                element.SetVerticalAlignment(VerticalAlignment::Stretch);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipToBounds") && ParseBool(value, boolean))
        {
            element.SetClipToBounds(boolean);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipCornerRadius") &&
            LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetClipCornerRadius(number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPath"))
        {
            element.SetClipPath(value);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxWidth") &&
            LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetClipPathViewBox(number, element.ClipPathViewBoxHeight());
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxHeight") &&
            LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetClipPathViewBox(element.ClipPathViewBoxWidth(), number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Focusable") && ParseBool(value, boolean))
        {
            element.SetFocusable(boolean);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsTabStop") && ParseBool(value, boolean))
        {
            element.SetIsTabStop(boolean);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabIndex") && LKT::StringUtil::TryParseInt(value, integer))
        {
            element.SetTabIndex(integer);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Back") ||
            LKT::StringUtil::EqualsIgnoreCase(property, L"Background"))
        {
            Brush* brush = Brush::Parse(value);
            if (brush)
            {
                element.SetBackBrush(brush);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"BackColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetBackColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverBackColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetHoverBackColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"PressedBackColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetPressedBackColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"FocusBackColor") ||
            LKT::StringUtil::EqualsIgnoreCase(property, L"FoucesBackColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetFocusBackColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"DisabledBackColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetDisabledBackColor(color);
                return true;
            }
        }
        if ((LKT::StringUtil::EqualsIgnoreCase(property, L"BorderEnabled") ||
             LKT::StringUtil::EqualsIgnoreCase(property, L"ChromeBorderEnabled")) &&
            ParseBool(value, boolean))
        {
            element.SetBorderEnabled(boolean);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetBorderColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverBorderColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetHoverBorderColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"PressedBorderColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetPressedBorderColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"DisabledBorderColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetDisabledBorderColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderThickness") &&
            LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetBorderThickness(number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderStyle"))
        {
            StrokeStyle style{};
            if (ParseStrokeStyle(value, style))
            {
                element.SetBorderStyle(style);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"CornerRadius") &&
            LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetCornerRadius(number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"FocusBorderColor"))
        {
            Color color{};
            if (Color::TryParse(value, color))
            {
                element.SetFocusBorderColor(color);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"FocusBorderThickness") &&
            LKT::StringUtil::TryParseFloat(value, number))
        {
            element.SetFocusBorderThickness(number);
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"FocusBorderStyle"))
        {
            StrokeStyle style{};
            if (ParseStrokeStyle(value, style))
            {
                element.SetFocusBorderStyle(style);
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Margin"))
        {
            Thickness thickness{};
            if (ParseThickness(value, thickness))
            {
                element.SetMargin(thickness);
                return true;
            }
        }

        if (ImageControl* image = dynamic_cast<ImageControl*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Source"))
            {
                image->SetSource(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Stretch"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"None"))
                    image->SetStretch(ImageStretch::None);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Fill"))
                    image->SetStretch(ImageStretch::Fill);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"UniformToFill"))
                    image->SetStretch(ImageStretch::UniformToFill);
                else
                    image->SetStretch(ImageStretch::Uniform);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ImageOpacity") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                image->SetImageOpacity(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ImageHorizontalAlignment"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Left"))
                    image->SetImageAlignmentX(ImageAlignmentX::Left);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Right"))
                    image->SetImageAlignmentX(ImageAlignmentX::Right);
                else
                    image->SetImageAlignmentX(ImageAlignmentX::Center);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ImageVerticalAlignment"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Top"))
                    image->SetImageAlignmentY(ImageAlignmentY::Top);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Bottom"))
                    image->SetImageAlignmentY(ImageAlignmentY::Bottom);
                else
                    image->SetImageAlignmentY(ImageAlignmentY::Center);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Interpolation"))
            {
                image->SetInterpolation(LKT::StringUtil::EqualsIgnoreCase(value, L"NearestNeighbor")
                                            ? ImageInterpolation::NearestNeighbor
                                            : ImageInterpolation::Linear);
                return true;
            }
        }

        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Padding"))
        {
            Thickness padding{};
            if (ParseThickness(value, padding))
            {
                if (FloatPanel* floating = dynamic_cast<FloatPanel*>(&element))
                {
                    floating->SetPadding(padding);
                    return true;
                }
                if (WrapPanel* wrap = dynamic_cast<WrapPanel*>(&element))
                {
                    wrap->SetPadding(padding);
                    return true;
                }
                if (StackPanel* stack = dynamic_cast<StackPanel*>(&element))
                {
                    stack->SetPadding(padding);
                    return true;
                }
                if (Grid* grid = dynamic_cast<Grid*>(&element))
                {
                    grid->SetPadding(padding);
                    return true;
                }
            }
        }
        if (ScrollViewer* scroll = dynamic_cast<ScrollViewer*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalScrollEnabled"))
            {
                if (!ParseBool(value, boolean))
                    return false;
                scroll->SetHorizontalScrollEnabled(boolean);
                return true;
            }
        }

        if (TextBlock* text = dynamic_cast<TextBlock*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Title"))
            {
                text->SetText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                text->SetFontSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DescriptionFontSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                text->SetDescriptionFontSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Foreground"))
            {
                Color color{};
                if (Color::TryParse(value, color))
                {
                    text->SetForeground(color);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Padding"))
            {
                Thickness t{};
                if (ParseThickness(value, t))
                {
                    text->SetPadding(t);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Mode"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Alert"))
                    text->SetMode(TextBlockMode::Alert);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Text") ||
                         LKT::StringUtil::EqualsIgnoreCase(value, L"Plain"))
                    text->SetMode(TextBlockMode::Text);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AlertType") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Type"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Info"))
                    text->SetAlertType(AlertType::Info);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Success"))
                    text->SetAlertType(AlertType::Success);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Warning"))
                    text->SetAlertType(AlertType::Warning);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Error"))
                    text->SetAlertType(AlertType::Error);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Variant"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Outlined"))
                    text->SetAlertVariant(AlertVariant::Outlined);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Filled"))
                    text->SetAlertVariant(AlertVariant::Filled);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Description"))
            {
                text->SetDescription(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Icon") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"AlertIcon"))
            {
                text->SetAlertIcon(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CloseText"))
            {
                text->SetCloseText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CloseIcon"))
            {
                text->SetCloseIcon(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ActionText"))
            {
                text->SetActionText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CloseDuration") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                text->SetCloseDuration(integer < 0 ? 0u : static_cast<unsigned int>(integer));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowIcon") && ParseBool(value, boolean))
            {
                text->SetShowIcon(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Banner") && ParseBool(value, boolean))
            {
                text->SetBanner(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Closable") && ParseBool(value, boolean))
            {
                text->SetClosable(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CloseDisabled") && ParseBool(value, boolean))
            {
                text->SetCloseDisabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ActionDisabled") && ParseBool(value, boolean))
            {
                text->SetActionDisabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled") && ParseBool(value, boolean))
            {
                text->SetEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TextWrapping") && ParseBool(value, boolean))
            {
                text->SetTextWrapping(boolean);
                return true;
            }
        }

        if (ScrollViewer* scroll = dynamic_cast<ScrollViewer*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalOffset") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                scroll->SetVerticalOffset(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalOffset") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                scroll->SetHorizontalOffset(number);
                return true;
            }
        }

        if (Control* control = dynamic_cast<Control*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Foreground"))
            {
                Color color{};
                if (Color::TryParse(value, color))
                {
                    control->SetForeground(color);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Padding"))
            {
                Thickness thickness{};
                if (ParseThickness(value, thickness))
                {
                    control->SetPadding(thickness);
                    return true;
                }
            }
        }

        if (CodeEditor* code = dynamic_cast<CodeEditor*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Language") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"CodeLanguage"))
            {
                CodeLanguage language{};
                if (!CodeDocument::ParseLanguage(value.CStr(), language)) return false;
                code->SetLanguage(language);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text")) return code->SetText(value);
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontFamily")) { code->SetFontFamily(value); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize") && LKT::StringUtil::TryParseFloat(value, number))
            { code->SetFontSize(number); return true; }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"TabSize") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"CodeTabSize")) && LKT::StringUtil::TryParseInt(value, integer))
            {
                if (integer < 1 || integer > 16) return false;
                code->SetTabSize(integer); return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaxLength") && LKT::StringUtil::TryParseInt(value, integer))
            { code->SetMaxLength(integer); return true; }
            if (ParseBool(value, boolean))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsReadOnly")) { code->SetReadOnly(boolean); return true; }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled")) { code->SetEnabled(boolean); return true; }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowLineNumbers")) { code->SetShowLineNumbers(boolean); return true; }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeFolding") || LKT::StringUtil::EqualsIgnoreCase(property, L"FoldingEnabled"))
                { code->SetFoldingEnabled(boolean); return true; }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"SyntaxHighlighting")) { code->SetSyntaxHighlighting(boolean); return true; }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"ContextMenuEnabled")) { code->SetContextMenuEnabled(boolean); return true; }
            }
        }

        if (TextBox* textBox = dynamic_cast<TextBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeLanguage") || LKT::StringUtil::EqualsIgnoreCase(property, L"Language"))
            {
                CodeLanguage language{};
                return CodeDocument::ParseLanguage(value.CStr(), language) && textBox->SetCodeLanguage(language);
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeTabSize") && LKT::StringUtil::TryParseInt(value, integer))
            {
                if (integer < 1 || integer > 16) return false;
                textBox->SetCodeTabSize(integer); return true;
            }
            if (ParseBool(value, boolean))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowLineNumbers")) { textBox->SetShowLineNumbers(boolean); return true; }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeFolding")) { textBox->SetCodeFolding(boolean); return true; }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"SyntaxHighlighting")) { textBox->SetSyntaxHighlighting(boolean); return true; }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputFormat"))
            {
                TextInputFormat format{};
                if (!InputFormatValidator::TryParseFormat(value, format))
                    return false;
                textBox->SetInputFormat(format);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputMask"))
            {
                textBox->SetInputMask(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputEditMode"))
            {
                InputEditMode mode;
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Auto"))
                    mode = InputEditMode::Auto;
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Masked"))
                    mode = InputEditMode::Masked;
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"ValidationOnly"))
                    mode = InputEditMode::ValidationOnly;
                else
                    return false;
                textBox->SetInputEditMode(mode);
                return textBox->EditMode() == mode;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskExample"))
            {
                textBox->SetMaskExample(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskGhostOpacity"))
            {
                float opacity = 0.0f;
                if (!LKT::StringUtil::TryParseFloat(value, opacity))
                    return false;
                textBox->SetMaskGhostOpacity(opacity);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskPromptChar"))
            {
                if (value.Length() != 1)
                    return false;
                textBox->SetMaskPromptChar(value[0]);
                return textBox->MaskPromptChar() == value[0];
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ValidationErrorText"))
            {
                textBox->SetValidationErrorText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Required") && ParseBool(value, boolean))
            {
                textBox->SetRequired(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MinLength") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                textBox->SetMinLength(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ExactLength") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                textBox->SetExactLength(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TrimInput") && ParseBool(value, boolean))
            {
                textBox->SetTrimInput(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AllowIPv6ZoneId") && ParseBool(value, boolean))
            {
                textBox->SetAllowIPv6ZoneId(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FilterInput") && ParseBool(value, boolean))
            {
                textBox->SetFilterInput(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"NormalizeOnCommit") && ParseBool(value, boolean))
            {
                textBox->SetNormalizeOnCommit(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BlockInvalidSubmit") && ParseBool(value, boolean))
            {
                textBox->SetBlockInvalidSubmit(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CharacterCase"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Upper"))
                    textBox->SetCharacterCase(InputCharacterCase::Upper);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Lower"))
                    textBox->SetCharacterCase(InputCharacterCase::Lower);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Preserve"))
                    textBox->SetCharacterCase(InputCharacterCase::Preserve);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ValidationTrigger"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"TextChanged"))
                    textBox->SetValidationTrigger(InputValidationTrigger::TextChanged);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Manual"))
                    textBox->SetValidationTrigger(InputValidationTrigger::Manual);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"LostFocus"))
                    textBox->SetValidationTrigger(InputValidationTrigger::LostFocus);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text"))
            {
                return textBox->TrySetText(value);
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Placeholder"))
            {
                textBox->SetPlaceholder(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Suggestions") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Options"))
            {
                const LKT::StringArray parts = LKT::StringUtil::Split(value, L'|');
                LKT::StringArray cleaned;
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    LKT::String item = LKT::StringUtil::Trim(parts[i]);
                    if (!item.IsEmpty())
                        cleaned.Add(item);
                }
                textBox->SetSuggestions(cleaned);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"SuggestionRows") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"MaxVisibleRows")) &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                textBox->SetSuggestionMaxVisibleRows(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SuggestionCaseSensitive") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"CaseSensitive"))
            {
                if (ParseBool(value, boolean))
                {
                    textBox->SetSuggestionCaseSensitive(boolean);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Prefix"))
            {
                textBox->SetPrefix(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Suffix"))
            {
                textBox->SetSuffix(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SearchButtonText"))
            {
                textBox->SetSearchButtonText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                textBox->SetFontSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderStyle"))
            {
                StrokeStyle style{};
                if (ParseStrokeStyle(value, style))
                {
                    textBox->SetBorderStyle(style);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AcceptsReturn") && ParseBool(value, boolean))
            {
                textBox->SetAcceptsReturn(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ContextMenuEnabled") && ParseBool(value, boolean))
            {
                textBox->SetContextMenuEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsReadOnly") && ParseBool(value, boolean))
            {
                textBox->SetReadOnly(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled") && ParseBool(value, boolean))
            {
                textBox->SetEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"WordWrap") && ParseBool(value, boolean))
            {
                textBox->SetWordWrap(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AllowClear") && ParseBool(value, boolean))
            {
                textBox->SetAllowClear(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsPassword") && ParseBool(value, boolean))
            {
                textBox->SetPassword(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"PasswordRevealButton") && ParseBool(value, boolean))
            {
                textBox->SetPasswordRevealButton(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"PasswordVisible") && ParseBool(value, boolean))
            {
                textBox->SetPasswordVisible(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowCount") && ParseBool(value, boolean))
            {
                textBox->SetShowCount(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SearchButton") && ParseBool(value, boolean))
            {
                textBox->SetSearchButton(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoSize") && ParseBool(value, boolean))
            {
                textBox->SetAutoSize(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaxLength") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                textBox->SetMaxLength(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoSizeMinRows") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                textBox->SetAutoSizeRows(integer, textBox->AutoSizeMaxRows());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoSizeMaxRows") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                textBox->SetAutoSizeRows(textBox->AutoSizeMinRows(), integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputMode"))
            {
                textBox->SetInputMode(LKT::StringUtil::EqualsIgnoreCase(value, L"Number") ? TextInputMode::Number
                                                                                          : TextInputMode::Text);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsNumber") && ParseBool(value, boolean))
            {
                textBox->SetNumberMode(boolean);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"Minimum") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Min")) &&
                ParseDouble(value, decimal))
            {
                textBox->SetMinimum(decimal);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"Maximum") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Max")) &&
                ParseDouble(value, decimal))
            {
                textBox->SetMaximum(decimal);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Step") && ParseDouble(value, decimal))
            {
                textBox->SetStep(decimal);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Precision") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                textBox->SetPrecision(integer);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"NumberControls") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Controls")) &&
                ParseBool(value, boolean))
            {
                textBox->SetNumberControls(boolean);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"NumberKeyboard") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Keyboard")) &&
                ParseBool(value, boolean))
            {
                textBox->SetNumberKeyboard(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ChangeOnWheel") && ParseBool(value, boolean))
            {
                textBox->SetChangeOnWheel(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClampOnBlur") && ParseBool(value, boolean))
            {
                textBox->SetClampOnBlur(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DecimalSeparator") && !value.IsEmpty())
            {
                textBox->SetDecimalSeparator(value[0]);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"NumberValue") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Value")) &&
                ParseDouble(value, decimal))
            {
                textBox->SetNumberValue(decimal);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputSize") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Size"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Small"))
                    textBox->SetInputSize(InputSize::Small);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Large"))
                    textBox->SetInputSize(InputSize::Large);
                else
                    textBox->SetInputSize(InputSize::Middle);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Variant"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Filled"))
                    textBox->SetVariant(InputVariant::Filled);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Borderless"))
                    textBox->SetVariant(InputVariant::Borderless);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Underlined"))
                    textBox->SetVariant(InputVariant::Underlined);
                else
                    textBox->SetVariant(InputVariant::Outlined);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Status"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Error"))
                    textBox->SetStatus(InputStatus::Error);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Warning"))
                    textBox->SetStatus(InputStatus::Warning);
                else
                    textBox->SetStatus(InputStatus::Normal);
                return true;
            }
        }

        if (Icon* icon = dynamic_cast<Icon*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Icon") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Glyph"))
            {
                icon->SetIcon(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Data") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"SvgPath"))
            {
                icon->SetData(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IconSize") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Size"))
            {
                if (LKT::StringUtil::TryParseFloat(value, number))
                {
                    icon->SetIconSize(number);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Color") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Foreground"))
            {
                Color color{};
                if (Color::TryParse(value, color))
                {
                    icon->SetColor(color);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverColor") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"PressedColor"))
            {
                Color color{};
                if (!Color::TryParse(value, color))
                    return false;
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverColor"))
                    icon->SetHoverColor(color);
                else
                    icon->SetPressedColor(color);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"StrokeWidth") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                icon->SetStrokeWidth(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ViewBoxWidth") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                icon->SetViewBoxWidth(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ViewBoxHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                icon->SetViewBoxHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Filled") && ParseBool(value, boolean))
            {
                icon->SetFilled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Rotation") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                icon->SetRotation(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Spin") && ParseBool(value, boolean))
            {
                icon->SetSpin(boolean);
                return true;
            }
        }

        if (Map* map = dynamic_cast<Map*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MinimumZoom") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                map->SetMinimumZoom(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaximumZoom") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                map->SetMaximumZoom(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrillZoomThreshold") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                map->SetDrillZoomThreshold(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"WheelZoomFactor") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                map->SetWheelZoomFactor(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowLabels") && ParseBool(value, boolean))
            {
                map->SetShowLabels(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowAnchors") && ParseBool(value, boolean))
            {
                map->SetShowAnchors(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowBreadcrumb") && ParseBool(value, boolean))
            {
                map->SetShowBreadcrumb(boolean);
                return true;
            }
        }
        if (Button* button = dynamic_cast<Button*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text"))
            {
                button->SetText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                button->SetFontSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Icon"))
            {
                button->SetIcon(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Type"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Primary"))
                    button->SetType(ButtonType::Primary);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Dashed"))
                    button->SetType(ButtonType::Dashed);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Text"))
                    button->SetType(ButtonType::Text);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Link"))
                    button->SetType(ButtonType::Link);
                else
                    button->SetType(ButtonType::Default);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Variant"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Outlined"))
                    button->SetVariant(ButtonVariant::Outlined);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Dashed"))
                    button->SetVariant(ButtonVariant::Dashed);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Solid"))
                    button->SetVariant(ButtonVariant::Solid);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Filled"))
                    button->SetVariant(ButtonVariant::Filled);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Text"))
                    button->SetVariant(ButtonVariant::Text);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Link"))
                    button->SetVariant(ButtonVariant::Link);
                else
                    button->SetVariant(ButtonVariant::Auto);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Color"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Primary"))
                    button->SetButtonColor(ButtonColor::Primary);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Danger"))
                    button->SetButtonColor(ButtonColor::Danger);
                else
                    button->SetButtonColor(ButtonColor::Default);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Danger") && ParseBool(value, boolean))
            {
                button->SetDanger(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Ghost") && ParseBool(value, boolean))
            {
                button->SetGhost(boolean);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Enabled")) &&
                ParseBool(value, boolean))
            {
                button->SetEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Loading") && ParseBool(value, boolean))
            {
                button->SetLoading(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Block") && ParseBool(value, boolean))
            {
                button->SetBlock(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Shape"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Circle"))
                    button->SetShape(ButtonShape::Circle);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Round"))
                    button->SetShape(ButtonShape::Round);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Square"))
                    button->SetShape(ButtonShape::Default);
                else
                    button->SetShape(ButtonShape::Default);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ButtonSize") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Size"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Small"))
                    button->SetButtonSize(ButtonSize::Small);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Large"))
                    button->SetButtonSize(ButtonSize::Large);
                else
                    button->SetButtonSize(ButtonSize::Middle);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IconPlacement") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"IconPosition"))
            {
                button->SetIconPlacement(LKT::StringUtil::EqualsIgnoreCase(value, L"End") ? IconPlacement::End
                                                                                          : IconPlacement::Start);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IconGap") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                button->SetIconGap(number);
                return true;
            }
        }
        if (FloatPanel* floating = dynamic_cast<FloatPanel*>(&element))
        {
            if (SetFloatPanelPresentationProperty(*floating, property, value))
            {
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerPlacement"))
            {
                const wchar_t* names[] = {L"Left", L"Right", L"Top", L"Bottom"};
                for (int i = 0; i < 4; ++i)
                {
                    if (LKT::StringUtil::EqualsIgnoreCase(value, names[i]))
                    {
                        floating->SetDrawerPlacement(static_cast<FloatPanelDrawerPlacement>(i));
                        return true;
                    }
                }
                return false;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                floating->SetDrawerSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerDuration") &&
                LKT::StringUtil::TryParseInt(value, integer) && integer >= 0)
            {
                floating->SetDrawerDuration(static_cast<unsigned int>(integer));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerMaskColor"))
            {
                Color color{};
                if (!Color::TryParse(value, color))
                {
                    return false;
                }
                floating->SetDrawerMaskColor(color);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerMask") && ParseBool(value, boolean))
            {
                floating->SetDrawerMask(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerMaskClosable") && ParseBool(value, boolean))
            {
                floating->SetDrawerMaskClosable(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerKeyboard") && ParseBool(value, boolean))
            {
                floating->SetDrawerKeyboard(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DrawerClosable") && ParseBool(value, boolean))
            {
                floating->SetDrawerClosable(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Mode"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Fixed"))
                    floating->SetMode(FloatPanelMode::Fixed);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"SnapEdges"))
                    floating->SetMode(FloatPanelMode::SnapEdges);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Free"))
                    floating->SetMode(FloatPanelMode::Free);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Drawer"))
                    floating->SetMode(FloatPanelMode::Drawer);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Popover"))
                    floating->SetMode(FloatPanelMode::Popover);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Dialog"))
                    floating->SetMode(FloatPanelMode::Dialog);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Anchor"))
            {
                const wchar_t* names[] = {L"TopLeft",
                                          L"Top",
                                          L"TopRight",
                                          L"Left",
                                          L"Center",
                                          L"Right",
                                          L"BottomLeft",
                                          L"Bottom",
                                          L"BottomRight"};
                for (int i = 0; i < 9; ++i)
                {
                    if (LKT::StringUtil::EqualsIgnoreCase(value, names[i]))
                    {
                        floating->SetAnchor(static_cast<FloatPanelAnchor>(i));
                        return true;
                    }
                }
                return false;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SnapEdges"))
            {
                FloatPanelEdge edges = FloatPanelEdge::None;
                const LKT::StringArray parts = LKT::StringUtil::Split(value, L'|');
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    const LKT::String token = LKT::StringUtil::Trim(parts[i]);
                    if (LKT::StringUtil::EqualsIgnoreCase(token, L"Left"))
                        edges = edges | FloatPanelEdge::Left;
                    else if (LKT::StringUtil::EqualsIgnoreCase(token, L"Right"))
                        edges = edges | FloatPanelEdge::Right;
                    else if (LKT::StringUtil::EqualsIgnoreCase(token, L"Top"))
                        edges = edges | FloatPanelEdge::Top;
                    else if (LKT::StringUtil::EqualsIgnoreCase(token, L"Bottom"))
                        edges = edges | FloatPanelEdge::Bottom;
                    else if (LKT::StringUtil::EqualsIgnoreCase(token, L"All"))
                        edges = FloatPanelEdge::All;
                    else if (!LKT::StringUtil::EqualsIgnoreCase(token, L"None"))
                        return false;
                }
                floating->SetSnapEdges(edges);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHide") && ParseBool(value, boolean))
            {
                floating->SetAutoHide(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHideLineColor"))
            {
                Color lineColor{};
                if (!Color::TryParse(value, lineColor))
                    return false;
                floating->SetAutoHideLineColor(lineColor);
                return true;
            }
            if (LKT::StringUtil::TryParseInt(value, integer) && integer >= 0)
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHideDelay"))
                {
                    floating->SetAutoHideDelay(static_cast<unsigned int>(integer));
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHideRevealDelay"))
                {
                    floating->SetAutoHideRevealDelay(static_cast<unsigned int>(integer));
                    return true;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHideDuration"))
                {
                    floating->SetAutoHideDuration(static_cast<unsigned int>(integer));
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Title"))
            {
                floating->SetTitle(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsOpen") && ParseBool(value, boolean))
            {
                floating->SetOpen(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowDragHandle") && ParseBool(value, boolean))
            {
                floating->SetDragHandleVisible(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Orientation"))
            {
                floating->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(value, L"Horizontal")
                                             ? Orientation::Horizontal
                                             : Orientation::Vertical);
                return true;
            }
            if (LKT::StringUtil::TryParseFloat(value, number))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(property, L"OffsetX"))
                    floating->SetOffset({number, floating->Offset().y});
                else if (LKT::StringUtil::EqualsIgnoreCase(property, L"OffsetY"))
                    floating->SetOffset({floating->Offset().x, number});
                else if (LKT::StringUtil::EqualsIgnoreCase(property, L"EdgeMargin"))
                    floating->SetEdgeMargin(number);
                else if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHideLineThickness"))
                    floating->SetAutoHideLineThickness(number);
                else if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHideRevealDistance"))
                    floating->SetAutoHideRevealDistance(number);
                else if (LKT::StringUtil::EqualsIgnoreCase(property, L"DragHandleHeight"))
                    floating->SetDragHandleHeight(number);
                else if (LKT::StringUtil::EqualsIgnoreCase(property, L"Spacing"))
                    floating->SetSpacing(number);
                else
                    return false;
                return true;
            }
        }

        if (ToggleButton* toggle = dynamic_cast<ToggleButton*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsChecked") && ParseBool(value, boolean))
            {
                toggle->SetChecked(boolean);
                return true;
            }
        }
        if (CheckBox* check = dynamic_cast<CheckBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsIndeterminate") && ParseBool(value, boolean))
            {
                check->SetIndeterminate(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsThreeState") && ParseBool(value, boolean))
            {
                check->SetThreeState(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CheckState"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Checked"))
                    check->SetState(CheckState::Checked);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Indeterminate"))
                    check->SetState(CheckState::Indeterminate);
                else
                    check->SetState(CheckState::Unchecked);
                return true;
            }
        }

        if (ItemsControl* items = dynamic_cast<ItemsControl*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                items->SetFontSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                items->SetItemHeight(number);
                return true;
            }
        }

        if (ListView* list = dynamic_cast<ListView*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"View"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Icon") ||
                    LKT::StringUtil::EqualsIgnoreCase(value, L"LargeIcon"))
                    list->SetViewMode(ListViewMode::Icon);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"List") ||
                         LKT::StringUtil::EqualsIgnoreCase(value, L"SmallIcon"))
                    list->SetViewMode(ListViewMode::List);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Tile"))
                    list->SetViewMode(ListViewMode::Tile);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"Content"))
                    list->SetViewMode(ListViewMode::Content);
                else
                    list->SetViewMode(ListViewMode::Details);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ListLayout"))
            {
                list->SetListLayout(LKT::StringUtil::EqualsIgnoreCase(value, L"SingleColumn")
                                        ? ListViewListLayout::SingleColumn
                                        : ListViewListLayout::MultiColumn);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Items"))
            {
                if (list->DataSource())
                    return false;
                list->BeginUpdate();
                list->ClearItems();
                const LKT::StringArray parts = LKT::StringUtil::Split(value, L'|');
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                    list->AddItem(parts[i]);
                list->EndUpdate();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedIndex") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                list->SetSelectedIndex(integer);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"RowHeight") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight")) &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetRowHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetFontSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HeaderHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetHeaderHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IconSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetIconSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IconCellWidth") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetIconCellWidth(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IconCellHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetIconCellHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ListCellWidth") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetListCellWidth(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TileCellWidth") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetTileCellWidth(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TileHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetTileHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ContentHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetContentHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalOffset") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetVerticalOffset(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalOffset") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetHorizontalOffset(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionAnimationEnabled") && ParseBool(value, boolean))
            {
                list->SetSelectionAnimationEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"GridLinesVisible") && ParseBool(value, boolean))
            {
                list->SetGridLinesVisible(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AlternatingRows") && ParseBool(value, boolean))
            {
                list->SetAlternatingRows(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SortDirection"))
            {
                list->SetSortDirection(LKT::StringUtil::EqualsIgnoreCase(value, L"Ascending")
                                           ? ListViewSortDirection::Ascending
                                           : (LKT::StringUtil::EqualsIgnoreCase(value, L"Descending")
                                                  ? ListViewSortDirection::Descending
                                                  : ListViewSortDirection::None));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"GroupDirection"))
            {
                list->SetGroupDirection(LKT::StringUtil::EqualsIgnoreCase(value, L"Ascending")
                                            ? ListViewGroupDirection::Ascending
                                            : (LKT::StringUtil::EqualsIgnoreCase(value, L"Descending")
                                                   ? ListViewGroupDirection::Descending
                                                   : ListViewGroupDirection::None));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SortColumn") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                list->SetSortColumn(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"StickyGroupHeaders") && ParseBool(value, boolean))
            {
                list->SetStickyGroupHeaders(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"GroupHeaderHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetGroupHeaderHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DragSortEnabled") && ParseBool(value, boolean))
            {
                list->SetDragSortEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HasMoreItems") && ParseBool(value, boolean))
            {
                list->SetHasMoreItems(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"LoadMoreThreshold") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                list->SetLoadMoreThreshold(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionVisualEnabled") && ParseBool(value, boolean))
            {
                list->SetSelectionVisualEnabled(boolean);
                return true;
            }
        }

        if (Selector* selector = dynamic_cast<Selector*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedIndex") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                return selector->SetSelectedIndex(integer);
            }
        }

        if (ColorPicker* colorPicker = dynamic_cast<ColorPicker*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Color") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                colorPicker->SetValue(value);
                return true;
            }
        }
        if (DatePicker* datePicker = dynamic_cast<DatePicker*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Date") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                return datePicker->SetValue(value);
            }
        }

        if (ComboBox* combo = dynamic_cast<ComboBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DropDownRows") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                combo->SetDropDownRows(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEditable") && ParseBool(value, boolean))
            {
                combo->SetEditable(boolean);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"MultiSelect") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Multiple")) &&
                ParseBool(value, boolean))
            {
                combo->SetMultiSelect(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Mode") &&
                LKT::StringUtil::EqualsIgnoreCase(value, L"Multiple"))
            {
                combo->SetMultiSelect(true);
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"AllowCustomValues") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Tags")) &&
                ParseBool(value, boolean))
            {
                combo->SetAllowCustomValues(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text"))
            {
                combo->SetText(value);
                return true;
            }
        }
        if (ToggleSwitch* toggle = dynamic_cast<ToggleSwitch*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CheckedText") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"CheckedChildren"))
            {
                toggle->SetCheckedText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"UncheckedText") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"UncheckedChildren"))
            {
                toggle->SetUncheckedText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CheckedIcon"))
            {
                toggle->SetCheckedIcon(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"UncheckedIcon"))
            {
                toggle->SetUncheckedIcon(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"RotateIcon") && ParseBool(value, boolean))
            {
                toggle->SetRotateIcon(boolean);
                return true;
            }
        }
        if (RadioGroup* radioGroup = dynamic_cast<RadioGroup*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Block") && ParseBool(value, boolean))
            {
                radioGroup->SetBlock(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Orientation"))
            {
                radioGroup->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(value, L"Vertical")
                                               ? Orientation::Vertical
                                               : Orientation::Horizontal);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"RadioSize"))
            {
                radioGroup->SetRadioSize(LKT::StringUtil::EqualsIgnoreCase(value, L"Small")
                                             ? ButtonSize::Small
                                             : (LKT::StringUtil::EqualsIgnoreCase(value, L"Large")
                                                    ? ButtonSize::Large
                                                    : ButtonSize::Middle));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CornerRadius") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                radioGroup->SetCornerRadius(number);
                return true;
            }
        }
        if (RadioButton* radio = dynamic_cast<RadioButton*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"GroupName"))
            {
                radio->SetGroupName(value);
                return true;
            }
        }
        if (Slider* slider = dynamic_cast<Slider*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Minimum") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                slider->SetMinimum(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Maximum") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                slider->SetMaximum(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"DefaultValue"))
            {
                if (wcschr(value.CStr(), L'|') != nullptr)
                    return slider->SetValues(value);
                if (LKT::StringUtil::TryParseFloat(value, number))
                {
                    slider->SetValue(number);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Values"))
            {
                return slider->SetValues(value);
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DisabledHandles"))
            {
                return slider->SetDisabledHandles(value);
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Marks"))
            {
                return slider->SetMarks(value);
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Step"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Null") ||
                    LKT::StringUtil::EqualsIgnoreCase(value, L"None"))
                {
                    slider->SetStepToMarksOnly(true);
                    return true;
                }
                if (LKT::StringUtil::TryParseFloat(value, number))
                {
                    slider->SetStep(number);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Orientation"))
            {
                slider->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(value, L"Vertical") ? Orientation::Vertical
                                                                                             : Orientation::Horizontal);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Vertical") && ParseBool(value, boolean))
            {
                slider->SetOrientation(boolean ? Orientation::Vertical : Orientation::Horizontal);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Reverse") && ParseBool(value, boolean))
            {
                slider->SetReverse(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Keyboard") && ParseBool(value, boolean))
            {
                slider->SetKeyboardEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Dots") && ParseBool(value, boolean))
            {
                slider->SetDots(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Included") && ParseBool(value, boolean))
            {
                slider->SetIncluded(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Range") && ParseBool(value, boolean))
            {
                slider->SetRange(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled") && ParseBool(value, boolean))
            {
                slider->SetEnabled(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Disabled"))
            {
                if (wcschr(value.CStr(), L'|') != nullptr)
                    return slider->SetDisabledHandles(value);
                if (ParseBool(value, boolean))
                {
                    slider->SetEnabled(!boolean);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DraggableTrack") && ParseBool(value, boolean))
            {
                slider->SetDraggableTrack(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Editable") && ParseBool(value, boolean))
            {
                slider->SetEditable(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MinCount") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                slider->SetMinimumHandleCount(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaxCount") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                slider->SetMaximumHandleCount(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TooltipOpen"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"True") ||
                    LKT::StringUtil::EqualsIgnoreCase(value, L"Always"))
                    slider->SetTooltipMode(SliderTooltipMode::Always);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"False") ||
                         LKT::StringUtil::EqualsIgnoreCase(value, L"Never"))
                    slider->SetTooltipMode(SliderTooltipMode::Never);
                else
                    slider->SetTooltipMode(SliderTooltipMode::Auto);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TooltipPlacement"))
            {
                slider->SetTooltipPlacement(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TooltipAutoAdjustOverflow") && ParseBool(value, boolean))
            {
                slider->SetTooltipAutoAdjustOverflow(boolean);
                return true;
            }
        }
        if (ProgressBar* progress = dynamic_cast<ProgressBar*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Minimum") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                progress->SetMinimum(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Maximum") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                progress->SetMaximum(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value") && LKT::StringUtil::TryParseFloat(value, number))
            {
                progress->SetValue(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowValue") && ParseBool(value, boolean))
            {
                progress->SetShowValue(boolean);
                return true;
            }
        }
        if (Breadcrumb* breadcrumb = dynamic_cast<Breadcrumb*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Path"))
            {
                breadcrumb->SetPath(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Editable") && ParseBool(value, boolean))
            {
                breadcrumb->SetEditable(boolean);
                return true;
            }
        }
        if (GroupBox* group = dynamic_cast<GroupBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Header"))
            {
                group->SetHeader(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HeaderFontSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                group->SetHeaderFontSize(number);
                return true;
            }
        }
        if (TabItem* tab = dynamic_cast<TabItem*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Header"))
            {
                tab->SetHeader(value);
                return true;
            }
        }
        if (TabControl* tabs = dynamic_cast<TabControl*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedIndex") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                tabs->SetSelectedIndex(integer);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HeaderHeight") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                tabs->SetHeaderHeight(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HeaderMinWidth") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                tabs->SetHeaderMinWidth(number);
                return true;
            }
        }
        if (Separator* separator = dynamic_cast<Separator*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"LineThickness") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                separator->SetLineThickness(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Color"))
            {
                Color color{};
                if (Color::TryParse(value, color))
                {
                    separator->SetColor(color);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Resizable") && ParseBool(value, boolean))
            {
                separator->SetResizable(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MinimumPaneSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                separator->SetMinimumPaneSize(number);
                return true;
            }
        }
        if (Splitter* splitter = dynamic_cast<Splitter*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Orientation"))
            {
                splitter->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(value, L"Vertical")
                                             ? Orientation::Vertical
                                             : Orientation::Horizontal);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Lazy") && ParseBool(value, boolean))
            {
                splitter->SetLazy(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DividerSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                splitter->SetDividerSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowCollapsibleIcon"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"Auto"))
                    splitter->SetShowCollapsibleIcon(SplitterCollapsibleIconMode::Auto);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"True") ||
                         LKT::StringUtil::EqualsIgnoreCase(value, L"Always"))
                    splitter->SetShowCollapsibleIcon(SplitterCollapsibleIconMode::Always);
                else
                    splitter->SetShowCollapsibleIcon(SplitterCollapsibleIconMode::Never);
                return true;
            }
        }
        if (SplitterPanel* pane = dynamic_cast<SplitterPanel*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Size") && LKT::StringUtil::TryParseFloat(value, number))
            {
                pane->SetPaneSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DefaultSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                pane->SetDefaultSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Min") && LKT::StringUtil::TryParseFloat(value, number))
            {
                pane->SetMinimumSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Max") && LKT::StringUtil::TryParseFloat(value, number))
            {
                pane->SetMaximumSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Resizable") && ParseBool(value, boolean))
            {
                pane->SetResizable(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Collapsible") && ParseBool(value, boolean))
            {
                pane->SetCollapsible(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Collapsed") && ParseBool(value, boolean))
            {
                pane->SetCollapsed(boolean);
                return true;
            }
        }
        if (Border* border = dynamic_cast<Border*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CornerRadius") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                border->SetCornerRadius(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderThickness") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                border->SetBorderThickness(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderStyle"))
            {
                StrokeStyle style{};
                if (ParseStrokeStyle(value, style))
                {
                    border->SetBorderStyle(style);
                    return true;
                }
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeam") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeamEnabled")) &&
                ParseBool(value, boolean))
            {
                border->SetBorderBeam(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeamColor"))
            {
                Color color{};
                if (Color::TryParse(value, color))
                {
                    border->SetBorderBeamColor(color);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeamTailColor"))
            {
                Color color{};
                if (Color::TryParse(value, color))
                {
                    border->SetBorderBeamTailColor(color);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeamDuration") &&
                LKT::StringUtil::TryParseInt(value, integer))
            {
                border->SetBorderBeamDuration(integer < 0 ? 0u : static_cast<unsigned int>(integer));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeamSize") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                border->SetBorderBeamSize(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeamLineWidth") &&
                LKT::StringUtil::TryParseFloat(value, number))
            {
                border->SetBorderBeamLineWidth(number);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderBeamReverse") && ParseBool(value, boolean))
            {
                border->SetBorderBeamReverse(boolean);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BorderColor"))
            {
                Color color{};
                if (Color::TryParse(value, color))
                {
                    border->SetBorderColor(color);
                    return true;
                }
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Padding"))
            {
                Thickness thickness{};
                if (ParseThickness(value, thickness))
                {
                    border->SetPadding(thickness);
                    return true;
                }
            }
        }

        return false;
    }

    bool PropertyEngine::Get(const UIElement& element, const LKT::String& property, LKT::String& value)
    {
        if (const Icon* icon = dynamic_cast<const Icon*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverColor"))
            {
                value = ColorString(icon->HoverColor());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"PressedColor"))
            {
                value = ColorString(icon->PressedColor());
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"CaptionHitTest"))
        {
            switch (element.CaptionHitTestValue())
            {
                case CaptionHitTest::Drag: value = L"Drag"; break;
                case CaptionHitTest::Client: value = L"Client"; break;
                default: value = L"Auto"; break;
            }
            return true;
        }
        if (GetComponentExtensionProperty(element, property, value))
            return true;
        if (const WrapPanel* wrap = dynamic_cast<const WrapPanel*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Orientation"))
            {
                value = wrap->GetOrientation() == Orientation::Horizontal ? L"Horizontal" : L"Vertical";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Padding"))
            {
                const Thickness& padding = wrap->Padding();
                value = Number(padding.left) + L"," + Number(padding.top) + L"," + Number(padding.right) + L"," +
                        Number(padding.bottom);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemWidth"))
            {
                value = wrap->ItemWidth() < 0.0f ? LKT::String(L"Auto") : Number(wrap->ItemWidth());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight"))
            {
                value = wrap->ItemHeight() < 0.0f ? LKT::String(L"Auto") : Number(wrap->ItemHeight());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalSpacing"))
            {
                value = Number(wrap->HorizontalSpacing());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalSpacing"))
            {
                value = Number(wrap->VerticalSpacing());
                return true;
            }
        }

        if (const FloatPanel* floating = dynamic_cast<const FloatPanel*>(&element))
        {
            if (GetFloatPanelPresentationProperty(*floating, property, value))
            {
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHide"))
            {
                value = floating->AutoHide() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsAutoHidden"))
            {
                value = floating->IsAutoHidden() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoHideState"))
            {
                const wchar_t* states[] = {L"Expanded", L"Collapsing", L"Hidden", L"Revealing"};
                value = states[static_cast<unsigned int>(floating->AutoHideState())];
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsOpen"))
            {
                value = floating->IsOpen() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Title"))
            {
                value = floating->Title();
                return true;
            }
        }

        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Cursor"))
        {
            for (unsigned int i = 0; i < sizeof(CursorNames) / sizeof(CursorNames[0]); ++i)
                if (element.Cursor() == CursorNames[i].value)
                {
                    value = CursorNames[i].name;
                    return true;
                }
        }
        if (const Navigation* nav = dynamic_cast<const Navigation*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedKey"))
            {
                value = nav->SelectedKey();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedKeys") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"OpenKeys"))
            {
                value.Clear();
                const LKT::StringArray keys =
                    LKT::StringUtil::EqualsIgnoreCase(property, L"OpenKeys") ? nav->OpenKeys() : nav->SelectedKeys();
                for (LKT::usize i = 0; i < keys.Count(); ++i)
                {
                    if (i)
                        value.Append(L"|");
                    value.Append(keys[i]);
                }
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Mode"))
            {
                value = nav->Mode() == NavigationMode::Horizontal ? L"Horizontal"
                        : nav->Mode() == NavigationMode::Inline   ? L"Inline"
                                                                  : L"Vertical";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Theme"))
            {
                value = nav->Theme() == NavigationTheme::Light  ? L"Light"
                        : nav->Theme() == NavigationTheme::Dark ? L"Dark"
                                                                : L"Inherit";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Collapsed") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"InlineCollapsed"))
            {
                value = nav->Collapsed() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Multiple"))
            {
                value = nav->Multiple() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Accordion"))
            {
                value = nav->Accordion() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight"))
            {
                value = Number(nav->ItemHeight());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InlineIndent"))
            {
                value = Number(nav->InlineIndent());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalOffset"))
            {
                value = Number(nav->VerticalOffset());
                return true;
            }
        }
        const TabHeaderAppearance* header = nullptr;
        if (const TabControl* tabs = dynamic_cast<const TabControl*>(&element))
            header = &tabs->HeaderAppearance();
        else if (const TabItem* item = dynamic_cast<const TabItem*>(&element))
            header = &item->HeaderAppearance();
        if (header)
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverBackColor"))
            {
                value = ColorString(header->hoverBack);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverTextColor"))
            {
                value = ColorString(header->hoverText);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HoverBorderColor"))
            {
                value = ColorString(header->hoverBorder);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"PressedBackColor"))
            {
                value = ColorString(header->pressedBack);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"PressedTextColor"))
            {
                value = ColorString(header->pressedText);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"PressedBorderColor"))
            {
                value = ColorString(header->pressedBorder);
                return true;
            }
        }

        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Name"))
        {
            value = element.Name();
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ToolTip"))
        {
            value = element.ToolTipText();
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Width"))
        {
            value = Number(element.Width());
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Height"))
        {
            value = Number(element.Height());
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Opacity"))
        {
            value = Number(element.Opacity());
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipToBounds"))
        {
            value = element.ClipToBounds() ? L"True" : L"False";
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipCornerRadius"))
        {
            value = Number(element.ClipCornerRadius());
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPath"))
        {
            value = element.ClipPath();
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxWidth"))
        {
            value = Number(element.ClipPathViewBoxWidth());
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxHeight"))
        {
            value = Number(element.ClipPathViewBoxHeight());
            return true;
        }

        if (const ListView* list = dynamic_cast<const ListView*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedIndex"))
            {
                value = Integer(list->SelectedIndex());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedItem"))
            {
                list->GetSelectedItemText(value);
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ListLayout"))
            {
                value = list->ListLayout() == ListViewListLayout::SingleColumn ? L"SingleColumn" : L"MultiColumn";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"View"))
            {
                const wchar_t* names[] = {L"Icon", L"List", L"Details", L"Tile", L"Content"};
                value = names[static_cast<int>(list->ViewMode())];
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"RowHeight") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight"))
            {
                value = Number(list->RowHeight());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalOffset"))
            {
                value = Number(list->VerticalOffset());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalOffset"))
            {
                value = Number(list->HorizontalOffset());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"StickyGroupHeaders"))
            {
                value = list->StickyGroupHeaders() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DragSortEnabled"))
            {
                value = list->DragSortEnabled() ? L"True" : L"False";
                return true;
            }
        }
        if (const TextBlock* text = dynamic_cast<const TextBlock*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Title"))
            {
                value = text->Text();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                value = Number(text->FontSize());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DescriptionFontSize"))
            {
                value = Number(text->DescriptionFontSize());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Mode"))
            {
                value = text->IsAlert() ? L"Alert" : L"Text";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AlertType") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Type"))
            {
                switch (text->GetAlertType())
                {
                    case AlertType::Success:
                        value = L"Success";
                        break;
                    case AlertType::Warning:
                        value = L"Warning";
                        break;
                    case AlertType::Error:
                        value = L"Error";
                        break;
                    default:
                        value = L"Info";
                        break;
                }
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Variant"))
            {
                value = text->GetAlertVariant() == AlertVariant::Filled ? L"Filled" : L"Outlined";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Description"))
            {
                value = text->Description();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CloseText"))
            {
                value = text->CloseText();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CloseIcon"))
            {
                value = text->CloseIcon();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ActionText"))
            {
                value = text->ActionText();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AlertIcon"))
            {
                value = text->AlertIcon();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowIcon"))
            {
                value = text->ShowIcon() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Banner"))
            {
                value = text->Banner() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Closable"))
            {
                value = text->Closable() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CloseDisabled"))
            {
                value = text->CloseDisabled() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ActionDisabled"))
            {
                value = text->ActionDisabled() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled"))
            {
                value = text->IsEnabled() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsClosing"))
            {
                value = text->IsClosing() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsClosed"))
            {
                value = text->IsClosed() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TextWrapping"))
            {
                value = text->TextWrapping() ? L"True" : L"False";
                return true;
            }
        }

        if (const CodeEditor* code = dynamic_cast<const CodeEditor*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"LastFormatError")) { value = code->LastFormatError(); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text")) { value = code->Text(); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Language") || LKT::StringUtil::EqualsIgnoreCase(property, L"CodeLanguage"))
            { value = CodeDocument::LanguageName(code->Language()); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontFamily")) { value = code->FontFamily(); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize")) { value = Number(code->FontSize()); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSize") || LKT::StringUtil::EqualsIgnoreCase(property, L"CodeTabSize"))
            { value = Number(static_cast<double>(code->TabSize())); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaxLength")) { value = Number(static_cast<double>(code->MaxLength())); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsReadOnly")) { value = code->IsReadOnly() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled")) { value = code->IsInputEnabled() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowLineNumbers")) { value = code->ShowLineNumbers() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeFolding") || LKT::StringUtil::EqualsIgnoreCase(property, L"FoldingEnabled"))
            { value = code->FoldingEnabled() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SyntaxHighlighting")) { value = code->SyntaxHighlighting() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ContextMenuEnabled")) { value = code->ContextMenuEnabled() ? L"True" : L"False"; return true; }
        }

        if (const TextBox* text = dynamic_cast<const TextBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeFormatError")) { value = text->CodeFormatError(); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeLanguage") || LKT::StringUtil::EqualsIgnoreCase(property, L"Language"))
            { value = CodeDocument::LanguageName(text->Language()); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeTabSize")) { value = Number(static_cast<double>(text->CodeTabSize())); return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowLineNumbers")) { value = text->ShowLineNumbers() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CodeFolding")) { value = text->CodeFolding() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SyntaxHighlighting")) { value = text->SyntaxHighlighting() ? L"True" : L"False"; return true; }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputFormat"))
            {
                value = InputFormatValidator::FormatName(text->InputFormat());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputMask"))
            {
                value = text->InputMask();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputEditMode"))
            {
                value = text->EditMode() == InputEditMode::Auto     ? L"Auto"
                        : text->EditMode() == InputEditMode::Masked ? L"Masked"
                                                                    : L"ValidationOnly";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskExample"))
            {
                value = text->MaskExample();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskExampleApplied"))
            {
                value = text->MaskExampleApplied() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskGhostOpacity"))
            {
                value = Number(text->MaskGhostOpacity());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskDisplayText"))
            {
                value = text->MaskDisplayText();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskPromptChar"))
            {
                value.Clear();
                value.Append(text->MaskPromptChar());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskedText"))
            {
                value = text->MaskedText();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"RawInputText"))
            {
                value = text->RawInputText();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaskComplete"))
            {
                value = text->IsMaskComplete() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ValidationState"))
            {
                value = InputFormatValidator::StateName(text->ValidationState());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ValidationMessage"))
            {
                value = text->ValidationMessage();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ValidationErrorText"))
            {
                value = text->ValidationErrorText();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsInputValid"))
            {
                value = text->IsInputValid() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MinLength"))
            {
                value = Integer(text->MinLength());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ExactLength"))
            {
                value = Integer(text->ExactLength());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Required"))
            {
                value = text->Required() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TrimInput"))
            {
                value = text->TrimInput() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AllowIPv6ZoneId"))
            {
                value = text->AllowIPv6ZoneId() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FilterInput"))
            {
                value = text->FilterInput() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"NormalizeOnCommit"))
            {
                value = text->NormalizeOnCommit() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"BlockInvalidSubmit"))
            {
                value = text->BlockInvalidSubmit() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CharacterCase"))
            {
                value = text->CharacterCase() == InputCharacterCase::Upper   ? L"Upper"
                        : text->CharacterCase() == InputCharacterCase::Lower ? L"Lower"
                                                                             : L"Preserve";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ValidationTrigger"))
            {
                value = text->ValidationTrigger() == InputValidationTrigger::TextChanged ? L"TextChanged"
                        : text->ValidationTrigger() == InputValidationTrigger::Manual    ? L"Manual"
                                                                                         : L"LostFocus";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text"))
            {
                value = text->Text();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Placeholder"))
            {
                value = text->Placeholder();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Prefix"))
            {
                value = text->Prefix();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Suffix"))
            {
                value = text->Suffix();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                value = Number(text->FontSize());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AcceptsReturn"))
            {
                value = text->AcceptsReturn() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ContextMenuEnabled"))
            {
                value = text->ContextMenuEnabled() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsReadOnly"))
            {
                value = text->IsReadOnly() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEnabled"))
            {
                value = text->IsEnabled() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AllowClear"))
            {
                value = text->AllowClear() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsPassword"))
            {
                value = text->IsPassword() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ShowCount"))
            {
                value = text->ShowCount() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"MaxLength"))
            {
                value = Integer(text->MaxLength());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SearchButton"))
            {
                value = text->HasSearchButton() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"AutoSize"))
            {
                value = text->AutoSize() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"InputMode"))
            {
                value = text->IsNumberMode() ? L"Number" : L"Text";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsNumber"))
            {
                value = text->IsNumberMode() ? L"True" : L"False";
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"Minimum") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Min")) &&
                text->HasMinimum())
            {
                value = Number(text->Minimum());
                return true;
            }
            if ((LKT::StringUtil::EqualsIgnoreCase(property, L"Maximum") ||
                 LKT::StringUtil::EqualsIgnoreCase(property, L"Max")) &&
                text->HasMaximum())
            {
                value = Number(text->Maximum());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Step"))
            {
                value = Number(text->Step());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Precision"))
            {
                value = Integer(text->Precision());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"NumberControls"))
            {
                value = text->NumberControls() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"NumberKeyboard"))
            {
                value = text->NumberKeyboard() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ChangeOnWheel"))
            {
                value = text->ChangeOnWheel() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClampOnBlur"))
            {
                value = text->ClampOnBlur() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"DecimalSeparator"))
            {
                wchar_t buffer[2]{text->DecimalSeparator(), 0};
                value = buffer;
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"NumberValue") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                double numberValue = 0.0;
                if (text->TryGetNumberValue(numberValue))
                {
                    value = Number(numberValue);
                    return true;
                }
            }
        }
        if (const AutoComplete* autoComplete = dynamic_cast<const AutoComplete*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text"))
            {
                value = autoComplete->Text();
                return true;
            }
        }
        if (const ColorPicker* colorPicker = dynamic_cast<const ColorPicker*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Color") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                value = colorPicker->Value();
                return true;
            }
        }
        if (const DatePicker* datePicker = dynamic_cast<const DatePicker*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Date") ||
                LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                value = datePicker->Value();
                return true;
            }
        }
        if (const CheckBox* check = dynamic_cast<const CheckBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsIndeterminate"))
            {
                value = check->IsIndeterminate() ? L"True" : L"False";
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CheckState"))
            {
                value = check->State() == CheckState::Checked
                            ? L"Checked"
                            : (check->State() == CheckState::Indeterminate ? L"Indeterminate" : L"Unchecked");
                return true;
            }
        }
        if (const ComboBox* combo = dynamic_cast<const ComboBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text"))
            {
                value = combo->Text();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsEditable"))
            {
                value = combo->IsEditable() ? L"True" : L"False";
                return true;
            }
        }
        if (const Button* button = dynamic_cast<const Button*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Text"))
            {
                value = button->Text();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                value = Number(button->FontSize());
                return true;
            }
        }
        if (const ToggleButton* toggle = dynamic_cast<const ToggleButton*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"IsChecked"))
            {
                value = toggle->IsChecked() ? L"True" : L"False";
                return true;
            }
        }
        if (const Selector* selector = dynamic_cast<const Selector*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedIndex"))
            {
                value = Integer(selector->SelectedIndex());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedItem"))
            {
                const LKT::String* item = selector->SelectedItem();
                value = item ? *item : LKT::String();
                return true;
            }
        }
        if (const Slider* slider = dynamic_cast<const Slider*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                value = Number(slider->Value());
                return true;
            }
        }
        if (const ProgressBar* progress = dynamic_cast<const ProgressBar*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                value = Number(progress->Value());
                return true;
            }
        }
        if (const TabControl* tabs = dynamic_cast<const TabControl*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectedIndex"))
            {
                value = Integer(tabs->SelectedIndex());
                return true;
            }
        }
        return false;
    }

    bool PropertyEngine::SetDouble(UIElement& element, const LKT::String& property, double value)
    {
        if (WrapPanel* wrap = dynamic_cast<WrapPanel*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemWidth"))
            {
                wrap->SetItemWidth(static_cast<float>(value));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight"))
            {
                wrap->SetItemHeight(static_cast<float>(value));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalSpacing"))
            {
                wrap->SetHorizontalSpacing(static_cast<float>(value));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalSpacing"))
            {
                wrap->SetVerticalSpacing(static_cast<float>(value));
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Width"))
        {
            element.SetWidth(static_cast<float>(value));
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Height"))
        {
            element.SetHeight(static_cast<float>(value));
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Opacity"))
        {
            element.SetOpacity(static_cast<float>(value));
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipCornerRadius"))
        {
            element.SetClipCornerRadius(static_cast<float>(value));
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxWidth"))
        {
            element.SetClipPathViewBox(static_cast<float>(value), element.ClipPathViewBoxHeight());
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxHeight"))
        {
            element.SetClipPathViewBox(element.ClipPathViewBoxWidth(), static_cast<float>(value));
            return true;
        }
        if (ScrollViewer* scroll = dynamic_cast<ScrollViewer*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalOffset"))
            {
                scroll->SetVerticalOffset(static_cast<float>(value));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalOffset"))
            {
                scroll->SetHorizontalOffset(static_cast<float>(value));
                return true;
            }
        }
        if (Control* control = dynamic_cast<Control*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CornerRadius"))
            {
                control->SetCornerRadius(static_cast<float>(value));
                return true;
            }
        }
        if (TextBlock* text = dynamic_cast<TextBlock*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                text->SetFontSize(static_cast<float>(value));
                return true;
            }
        }
        if (TextBox* text = dynamic_cast<TextBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                text->SetFontSize(static_cast<float>(value));
                return true;
            }
        }
        if (Button* button = dynamic_cast<Button*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                button->SetFontSize(static_cast<float>(value));
                return true;
            }
        }
        if (Slider* slider = dynamic_cast<Slider*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                slider->SetValue(value);
                return true;
            }
        }
        if (ProgressBar* progress = dynamic_cast<ProgressBar*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                progress->SetValue(value);
                return true;
            }
        }
        if (ListView* list = dynamic_cast<ListView*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionIndicatorY"))
            {
                list->SetSelectionIndicatorY(static_cast<float>(value));
                return true;
            }
        }
        if (TreeView* tree = dynamic_cast<TreeView*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionIndicatorY"))
            {
                tree->SetSelectionIndicatorY(static_cast<float>(value));
                return true;
            }
        }
        if (DataGrid* grid = dynamic_cast<DataGrid*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionIndicatorY"))
            {
                grid->SetSelectionIndicatorY(static_cast<float>(value));
                return true;
            }
        }
        if (TabControl* tabs = dynamic_cast<TabControl*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionX"))
            {
                tabs->SetSelectionIndicatorX(static_cast<float>(value));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionY"))
            {
                tabs->SetSelectionIndicatorY(static_cast<float>(value));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionWidth"))
            {
                tabs->SetSelectionIndicatorWidth(static_cast<float>(value));
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionHeight"))
            {
                tabs->SetSelectionIndicatorHeight(static_cast<float>(value));
                return true;
            }
        }
        return false;
    }

    bool PropertyEngine::GetDouble(const UIElement& element, const LKT::String& property, double& value)
    {
        if (const WrapPanel* wrap = dynamic_cast<const WrapPanel*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemWidth"))
            {
                value = wrap->ItemWidth();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ItemHeight"))
            {
                value = wrap->ItemHeight();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalSpacing"))
            {
                value = wrap->HorizontalSpacing();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalSpacing"))
            {
                value = wrap->VerticalSpacing();
                return true;
            }
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Width"))
        {
            value = element.Width();
            return element.Width() >= 0.0f;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Height"))
        {
            value = element.Height();
            return element.Height() >= 0.0f;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"Opacity"))
        {
            value = element.Opacity();
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipCornerRadius"))
        {
            value = element.ClipCornerRadius();
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxWidth"))
        {
            value = element.ClipPathViewBoxWidth();
            return true;
        }
        if (LKT::StringUtil::EqualsIgnoreCase(property, L"ClipPathViewBoxHeight"))
        {
            value = element.ClipPathViewBoxHeight();
            return true;
        }
        if (const ScrollViewer* scroll = dynamic_cast<const ScrollViewer*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"VerticalOffset"))
            {
                value = scroll->VerticalOffset();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"HorizontalOffset"))
            {
                value = scroll->HorizontalOffset();
                return true;
            }
        }
        if (const Control* control = dynamic_cast<const Control*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"CornerRadius"))
            {
                value = control->CornerRadius();
                return true;
            }
        }
        if (const TextBlock* text = dynamic_cast<const TextBlock*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                value = text->FontSize();
                return true;
            }
        }
        if (const TextBox* text = dynamic_cast<const TextBox*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                value = text->FontSize();
                return true;
            }
        }
        if (const Button* button = dynamic_cast<const Button*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"FontSize"))
            {
                value = button->FontSize();
                return true;
            }
        }
        if (const Slider* slider = dynamic_cast<const Slider*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                value = slider->Value();
                return true;
            }
        }
        if (const ProgressBar* progress = dynamic_cast<const ProgressBar*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"Value"))
            {
                value = progress->Value();
                return true;
            }
        }
        if (const ListView* list = dynamic_cast<const ListView*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionIndicatorY"))
            {
                value = list->SelectionIndicatorY();
                return true;
            }
        }
        if (const TreeView* tree = dynamic_cast<const TreeView*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionIndicatorY"))
            {
                value = tree->SelectionIndicatorY();
                return true;
            }
        }
        if (const DataGrid* grid = dynamic_cast<const DataGrid*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"RowCount"))
            {
                value = static_cast<double>(grid->RowCount());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"ColumnCount"))
            {
                value = static_cast<double>(grid->ColumnCount());
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"SelectionIndicatorY"))
            {
                value = grid->SelectionIndicatorY();
                return true;
            }
        }
        if (const TabControl* tabs = dynamic_cast<const TabControl*>(&element))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionX"))
            {
                value = tabs->SelectionIndicatorX();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionY"))
            {
                value = tabs->SelectionIndicatorY();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionWidth"))
            {
                value = tabs->SelectionIndicatorWidth();
                return true;
            }
            if (LKT::StringUtil::EqualsIgnoreCase(property, L"TabSelectionHeight"))
            {
                value = tabs->SelectionIndicatorHeight();
                return true;
            }
        }
        return false;
    }

    bool PropertyEngine::ParseStaticResource(const LKT::String& text, LKT::String& key)
    {
        key.Clear();
        const LKT::String trimmed = LKT::StringUtil::Trim(text);
        const wchar_t* prefix = L"{StaticResource ";
        const LKT::usize prefixLength = static_cast<LKT::usize>(wcslen(prefix));
        if (!StartsWithText(trimmed, prefix) || trimmed.Length() <= prefixLength || trimmed.Back() != L'}')
            return false;
        key = LKT::StringUtil::Trim(trimmed.SubString(prefixLength, trimmed.Length() - prefixLength - 1));
        return !key.IsEmpty();
    }

    bool PropertyEngine::ParseBinding(const LKT::String& text,
                                      LKT::String& elementName,
                                      LKT::String& sourceProperty,
                                      int& mode)
    {
        elementName.Clear();
        sourceProperty.Clear();
        mode = static_cast<int>(BindingMode::OneWay);
        LKT::String trimmed = LKT::StringUtil::Trim(text);
        const wchar_t* prefix = L"{Binding";
        const LKT::usize prefixLength = static_cast<LKT::usize>(wcslen(prefix));
        if (!StartsWithText(trimmed, prefix) || trimmed.Back() != L'}')
            return false;
        LKT::String body = LKT::StringUtil::Trim(trimmed.SubString(prefixLength, trimmed.Length() - prefixLength - 1));
        if (!body.IsEmpty() && body[0] == L',')
            body = LKT::StringUtil::Trim(body.SubString(1));
        const LKT::StringArray parts = LKT::StringUtil::Split(body, L',');
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            LKT::String part = LKT::StringUtil::Trim(parts[i]);
            const wchar_t* eq = wcschr(part.CStr(), L'=');
            if (!eq)
            {
                if (sourceProperty.IsEmpty())
                    sourceProperty = part;
                continue;
            }
            const LKT::usize index = static_cast<LKT::usize>(eq - part.CStr());
            const LKT::String name = LKT::StringUtil::Trim(part.SubString(0, index));
            const LKT::String value = LKT::StringUtil::Trim(part.SubString(index + 1));
            if (LKT::StringUtil::EqualsIgnoreCase(name, L"ElementName"))
                elementName = value;
            else if (LKT::StringUtil::EqualsIgnoreCase(name, L"Path"))
                sourceProperty = value;
            else if (LKT::StringUtil::EqualsIgnoreCase(name, L"Mode"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(value, L"TwoWay"))
                    mode = static_cast<int>(BindingMode::TwoWay);
                else if (LKT::StringUtil::EqualsIgnoreCase(value, L"OneTime"))
                    mode = static_cast<int>(BindingMode::OneTime);
            }
        }
        return !sourceProperty.IsEmpty() && !elementName.IsEmpty();
    }

    LKT::String PropertyEngine::TypeName(const UIElement& element)
    {
        if (dynamic_cast<const RadioGroup*>(&element))
            return LKT::String(L"RadioGroup");
        if (dynamic_cast<const RadioButton*>(&element))
            return LKT::String(L"RadioButton");
        if (dynamic_cast<const ToggleSwitch*>(&element))
            return LKT::String(L"ToggleSwitch");
        if (dynamic_cast<const Slider*>(&element))
            return LKT::String(L"Slider");
        if (dynamic_cast<const ProgressBar*>(&element))
            return LKT::String(L"ProgressBar");
        if (dynamic_cast<const TabControl*>(&element))
            return LKT::String(L"TabControl");
        if (dynamic_cast<const TabItem*>(&element))
            return LKT::String(L"TabItem");
        if (dynamic_cast<const GroupBox*>(&element))
            return LKT::String(L"GroupBox");
        if (dynamic_cast<const Border*>(&element))
            return LKT::String(L"Border");
        if (dynamic_cast<const Separator*>(&element))
            return LKT::String(L"Separator");
        if (dynamic_cast<const Splitter*>(&element))
            return LKT::String(L"Splitter");
        if (dynamic_cast<const SplitterPanel*>(&element))
            return LKT::String(L"SplitterPanel");
        if (dynamic_cast<const AutoComplete*>(&element))
            return LKT::String(L"AutoComplete");
        if (dynamic_cast<const ColorPicker*>(&element))
            return LKT::String(L"ColorPicker");
        if (dynamic_cast<const DatePicker*>(&element))
            return LKT::String(L"DatePicker");
        if (dynamic_cast<const CheckBox*>(&element))
            return LKT::String(L"CheckBox");
        if (dynamic_cast<const ComboBox*>(&element))
            return LKT::String(L"ComboBox");
        if (dynamic_cast<const ListView*>(&element))
            return LKT::String(L"ListView");
        if (dynamic_cast<const DataGrid*>(&element))
            return LKT::String(L"DataGrid");
        if (dynamic_cast<const Map*>(&element))
            return LKT::String(L"Map");
        if (dynamic_cast<const TreeView*>(&element))
            return LKT::String(L"TreeView");
        if (dynamic_cast<const Navigation*>(&element))
            return LKT::String(L"Navigation");
        if (dynamic_cast<const MenuBar*>(&element))
            return LKT::String(L"MenuBar");
        if (dynamic_cast<const TextBox*>(&element))
            return LKT::String(L"TextBox");
        if (dynamic_cast<const CodeEditor*>(&element))
            return LKT::String(L"CodeEditor");
        if (dynamic_cast<const Badge*>(&element))
            return LKT::String(L"Badge");
        if (dynamic_cast<const FloatPanel*>(&element))
            return LKT::String(L"FloatPanel");
        if (dynamic_cast<const Icon*>(&element))
            return LKT::String(L"Icon");
        if (dynamic_cast<const Button*>(&element))
            return LKT::String(L"Button");
        if (dynamic_cast<const TextBlock*>(&element))
            return LKT::String(L"TextBlock");
        if (dynamic_cast<const ScrollViewer*>(&element))
            return LKT::String(L"ScrollViewer");
        if (dynamic_cast<const Grid*>(&element))
            return LKT::String(L"Grid");
        if (dynamic_cast<const Canvas*>(&element))
            return LKT::String(L"Canvas");
        if (dynamic_cast<const WrapPanel*>(&element))
            return LKT::String(L"WrapPanel");
        if (dynamic_cast<const StackPanel*>(&element))
            return LKT::String(L"StackPanel");
        if (dynamic_cast<const Control*>(&element))
            return LKT::String(L"Control");
        return LKT::String(L"UIElement");
    }
}
