#include "ComponentExtensionProperties.h"
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/Badge.h>
#include <LumaUI/UI/ProgressBar.h>
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/Collapse.h>
#include <LumaKit/Text/StringUtil.h>
#include <wchar.h>

namespace
{
    bool Equal(const LKT::String& value, const wchar_t* text)
    {
        return LKT::StringUtil::EqualsIgnoreCase(value, text);
    }

    bool Boolean(const LKT::String& value, bool& result)
    {
        if (Equal(value, L"True") || value == L"1")
        {
            result = true;
            return true;
        }
        if (Equal(value, L"False") || value == L"0")
        {
            result = false;
            return true;
        }
        return false;
    }

    LKT::String Number(double value)
    {
        wchar_t buffer[64]{};
        swprintf_s(buffer, 64, L"%.8g", value);
        return LKT::String(buffer);
    }

}

namespace LUI
{
    bool SetComponentExtensionProperty(UIElement& element, const LKT::String& property, const LKT::String& value)
    {
        bool boolean = false;
        int integer = 0;
        float number = 0.0f;
        if (CollapseItem* item = dynamic_cast<CollapseItem*>(&element))
        {
            if (Equal(property, L"Key"))
            {
                return item->SetKey(value);
            }
            if (Equal(property, L"Header") || Equal(property, L"Label"))
            {
                item->SetHeader(value);
                return true;
            }
            if (Equal(property, L"Icon"))
            {
                item->SetIcon(value);
                return true;
            }
            if (Equal(property, L"IsExpanded") && Boolean(value, boolean))
            {
                item->SetExpanded(boolean);
                return true;
            }
            if (Equal(property, L"ShowArrow") && Boolean(value, boolean))
            {
                item->SetShowArrow(boolean);
                return true;
            }
        }
        Collapse* collapse = dynamic_cast<Collapse*>(&element);
        CollapseItem* collapseItem = dynamic_cast<CollapseItem*>(&element);
        if ((collapse || collapseItem) && Equal(property, L"Collapsible"))
        {
            CollapseTrigger trigger{};
            if (Equal(value, L"Header"))
            {
                trigger = CollapseTrigger::Header;
            }
            else if (Equal(value, L"Icon"))
            {
                trigger = CollapseTrigger::Icon;
            }
            else if (Equal(value, L"Disabled"))
            {
                trigger = CollapseTrigger::Disabled;
            }
            else
            {
                return false;
            }
            if (collapse)
            {
                collapse->SetCollapsible(trigger);
            }
            else
            {
                collapseItem->SetCollapsible(trigger);
            }
            return true;
        }
        if (collapse)
        {
            if (Equal(property, L"ActiveKeys") || Equal(property, L"ActiveKey"))
            {
                return collapse->SetActiveKeys(value);
            }
            if (Equal(property, L"ExpandIconPlacement"))
            {
                if (!Equal(value, L"Start") && !Equal(value, L"End"))
                {
                    return false;
                }
                collapse->SetExpandIconPlacement(Equal(value, L"End") ? CollapseArrowPlacement::End : CollapseArrowPlacement::Start);
                return true;
            }
            if (Equal(property, L"ContentPadding"))
            {
                const LKT::StringArray parts = LKT::StringUtil::Split(value, L',');
                float values[4]{};
                if (parts.Count() != 1 && parts.Count() != 2 && parts.Count() != 4)
                {
                    return false;
                }
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    if (!LKT::StringUtil::TryParseFloat(LKT::StringUtil::Trim(parts[i]), values[i]))
                    {
                        return false;
                    }
                }
                if (parts.Count() == 1)
                {
                    collapse->SetContentPadding(Thickness{values[0]});
                }
                else if (parts.Count() == 2)
                {
                    collapse->SetContentPadding({values[0], values[1], values[0], values[1]});
                }
                else
                {
                    collapse->SetContentPadding({values[0], values[1], values[2], values[3]});
                }
                return true;
            }
            if (Equal(property, L"Accordion") && Boolean(value, boolean))
            {
                collapse->SetAccordion(boolean);
                return true;
            }
            if (Equal(property, L"Ghost") && Boolean(value, boolean))
            {
                collapse->SetGhost(boolean);
                return true;
            }
            if (Equal(property, L"Bordered") && Boolean(value, boolean))
            {
                collapse->SetBordered(boolean);
                return true;
            }
            if (Equal(property, L"AnimationEnabled") && Boolean(value, boolean))
            {
                collapse->SetAnimationEnabled(boolean);
                return true;
            }
            if (Equal(property, L"HeaderHeight") && LKT::StringUtil::TryParseFloat(value, number))
            {
                collapse->SetHeaderHeight(number);
                return true;
            }
            if (Equal(property, L"ItemSpacing") && LKT::StringUtil::TryParseFloat(value, number))
            {
                collapse->SetItemSpacing(number);
                return true;
            }
            if (Equal(property, L"AnimationDuration") && LKT::StringUtil::TryParseInt(value, integer) && integer >= 0)
            {
                collapse->SetAnimationDuration(static_cast<unsigned int>(integer));
                return true;
            }
        }
        if (ProgressBar* progress = dynamic_cast<ProgressBar*>(&element))
        {
            if (Equal(property, L"Type") || Equal(property, L"ProgressType"))
            {
                if (Equal(value, L"Line"))
                    progress->SetProgressType(ProgressBarType::Line);
                else if (Equal(value, L"Circle"))
                    progress->SetProgressType(ProgressBarType::Circle);
                else if (Equal(value, L"Dashboard") || Equal(value, L"SemiCircle"))
                {
                    progress->SetProgressType(ProgressBarType::Dashboard);
                    if (Equal(value, L"SemiCircle"))
                        progress->SetGapDegree(180.0f);
                }
                else
                    return false;
                return true;
            }
            if (Equal(property, L"Steps") && LKT::StringUtil::TryParseInt(value, integer) && integer >= 0)
            {
                progress->SetSteps(static_cast<unsigned int>(integer));
                return true;
            }
            if (Equal(property, L"AnimationDuration") && LKT::StringUtil::TryParseInt(value, integer) && integer >= 0)
            {
                progress->SetAnimationDuration(static_cast<unsigned int>(integer));
                return true;
            }
            if (Boolean(value, boolean))
            {
                if (Equal(property, L"AnimationEnabled"))
                {
                    progress->SetAnimationEnabled(boolean);
                    return true;
                }
                if (Equal(property, L"ShowInfo") || Equal(property, L"ShowValue"))
                {
                    progress->SetShowValue(boolean);
                    return true;
                }
                if (Equal(property, L"RoundCaps"))
                {
                    progress->SetRoundCaps(boolean);
                    return true;
                }
            }
            if (LKT::StringUtil::TryParseFloat(value, number))
            {
                if (Equal(property, L"StepGap"))
                {
                    progress->SetStepGap(number);
                    return true;
                }
                if (Equal(property, L"StrokeWidth"))
                {
                    progress->SetStrokeWidth(number);
                    return true;
                }
                if (Equal(property, L"GapDegree"))
                {
                    progress->SetGapDegree(number);
                    return true;
                }
            }
            if (Equal(property, L"GapPlacement"))
            {
                if (Equal(value, L"Bottom"))
                    progress->SetGapPlacement(ProgressGapPlacement::Bottom);
                else if (Equal(value, L"Top"))
                    progress->SetGapPlacement(ProgressGapPlacement::Top);
                else if (Equal(value, L"Left") || Equal(value, L"Start"))
                    progress->SetGapPlacement(ProgressGapPlacement::Left);
                else if (Equal(value, L"Right") || Equal(value, L"End"))
                    progress->SetGapPlacement(ProgressGapPlacement::Right);
                else
                    return false;
                return true;
            }
            if (Equal(property, L"Status"))
            {
                if (Equal(value, L"Normal"))
                    progress->SetStatus(ProgressStatus::Normal);
                else if (Equal(value, L"Success"))
                    progress->SetStatus(ProgressStatus::Success);
                else if (Equal(value, L"Exception") || Equal(value, L"Error"))
                    progress->SetStatus(ProgressStatus::Exception);
                else
                    return false;
                return true;
            }
            if (Equal(property, L"TrackColor") || Equal(property, L"RailColor") ||
                Equal(property, L"TrailColor") || Equal(property, L"StrokeColor"))
            {
                Color color{};
                if (!Color::TryParse(value, color))
                    return false;
                if (Equal(property, L"StrokeColor"))
                    progress->SetForeground(color);
                else
                    progress->SetTrackColor(color);
                return true;
            }
        }
        if (TextBlock* text = dynamic_cast<TextBlock*>(&element))
        {
            if (Equal(property, L"Mode") && Equal(value, L"Divider"))
            {
                text->SetMode(TextBlockMode::Divider);
                return true;
            }
            if (Boolean(value, boolean))
            {
                if (Equal(property, L"Ellipsis"))
                {
                    text->SetEllipsis(boolean);
                    return true;
                }
                if (Equal(property, L"Expandable"))
                {
                    text->SetExpandable(boolean);
                    return true;
                }
                if (Equal(property, L"Expanded"))
                {
                    text->SetExpanded(boolean);
                    return true;
                }
                if (Equal(property, L"Copyable"))
                {
                    text->SetCopyable(boolean);
                    return true;
                }
            }
            if (Equal(property, L"EllipsisRows") && LKT::StringUtil::TryParseInt(value, integer) && integer > 0)
            {
                text->SetEllipsisRows(static_cast<unsigned int>(integer));
                return true;
            }
            if (Equal(property, L"ExpandText"))
            {
                text->SetExpandText(value);
                return true;
            }
            if (Equal(property, L"CollapseText"))
            {
                text->SetCollapseText(value);
                return true;
            }
            if (Equal(property, L"DividerOrientation"))
            {
                if (!Equal(value, L"Horizontal") && !Equal(value, L"Vertical"))
                    return false;
                text->SetDividerOrientation(Equal(value, L"Horizontal") ?
                    DividerOrientation::Horizontal : DividerOrientation::Vertical);
                return true;
            }
            if (Equal(property, L"TitlePlacement"))
            {
                if (Equal(value, L"Start") || Equal(value, L"Left"))
                    text->SetTitlePlacement(DividerTitlePlacement::Start);
                else if (Equal(value, L"End") || Equal(value, L"Right"))
                    text->SetTitlePlacement(DividerTitlePlacement::End);
                else if (Equal(value, L"Center"))
                    text->SetTitlePlacement(DividerTitlePlacement::Center);
                else
                    return false;
                return true;
            }
            if (Equal(property, L"DividerVariant"))
            {
                if (Equal(value, L"Solid"))
                    text->SetDividerStyle(StrokeStyle::Solid);
                else if (Equal(value, L"Dashed") || Equal(value, L"Dash"))
                    text->SetDividerStyle(StrokeStyle::Dash);
                else if (Equal(value, L"Dotted") || Equal(value, L"Dot"))
                    text->SetDividerStyle(StrokeStyle::Dot);
                else
                    return false;
                return true;
            }
            if (Equal(property, L"DividerThickness") && LKT::StringUtil::TryParseFloat(value, number))
            {
                text->SetDividerThickness(number);
                return true;
            }
            if (Equal(property, L"DividerTitleGap") && LKT::StringUtil::TryParseFloat(value, number))
            {
                text->SetDividerTitleGap(number);
                return true;
            }
            if (Equal(property, L"DividerColor"))
            {
                Color color{};
                if (!Color::TryParse(value, color))
                    return false;
                text->SetDividerColor(color);
                return true;
            }
        }
        if (Button* button = dynamic_cast<Button*>(&element))
        {
            if (Equal(property, L"Split") && Boolean(value, boolean))
            {
                button->SetSplit(boolean);
                return true;
            }
            if (Equal(property, L"SplitEnabled") && Boolean(value, boolean))
            {
                button->SetSplitEnabled(boolean);
                return true;
            }
            if (Equal(property, L"SplitIcon"))
            {
                button->SetSplitIcon(value);
                return true;
            }
            if (Equal(property, L"SplitWidth") && LKT::StringUtil::TryParseFloat(value, number))
            {
                button->SetSplitWidth(number);
                return true;
            }
        }
        if (Badge* badge = dynamic_cast<Badge*>(&element))
        {
            if (Equal(property, L"Mode"))
            {
                if (Equal(value, L"Ribbon"))
                    badge->SetMode(BadgeMode::Ribbon);
                else if (Equal(value, L"Standard"))
                    badge->SetMode(BadgeMode::Standard);
                else
                    return false;
                return true;
            }
            if (LKT::StringUtil::TryParseFloat(value, number))
            {
                if (Equal(property, L"RibbonInset"))
                {
                    badge->SetRibbonInset(number);
                    return true;
                }
                if (Equal(property, L"RibbonOverhang"))
                {
                    badge->SetRibbonOverhang(number);
                    return true;
                }
                if (Equal(property, L"RibbonHeight"))
                {
                    badge->SetRibbonHeight(number);
                    return true;
                }
            }

            if (Equal(property, L"TargetName") || Equal(property, L"PlacementTarget"))
            {
                badge->SetTargetName(value);
                return true;
            }
            if (Equal(property, L"Count") && LKT::StringUtil::TryParseInt(value, integer))
            {
                badge->SetCount(integer);
                return true;
            }
            if (Equal(property, L"OverflowCount") && LKT::StringUtil::TryParseInt(value, integer))
            {
                badge->SetOverflowCount(integer);
                return true;
            }
            if (Equal(property, L"Text"))
            {
                badge->SetText(value);
                return true;
            }
            if (Equal(property, L"Placement"))
            {
                if (Equal(value, L"TopRight"))
                    badge->SetPlacement(BadgePlacement::TopRight);
                else if (Equal(value, L"TopLeft"))
                    badge->SetPlacement(BadgePlacement::TopLeft);
                else if (Equal(value, L"BottomRight"))
                    badge->SetPlacement(BadgePlacement::BottomRight);
                else if (Equal(value, L"BottomLeft"))
                    badge->SetPlacement(BadgePlacement::BottomLeft);
                else
                    return false;
                return true;
            }
            if (Equal(property, L"Status"))
            {
                if (Equal(value, L"Default"))
                    badge->SetStatus(BadgeStatus::Default);
                else if (Equal(value, L"Success"))
                    badge->SetStatus(BadgeStatus::Success);
                else if (Equal(value, L"Processing"))
                    badge->SetStatus(BadgeStatus::Processing);
                else if (Equal(value, L"Error"))
                    badge->SetStatus(BadgeStatus::Error);
                else if (Equal(value, L"Warning"))
                    badge->SetStatus(BadgeStatus::Warning);
                else
                    return false;
                return true;
            }
            if (Equal(property, L"BadgeColor") || Equal(property, L"Color"))
            {
                Color color{};
                if (!Color::TryParse(value, color))
                    return false;
                badge->SetBadgeColor(color);
                return true;
            }
            if (Boolean(value, boolean))
            {
                if (Equal(property, L"Dot"))
                {
                    badge->SetDot(boolean);
                    return true;
                }
                if (Equal(property, L"ShowZero"))
                {
                    badge->SetShowZero(boolean);
                    return true;
                }
                if (Equal(property, L"Small"))
                {
                    badge->SetSmall(boolean);
                    return true;
                }
                if (Equal(property, L"BadgeVisible"))
                {
                    badge->SetBadgeVisible(boolean);
                    return true;
                }
            }
            if (Equal(property, L"OffsetX") && LKT::StringUtil::TryParseFloat(value, number))
            {
                badge->SetOffset({number, badge->Offset().y});
                return true;
            }
            if (Equal(property, L"OffsetY") && LKT::StringUtil::TryParseFloat(value, number))
            {
                badge->SetOffset({badge->Offset().x, number});
                return true;
            }
        }
        if (FloatPanel* panel = dynamic_cast<FloatPanel*>(&element))
        {
            if (Equal(property, L"PlacementTarget") || Equal(property, L"TargetName"))
            {
                panel->SetPlacementTargetName(value);
                return true;
            }
        }

