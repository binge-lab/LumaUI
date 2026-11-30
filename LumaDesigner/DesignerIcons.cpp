#include "DesignerIcons.h"
#include <wchar.h>

namespace
{
    struct Entry
    {
        const wchar_t* tag;
        const wchar_t* icon;
    };
    const Entry Entries[] = {
        {L"Theme", L"ControlTheme"},
        {L"TextBlock", L"ControlTextBlock"},
        {L"Button", L"ControlButton"},
        {L"Icon", L"ControlIcon"},
        {L"Image", L"ControlImage"},
        {L"FloatPanel", L"ControlFloatPanel"},
        {L"CheckBox", L"ControlCheckBox"},
        {L"RadioButton", L"ControlRadioButton"},
        {L"ToggleSwitch", L"ControlToggleSwitch"},
        {L"TextBox", L"ControlTextBox"},
        {L"ComboBox", L"ControlComboBox"},
        {L"Suggestions", L"ControlSuggestions"},
        {L"ColorPicker", L"ControlColorPicker"},
        {L"DatePicker", L"ControlDatePicker"},
        {L"Focus", L"ControlFocus"},
        {L"ListView", L"ControlListView"},
        {L"TreeView", L"ControlTreeView"},
        {L"Slider", L"ControlSlider"},
        {L"ProgressBar", L"ControlProgressBar"},
        {L"ScrollViewer", L"ControlScrollViewer"},
        {L"Border", L"ControlBorder"},
        {L"GroupBox", L"ControlGroupBox"},
        {L"Splitter", L"ControlSplitter"},
        {L"Grid", L"ControlGrid"},
        {L"DockManager", L"ControlDockManager"},
        {L"Map", L"ControlMap"},
        {L"Watermark", L"ControlWatermark"},
        {L"Anchor", L"ControlAnchor"},
        {L"Breadcrumb", L"ControlBreadcrumb"},
        {L"TabControl", L"ControlTabControl"},
        {L"Cursor", L"ControlCursor"},
        {L"Carousel", L"ControlCarousel"},
        {L"Rate", L"ControlRate"},
        {L"Timeline", L"ControlTimeline"},
        {L"DataGrid", L"ControlDataGrid"},
        {L"Navigation", L"ControlNavigation"},
        {L"MenuBar", L"ControlMenuBar"},
        {L"TrayIcon", L"ControlTrayIcon"},
        {L"Page", L"ControlPage"},
        {L"Panel", L"ControlPanel"},
        {L"StackPanel", L"ControlStackPanel"},
        {L"Canvas", L"ControlCanvas"},
        {L"Separator", L"ControlSeparator"},
        {L"SplitterPanel", L"ControlSplitterPanel"},
        {L"RadioGroup", L"ControlRadioGroup"},
        {L"TabItem", L"ControlTabItem"},
        {L"AnchorItem", L"ControlAnchorItem"},
        {L"TimelineItem", L"ControlTimelineItem"},
        {L"DockPane", L"ControlDockPane"},
        {L"PopupMenu", L"ControlPopupMenu"},
        {L"ToggleButton", L"ControlToggleButton"},
        {L"ToolTip", L"ControlToolTip"},
        {L"NavigationItem", L"ControlNavigationItem"},
        {L"Window", L"ControlWindow"},
        {L"Badge", L"ControlBadge"},
        {L"Collapse", L"ControlCollapse"},
        {L"CollapseItem", L"ControlCollapseItem"},
        {L"Drawer", L"ControlDrawer"},
        {L"WrapPanel", L"ControlWrapPanel"},
    };
}

const wchar_t* DesignerIcons::ForTag(const LKT::String& tag) noexcept
{
    for (const Entry& entry : Entries)
    {
        if (tag == entry.tag)
            return entry.icon;
    }
    if (tag == L"ImageControl")
        return L"ControlImage";
    if (tag == L"NavigationSubMenu")
        return L"ControlNavigationItem";
    if (tag == L"NavigationGroup")
        return L"ControlGroupBox";
    if (tag == L"Window.Resources" || tag == L"ResourceDictionary")
        return L"ControlTheme";
    if (tag == L"Window.Caption")
        return L"ControlPage";
    if (tag == L"Window.FloatPanels")
        return L"ControlFloatPanel";
    if (tag == L"Window.Badges")
        return L"ControlBadge";
    if (tag == L"Window.Animations")
        return L"ControlProgressBar";
    if (tag == L"TextBlock.Actions")
        return L"ControlButton";
    return L"ControlPage";
}

const wchar_t* DesignerIcons::ForCategory(const LKT::String& category) noexcept
{
    if (category == L"布局容器")
        return L"ControlGrid";
    if (category == L"文本与按钮")
        return L"ControlButton";
    if (category == L"输入与选择")
        return L"ControlTextBox";
    if (category == L"数据展示")
        return L"ControlDataGrid";
    if (category == L"导航与复合")
        return L"ControlNavigation";
    if (category == L"浮层")
        return L"ControlFloatPanel";
    return L"Folder";
}