        return false;
    }

    bool GetComponentExtensionProperty(const UIElement& element, const LKT::String& property, LKT::String& value)
    {
        if (const Collapse* collapse = dynamic_cast<const Collapse*>(&element))
        {
            if (Equal(property, L"ActiveKeys") || Equal(property, L"ActiveKey"))
            {
                value = collapse->ActiveKeys();
                return true;
            }
            if (Equal(property, L"Accordion"))
            {
                value = collapse->Accordion() ? L"True" : L"False";
                return true;
            }
        }
        if (const CollapseItem* item = dynamic_cast<const CollapseItem*>(&element))
        {
            if (Equal(property, L"IsExpanded"))
            {
                value = item->IsExpanded() ? L"True" : L"False";
                return true;
            }
            if (Equal(property, L"Key"))
            {
                value = item->Key();
                return true;
            }
            if (Equal(property, L"Header") || Equal(property, L"Label"))
            {
                value = item->Header();
                return true;
            }
        }

        if (const ProgressBar* progress = dynamic_cast<const ProgressBar*>(&element))
        {
            if (Equal(property, L"Type") || Equal(property, L"ProgressType"))
                value = progress->ProgressType() == ProgressBarType::Line ? L"Line" :
                        (progress->ProgressType() == ProgressBarType::Circle ? L"Circle" : L"Dashboard");
            else if (Equal(property, L"Steps"))
                value = Number(progress->Steps());
            else if (Equal(property, L"StepGap"))
                value = Number(progress->StepGap());
            else if (Equal(property, L"StrokeWidth"))
                value = Number(progress->StrokeWidth());
            else if (Equal(property, L"GapDegree"))
                value = Number(progress->GapDegree());
            else if (Equal(property, L"AnimationEnabled"))
                value = progress->AnimationEnabled() ? L"True" : L"False";
            else if (Equal(property, L"AnimationDuration"))
                value = Number(progress->AnimationDuration());
            else if (Equal(property, L"DisplayedValue"))
                value = Number(progress->DisplayedValue());
            else if (Equal(property, L"ShowInfo") || Equal(property, L"ShowValue"))
                value = progress->ShowValue() ? L"True" : L"False";
            else
                return false;
            return true;
        }
        if (const TextBlock* text = dynamic_cast<const TextBlock*>(&element))
        {
            if (Equal(property, L"Mode") && text->Mode() == TextBlockMode::Divider)
                value = L"Divider";
            else if (Equal(property, L"Ellipsis"))
                value = text->Ellipsis() ? L"True" : L"False";
            else if (Equal(property, L"EllipsisRows"))
                value = Number(text->EllipsisRows());
            else if (Equal(property, L"Expanded"))
                value = text->Expanded() ? L"True" : L"False";
            else if (Equal(property, L"Expandable"))
                value = text->Expandable() ? L"True" : L"False";
            else if (Equal(property, L"Copyable"))
                value = text->Copyable() ? L"True" : L"False";
            else
                return false;
            return true;
        }
        if (const Badge* badge = dynamic_cast<const Badge*>(&element))
        {
            if (Equal(property, L"Mode"))
                value = badge->Mode() == BadgeMode::Ribbon ? L"Ribbon" : L"Standard";
            else if (Equal(property, L"RibbonInset"))
                value = Number(badge->RibbonInset());
            else if (Equal(property, L"RibbonOverhang"))
                value = Number(badge->RibbonOverhang());
            else if (Equal(property, L"RibbonHeight"))
                value = Number(badge->RibbonHeight());
            else if (Equal(property, L"Count"))
                value = Number(badge->Count());
            else if (Equal(property, L"Text"))
                value = badge->Text();
            else if (Equal(property, L"TargetName") || Equal(property, L"PlacementTarget"))
                value = badge->TargetName();
            else if (Equal(property, L"Dot"))
                value = badge->Dot() ? L"True" : L"False";
            else if (Equal(property, L"ShowZero"))
                value = badge->ShowZero() ? L"True" : L"False";
            else if (Equal(property, L"OverflowCount"))
                value = Number(badge->OverflowCount());
            else if (Equal(property, L"BadgeVisible"))
                value = badge->BadgeVisible() ? L"True" : L"False";
            else
                return false;
            return true;
        }
        if (const Button* button = dynamic_cast<const Button*>(&element))
        {
            if (Equal(property, L"Split"))
                value = button->Split() ? L"True" : L"False";
            else if (Equal(property, L"SplitIcon"))
                value = button->SplitIcon();
            else if (Equal(property, L"SplitWidth"))
                value = Number(button->SplitWidth());
            else if (Equal(property, L"SplitEnabled"))
                value = button->SplitEnabled() ? L"True" : L"False";
            else
                return false;
            return true;
        }

        if (const FloatPanel* panel = dynamic_cast<const FloatPanel*>(&element))
        {
            if (Equal(property, L"PlacementTarget") || Equal(property, L"TargetName"))
            {
                value = panel->PlacementTargetName();
                return true;
            }
        }
        return false;
    }
}
