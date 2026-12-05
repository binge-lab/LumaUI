#include <LumaUI/LumaUI.h>
#include <LumaKit/LumaKit.h>
#include "MapDemoData.h"
#include "GalleryNavigation.h"
#include "ReadmeCapture.h"
#include "TextBlockDemo.h"
#include "FloatConfirmationDemo.h"
#include "FloatingFeedbackDemo.h"
#include "InputFormatDemo.h"
#include "MaskedInputDemo.h"
#include "InputEditingDemo.h"
#include "CodeEditingDemo.h"
#include "MenuPlacementDemo.h"
#include "NavigationDemo.h"
#include "FloatPanelDemo.h"
#include "ComponentUpgradeDemo.h"
#include "ProgressBarDemo.h"
#include "CollapseDrawerDemo.h"
#include "resource.h"
#include "DataEventsDemo.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <wchar.h>

namespace
{
    struct DemoContext
    {
        LUI::Window* window = nullptr;
        LUI::Icon* captionSystemMenu = nullptr;
        LUI::Grid* captionLayout = nullptr;
        LUI::TextBlock* captionTitle = nullptr;
        LUI::Button* captionAbout = nullptr;
        LUI::Button* captionMinimize = nullptr;
        LUI::Button* captionMaximize = nullptr;
        LUI::Button* captionClose = nullptr;
        LUI::FloatPanel* captionAboutDialog = nullptr;
        LUI::TextBox* nameBox = nullptr;
        LUI::TextBox* projectBox = nullptr;
        LUI::TextBlock* statusText = nullptr;
        LUI::ComboBox* themeCombo = nullptr;
        LUI::ListView* virtualList100k = nullptr;
        LUI::ListView* groupedListDemo = nullptr;
        LUI::ListView* listViewDemo = nullptr;
        LUI::TextBlock* listViewStatus = nullptr;
        LUI::ListView* customRowsList = nullptr;
        LUI::ListView* loadMoreList = nullptr;
        LUI::TextBlock* loadMoreStatus = nullptr;
        bool markedRows[30]{};
        LUI::TreeView* projectTree = nullptr;
        LUI::TreeView* virtualTreeMillion = nullptr;
        LUI::TextBlock* virtualTreeInfo = nullptr;
        LUI::DataGrid* virtualGrid = nullptr;
        LUI::TextBlock* virtualGridInfo = nullptr;
        LUI::TextBox* inputSearch = nullptr;
        LUI::TextBlock* inputSearchStatus = nullptr;
        LUI::TextBox* numberDemo = nullptr;
        LUI::TextBlock* numberDemoStatus = nullptr;
        LUI::Breadcrumb* demoBreadcrumb = nullptr;
        LUI::TextBlock* breadcrumbStatus = nullptr;
        LUI::TextBlock* themeStatus = nullptr;
        LUI::TextBlock* frostStatus = nullptr;
        LUI::TextBlock* frostModeStatus = nullptr;
        LUI::TextBlock* tabHoverStatus = nullptr;
        LUI::TabControl* hoverDemoTabs = nullptr;
        LUI::TabControl* editableTabs = nullptr;
        LUI::TabControl* transparentEditableTabs = nullptr;
        LUI::TrayIcon* tray = nullptr;
        LUI::TextBlock* trayStatus = nullptr;
        HANDLE workerThread = nullptr;
    };

    enum DemoMenuCommand : unsigned int
    {
        MenuNewDemo = 1001,
        MenuRefresh = 1002,
        MenuClose = 1009,
        MenuShowStatus = 1101,
        MenuThemeDark = 1201,
        MenuThemeLight = 1202,
        MenuThemeOcean = 1203,
        MenuThemeNeon = 1204,
        MenuThemeCrimson = 1205,
        MenuThemeTeal = 1206,
        MenuThemeSunset = 1207,
        MenuThemeOrchid = 1208,
        MenuThemeSolar = 1209,
        MenuThemePearl = 1210,
        MenuDiagnosticsRendering = 1301,
        MenuDiagnosticsInput = 1302,
        MenuDiagnosticsLayout = 1303,
        MenuAbout = 1401
    };

    class VirtualDemoSource final : public LUI::IDataGridSource
    {
    public:
        int RowCount() const noexcept override
        {
            return 100000;
        }

        bool GetCellText(int row, int column, LKT::String& text) const override
        {
            wchar_t buffer[192]{};
            switch (column)
            {
                case 0:
                    ::wsprintfW(buffer, L"%06d", row + 1);
                    break;
                case 1:
                    ::wsprintfW(buffer, L"Record %d", row + 1);
                    break;
                case 2:
                {
                    static const wchar_t* departments[] = {
                        L"Engineering", L"Design", L"Operations", L"Quality", L"Sales", L"Support"};
                    ::lstrcpynW(buffer, departments[row % 6], 192);
                    break;
                }
                case 3:
                    ::lstrcpynW(buffer, (row % 7 == 0) ? L"Review" : ((row % 3 == 0) ? L"Pending" : L"Active"), 192);
                    break;
                case 4:
                    ::wsprintfW(buffer, L"%d", 60 + (row * 17) % 41);
                    break;
                case 5:
                    ::wsprintfW(
                        buffer, L"Virtualized row %d - cell text is requested only when this row is visible.", row + 1);
                    break;
                default:
                    return false;
            }
            text = buffer;
            return true;
        }
    };

    class VirtualTreeDemoSource final : public LUI::ITreeViewSource
    {
    public:
        int NodeCount() const noexcept override
        {
            return 1000000;
        }

        int ParentIndex(int nodeIndex) const noexcept override
        {
            if (nodeIndex < 0 || nodeIndex >= NodeCount())
                return -1;
            const int offset = nodeIndex % 1000;
            return offset == 0 ? -1 : nodeIndex - offset;
        }

        bool HasChildren(int nodeIndex) const noexcept override
        {
            return nodeIndex >= 0 && nodeIndex < NodeCount() && (nodeIndex % 1000) == 0;
        }

        bool GetNodeText(int nodeIndex, LKT::String& text) const override
        {
            if (nodeIndex < 0 || nodeIndex >= NodeCount())
                return false;
            wchar_t buffer[128]{};
            if ((nodeIndex % 1000) == 0)
                swprintf_s(
                    buffer, 128, L"Group %04d  ·  nodes %d-%d", nodeIndex / 1000 + 1, nodeIndex + 1, nodeIndex + 1000);
            else
                swprintf_s(buffer, 128, L"Virtual node %07d", nodeIndex + 1);
            text = buffer;
            return true;
        }
    };

    class ListViewDemoSource final : public LUI::IListViewSource
    {
    public:
        int ItemCount() const noexcept override
        {
            return 240;
        }

        static int SizeValue(int itemIndex) noexcept
        {
            return 12 + (itemIndex * 97) % 4096;
        }

        bool GetItemText(int itemIndex, int subItem, LKT::String& text) const override
        {
            if (itemIndex < 0 || itemIndex >= ItemCount())
                return false;
            static const wchar_t* categories[] = {L"Documents", L"Images", L"Source", L"Archives"};
            wchar_t buffer[192]{};
            switch (subItem)
            {
                case 0:
                    swprintf_s(buffer, 192, L"Project item %03d", itemIndex + 1);
                    break;
                case 1:
                    ::lstrcpynW(buffer, categories[itemIndex % 4], 192);
                    break;
                case 2:
                    swprintf_s(buffer, 192, L"%d KB", SizeValue(itemIndex));
                    break;
                case 3:
                    swprintf_s(buffer,
                               192,
                               L"2026-10-%02d  %02d:%02d",
                               1 + itemIndex % 28,
                               8 + itemIndex % 10,
                               (itemIndex * 7) % 60);
                    break;
                default:
                    return false;
            }
            text = buffer;
            return true;
        }

        bool GetItemIcon(int itemIndex, LKT::String& iconName) const override
        {
            static const wchar_t* icons[] = {L"File", L"Palette", L"Code", L"Download"};
            if (itemIndex < 0 || itemIndex >= ItemCount())
                return false;
            iconName = icons[itemIndex % 4];
            return true;
        }

        bool GetItemDescription(int itemIndex, LKT::String& text) const override
        {
            if (itemIndex < 0 || itemIndex >= ItemCount())
                return false;
            wchar_t buffer[256]{};
            swprintf_s(
                buffer,
                256,
                L"Source-backed ListView item %d. The same data is rendered through Icon, List, Details, Tile and Content views.",
                itemIndex + 1);
            text = buffer;
            return true;
        }
    };

    int CompareListViewItems(LUI::ListView& sender, int leftItem, int rightItem, void* context)
    {
        ListViewDemoSource* source = static_cast<ListViewDemoSource*>(context);
        if (!source)
            return leftItem - rightItem;
        if (sender.SortColumn() == 2)
        {
            const int left = ListViewDemoSource::SizeValue(leftItem);
            const int right = ListViewDemoSource::SizeValue(rightItem);
            return left < right ? -1 : (left > right ? 1 : 0);
        }
        LKT::String leftText;
        LKT::String rightText;
        source->GetItemText(leftItem, sender.SortColumn(), leftText);
        source->GetItemText(rightItem, sender.SortColumn(), rightText);
        return leftText.Compare(rightText);
    }

    bool GroupListViewItems(LUI::ListView&, int itemIndex, LKT::String& groupKey, void* context)
    {
        ListViewDemoSource* source = static_cast<ListViewDemoSource*>(context);
        return source && source->GetItemText(itemIndex, 1, groupKey);
    }

    void SetStatus(DemoContext* demo, const wchar_t* text)
    {
        if (demo && demo->statusText)
            demo->statusText->SetText(text);
    }

    void ShowAbout(DemoContext* demo)
    {
        if (demo && demo->captionAboutDialog)
            demo->captionAboutDialog->Open();
    }

    void UpdateCaptionActionVisuals(LUI::Window& window, LUI::Button* maximize, LUI::Button* close)
    {
        if (maximize)
        {
            const bool restoredAction = window.IsWindowMaximized();
            const wchar_t* icon = restoredAction ? L"WindowRestore" : L"WindowMaximize";
            const wchar_t* tooltip = restoredAction ? L"Restore" : L"Maximize";
            if (maximize->IconName() != icon)
                maximize->SetIcon(icon);
            if (maximize->ToolTipText() != tooltip)
                maximize->SetToolTip(tooltip);
        }
        if (close)
        {
            // Normal Back stays transparent. Button resolves a readable icon
            // against these themed states without a fixed Foreground override.
            LUI::Color hover = window.ThemeColorValue(LUI::ThemeColorRole::Danger);
            LUI::Color pressed = hover;
            hover.a = 0.90f;
            pressed.a = 1.0f;
            const LUI::Color currentHover = close->HoverBackColor();
            const LUI::Color currentPressed = close->PressedBackColor();
            if (currentHover.r != hover.r || currentHover.g != hover.g ||
                currentHover.b != hover.b || currentHover.a != hover.a)
                close->SetHoverBackColor(hover);
            if (currentPressed.r != pressed.r || currentPressed.g != pressed.g ||
                currentPressed.b != pressed.b || currentPressed.a != pressed.a)
                close->SetPressedBackColor(pressed);
        }
    }

    void UpdateCaptionActionLayout(float availableWidth, LUI::Grid* layout,
                                   LUI::Button* about, LUI::Button* minimize,
                                   LUI::Button* maximize, LUI::Button* close)
    {
        if (!layout)
            return;
        const float preferredSideWidth = 46.0f * 4.0f;
        // Before the first Arrange there may not be a usable caption width.
        const float width = availableWidth > 0.0f ? availableWidth : preferredSideWidth * 2.0f;
        const float rightWidth = LKT::Min(preferredSideWidth, width);
        const float leftWidth = LKT::Min(preferredSideWidth, LKT::Max(0.0f, width - rightWidth));
        const float buttonWidth = rightWidth / 4.0f;
        LUI::Button* buttons[] = {about, minimize, maximize, close};
        for (LUI::Button* button : buttons)
            if (button && button->Width() != buttonWidth)
                button->SetWidth(buttonWidth);

        // Equal sides center the title when space permits. On narrow windows,
        // reserve the action strip first and shrink all four slots together.
        const LUI::GridLengthArray& current = layout->Columns();
        if (current.Count() != 3 ||
            current[0].unit != LUI::GridUnitType::Pixel || current[0].value != leftWidth ||
            current[1].unit != LUI::GridUnitType::Star || current[1].value != 1.0f ||
            current[2].unit != LUI::GridUnitType::Pixel || current[2].value != rightWidth)
        {
            LUI::GridLengthArray columns;
            if (columns.Add({leftWidth, LUI::GridUnitType::Pixel}) &&
                columns.Add({1.0f, LUI::GridUnitType::Star}) &&
                columns.Add({rightWidth, LUI::GridUnitType::Pixel}))
            {
                layout->SetColumns(columns);
                layout->InvalidateLayout();
            }
        }
    }

    void OnCaptionChanged(LUI::Window& window, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo)
            return;
        if (demo->captionTitle && demo->captionTitle->Text() != window.Title())
            demo->captionTitle->SetText(window.Title());
        UpdateCaptionActionVisuals(window, demo->captionMaximize, demo->captionClose);
        LUI::UIElement* caption = window.CaptionContent();
        UpdateCaptionActionLayout(caption ? caption->Bounds().width : 0.0f, demo->captionLayout,
                                  demo->captionAbout, demo->captionMinimize,
                                  demo->captionMaximize, demo->captionClose);
    }

    void OnCaptionMenu(LUI::Icon& sender, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        LUI::Window* window = sender.OwningWindow();
        if (!demo || !window || demo->window != window)
            return;
        const LUI::Rect bounds = sender.Bounds();
        // All Window-menu entry points use the same LumaUI PopupMenu presenter.
        window->ShowSystemMenu({bounds.x, bounds.y + bounds.height + 1.0f}, &sender);
    }

    void OnCaptionAbout(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ShowAbout(static_cast<DemoContext*>(context));
    }

    void OnCaptionMinimize(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->window)
            demo->window->Minimize();
    }

    void OnCaptionMaximize(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        if (demo->window->IsWindowMaximized())
            demo->window->Restore();
        else
            demo->window->Maximize();
    }

    void OnCaptionClose(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->window)
            demo->window->Close();
    }

    void OnCaptionAboutClose(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->captionAboutDialog)
            demo->captionAboutDialog->Close();
    }

    void ConfigureCaptionAction(LUI::Button* button, LUI::Button::ClickHandler handler, DemoContext* context)
    {
        if (!button)
            return;
        button->SetClickHandler(handler, context);
        button->SetFocusable(false);
        button->SetIsTabStop(false);
    }

    void InitializeCaption(DemoContext& demo)
    {
        if (!demo.window)
            return;
        LUI::Window& window = *demo.window;
        demo.captionSystemMenu = dynamic_cast<LUI::Icon*>(window.FindName(L"captionSystemMenu"));
        demo.captionLayout = dynamic_cast<LUI::Grid*>(window.FindName(L"captionLayout"));
        demo.captionTitle = dynamic_cast<LUI::TextBlock*>(window.FindName(L"captionTitle"));
        demo.captionAbout = dynamic_cast<LUI::Button*>(window.FindName(L"captionAbout"));
        demo.captionMinimize = dynamic_cast<LUI::Button*>(window.FindName(L"captionMinimize"));
        demo.captionMaximize = dynamic_cast<LUI::Button*>(window.FindName(L"captionMaximize"));
        demo.captionClose = dynamic_cast<LUI::Button*>(window.FindName(L"captionClose"));
        demo.captionAboutDialog = dynamic_cast<LUI::FloatPanel*>(window.FindName(L"captionAboutDialog"));
        if (demo.captionSystemMenu)
        {
            demo.captionSystemMenu->SetClickHandler(&OnCaptionMenu, &demo);
            demo.captionSystemMenu->SetFocusable(false);
            demo.captionSystemMenu->SetIsTabStop(false);
        }
        ConfigureCaptionAction(demo.captionAbout, &OnCaptionAbout, &demo);
        ConfigureCaptionAction(demo.captionMinimize, &OnCaptionMinimize, &demo);
        ConfigureCaptionAction(demo.captionMaximize, &OnCaptionMaximize, &demo);
        ConfigureCaptionAction(demo.captionClose, &OnCaptionClose, &demo);
        if (LUI::Button* button = dynamic_cast<LUI::Button*>(window.FindName(L"captionAboutClose")))
            button->SetClickHandler(&OnCaptionAboutClose, &demo);
        window.SetCaptionChangedHandler(&OnCaptionChanged, &demo);
        OnCaptionChanged(window, &demo);
    }

    void UninitializeCaption(DemoContext& demo)
    {
        if (!demo.window)
            return;
        LUI::Window& window = *demo.window;
        window.SetCaptionChangedHandler(nullptr);
        if (demo.captionSystemMenu)
        {
            // A pending popup close may outlive the loop. Detaching its owner also
            // prevents the copied menu from calling back into the departing context.
            window.DetachPopupOwner(demo.captionSystemMenu);
            demo.captionSystemMenu->SetClickHandler(nullptr);
        }
        if (demo.captionAbout)
            demo.captionAbout->SetClickHandler(nullptr);
        if (demo.captionMinimize)
            demo.captionMinimize->SetClickHandler(nullptr);
        if (demo.captionMaximize)
            demo.captionMaximize->SetClickHandler(nullptr);
        if (demo.captionClose)
            demo.captionClose->SetClickHandler(nullptr);
        if (LUI::Button* button = dynamic_cast<LUI::Button*>(window.FindName(L"captionAboutClose")))
            button->SetClickHandler(nullptr);
    }

    void UpdateListViewStatus(DemoContext* demo, const wchar_t* prefix)
    {
        if (!demo || !demo->listViewDemo || !demo->listViewStatus)
            return;
        wchar_t buffer[256]{};
        const wchar_t* direction = L"none";
        if (demo->listViewDemo->SortDirection() == LUI::ListViewSortDirection::Ascending)
            direction = L"ascending";
        else if (demo->listViewDemo->SortDirection() == LUI::ListViewSortDirection::Descending)
            direction = L"descending";
        swprintf_s(buffer,
                   256,
                   L"%s · %d items · %d groups · sort column %d %s",
                   prefix ? prefix : L"ListView",
                   demo->listViewDemo->ItemCount(),
                   demo->listViewDemo->GroupCount(),
                   demo->listViewDemo->SortColumn(),
                   direction);
        demo->listViewStatus->SetText(buffer);
    }

    void SetListViewMode(DemoContext* demo, LUI::ListViewMode mode, const wchar_t* label)
    {
        if (!demo || !demo->listViewDemo)
            return;
        demo->listViewDemo->SetViewMode(mode);
        UpdateListViewStatus(demo, label);
    }

    void OnListViewIcon(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        SetListViewMode(static_cast<DemoContext*>(context), LUI::ListViewMode::Icon, L"Icon view");
    }

    void OnListViewList(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        SetListViewMode(static_cast<DemoContext*>(context), LUI::ListViewMode::List, L"List view");
    }

    void OnListViewDetails(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        SetListViewMode(static_cast<DemoContext*>(context), LUI::ListViewMode::Details, L"Details view");
    }

    void OnListViewTile(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        SetListViewMode(static_cast<DemoContext*>(context), LUI::ListViewMode::Tile, L"Tile view");
    }

    void OnListViewContent(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        SetListViewMode(static_cast<DemoContext*>(context), LUI::ListViewMode::Content, L"Content view");
    }

    void OnListViewSortAscending(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->listViewDemo)
        {
            demo->listViewDemo->SetSortDirection(LUI::ListViewSortDirection::Ascending);
            UpdateListViewStatus(demo, L"Custom comparison");
        }
    }

    void OnListViewSortDescending(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->listViewDemo)
        {
            demo->listViewDemo->SetSortDirection(LUI::ListViewSortDirection::Descending);
            UpdateListViewStatus(demo, L"Custom comparison");
        }
    }

    void OnListViewGroupAscending(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->listViewDemo)
        {
            demo->listViewDemo->SetGroupDirection(LUI::ListViewGroupDirection::Ascending);
            UpdateListViewStatus(demo, L"Groups ascending");
        }
    }

    void OnListViewGroupDescending(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->listViewDemo)
        {
            demo->listViewDemo->SetGroupDirection(LUI::ListViewGroupDirection::Descending);
            UpdateListViewStatus(demo, L"Groups descending");
        }
    }

    void OnListViewGroupOff(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->listViewDemo)
        {
            demo->listViewDemo->SetGroupDirection(LUI::ListViewGroupDirection::None);
            UpdateListViewStatus(demo, L"Grouping disabled");
        }
    }

    void OnListViewColumnClick(LUI::ListView&, int, void* context)
    {
        UpdateListViewStatus(static_cast<DemoContext*>(context), L"Details header sort");
    }

    void OnWindowAccelerator(LUI::Window&, unsigned int command, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo)
            return;
        if (command == MenuNewDemo)
            SetStatus(demo, L"Ctrl+N accelerator: New demo command.");
        else if (command == MenuRefresh)
        {
            if (demo->window)
                demo->window->Invalidate();
            SetStatus(demo, L"Ctrl+R accelerator: Window invalidated.");
        }
        else if (command == MenuClose && demo->window)
            demo->window->Close();
    }

    void OnLaunch(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->statusText)
            return;

        const LKT::String name =
            demo->nameBox && !demo->nameBox->Text().IsEmpty() ? demo->nameBox->Text() : LKT::String(L"Developer");
        const LKT::String project = demo->projectBox && !demo->projectBox->Text().IsEmpty()
                                        ? demo->projectBox->Text()
                                        : LKT::String(L"binding mirror");
        LKT::String message(L"Applied: ");
        message.Append(name);
        message.Append(L" · ");
        message.Append(project);
        demo->statusText->SetText(message);
    }

    void OnClose(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->window)
            demo->window->Close();
    }

    void ApplyTheme(DemoContext* demo, LUI::ThemeKind kind, const wchar_t* label)
    {
        if (!demo || !demo->window)
            return;
        demo->window->SetTheme(kind);
        if (demo->themeStatus)
        {
            LKT::String text(L"Current: ");
            text.Append(label);
            demo->themeStatus->SetText(text);
        }
    }

    void OnThemeDark(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::Dark, L"Dark");
    }

    void OnThemeLight(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::Light, L"Light");
    }

    void OnThemeOcean(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::OceanBlue, L"Ocean Blue");
    }

    void OnThemeNeon(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::NeonViolet, L"Neon Violet");
    }

    void OnThemeCrimson(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::CrimsonEmber, L"Crimson Ember");
    }

    void OnThemeTeal(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::MintTeal, L"Mint Teal");
    }

    void OnThemeSunset(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::SunsetSurf, L"Sunset Surf");
    }

    void OnThemeOrchid(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::OrchidHaze, L"Orchid Haze");
    }

    void OnThemeSolar(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::SolarBloom, L"Solar Bloom");
    }

    void OnThemePearl(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        ApplyTheme(static_cast<DemoContext*>(context), LUI::ThemeKind::PearlSilk, L"Pearl Silk");
    }

    void OnFrostEnable(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        demo->window->SetFrostedGlassBlurRadius(18.0f);
        demo->window->ClearFrostedGlassTint();
        demo->window->SetFrostedGlassEnabled(true);
        if (demo->frostStatus)
            demo->frostStatus->SetText(L"Frosted glass: on · refresh on enable, geometry changes or activation");
    }

    void OnFrostRefresh(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        const bool ok = demo->window->RefreshFrostedGlass();
        if (demo->frostStatus)
        {
            if (!ok)
                demo->frostStatus->SetText(L"Frosted glass: capture unavailable");
            else if (demo->window->FrostedGlassWorkerActive())
                demo->frostStatus->SetText(L"Frosted glass: full-quality refresh queued on async worker");
            else if (demo->window->FrostedGlassGpuAccelerated())
                demo->frostStatus->SetText(L"Frosted glass: refreshed · GPU Gaussian + downsample cache");
            else
                demo->frostStatus->SetText(L"Frosted glass: refreshed · CPU box-blur fallback");
        }
    }

    void OnFrostDisable(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        demo->window->SetFrostedGlassEnabled(false);
        if (demo->frostStatus)
            demo->frostStatus->SetText(L"Frosted glass: off");
    }

    void OnFrostSolidMode(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        demo->window->SetFrostedGlassMoveResizeMode(LUI::FrostedGlassMoveResizeMode::SolidColor);
        if (demo->frostModeStatus)
            demo->frostModeStatus->SetText(L"Fallback mode: SolidColor");
    }

    void OnFrostFrameMode(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        demo->window->SetFrostedGlassMoveResizeMode(LUI::FrostedGlassMoveResizeMode::OutlineFrame);
        if (demo->frostModeStatus)
            demo->frostModeStatus->SetText(L"Fallback mode: OutlineFrame");
    }

    void ApplyWorkerResult(void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        SetStatus(demo, L"Worker thread completed. UI update was marshalled safely through Dispatcher::Post().");
    }

    DWORD WINAPI WorkerProc(void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        ::Sleep(650);
        LUI::Application* app = LUI::Application::Current();
        if (app)
            app->GetDispatcher().Post(&ApplyWorkerResult, demo);
        return 0;
    }

    void OnWorker(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo)
            return;
        if (demo->workerThread)
        {
            if (::WaitForSingleObject(demo->workerThread, 0) == WAIT_TIMEOUT)
            {
                SetStatus(demo, L"A worker-thread update is already running.");
                return;
            }
            ::CloseHandle(demo->workerThread);
            demo->workerThread = nullptr;
        }
        SetStatus(demo, L"Background work is running. The worker will not touch UI objects directly...");
        demo->workerThread = ::CreateThread(nullptr, 0, &WorkerProc, demo, 0, nullptr);
        if (!demo->workerThread)
            SetStatus(demo, L"CreateThread failed.");
    }

    void OnInputSearch(LUI::TextBox&, const LKT::String& text, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->inputSearchStatus)
            return;
        LKT::String message(L"Search submitted: ");
        if (text.IsEmpty())
            message.Append(L"(empty query)");
        else
            message.Append(text);
        demo->inputSearchStatus->SetText(message);
    }

    void OnNumberChanged(LUI::TextBox&, double value, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->numberDemoStatus)
            return;
        wchar_t buffer[160]{};
        swprintf_s(
            buffer, 160, L"Value callback: %.3f · numeric TextBox keeps Text and NumberValue synchronized.", value);
        demo->numberDemoStatus->SetText(buffer);
    }

    void OnBreadcrumbSegment(LUI::Breadcrumb&, int index, const LKT::String& path, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->breadcrumbStatus)
            return;
        LKT::String message(L"Segment ");
        wchar_t number[24]{};
        swprintf_s(number, 24, L"%d", index + 1);
        message.Append(number);
        message.Append(L" clicked: ");
        message.Append(path);
        demo->breadcrumbStatus->SetText(message);
    }

    void OnBreadcrumbPathCommitted(LUI::Breadcrumb&, const LKT::String& path, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->breadcrumbStatus)
            return;
        LKT::String message(L"Address committed: ");
        if (path.IsEmpty())
            message.Append(L"(empty)");
        else
            message.Append(path);
        demo->breadcrumbStatus->SetText(message);
    }

    void OnSelectorChanged(LUI::Selector& sender, int, int newIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->statusText)
            return;
        const LKT::String* item = sender.SelectedItem();
        LKT::String message(L"Selection changed: ");
        if (item)
            message.Append(*item);
        else
            message.Append(L"none");
        message.Append(L" (index ");
        wchar_t number[32]{};
        ::wsprintfW(number, L"%d", newIndex);
        message.Append(number);
        message.Append(L")");
        demo->statusText->SetText(message);
    }

    void OnTreeChanged(LUI::TreeView& sender, int, int newIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->statusText || newIndex < 0)
            return;
        LKT::String nodeText;
        if (!sender.GetNodeText(newIndex, nodeText))
            return;
        LKT::String message(L"Tree selection: ");
        message.Append(nodeText);
        demo->statusText->SetText(message);
    }

    void OnVirtualTreeChanged(LUI::TreeView& sender, int, int newIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->virtualTreeInfo)
            return;
        LKT::String nodeText;
        sender.GetNodeText(newIndex, nodeText);
        wchar_t buffer[320]{};
        swprintf_s(buffer,
                   320,
                   L"1,000,000 source nodes · selected %d · realized viewport rows %d · first source index %d",
                   newIndex + 1,
                   sender.RealizedRowCount(),
                   sender.FirstRealizedNodeIndex() + 1);
        LKT::String message(buffer);
        if (!nodeText.IsEmpty())
        {
            message.Append(L" · ");
            message.Append(nodeText);
        }
        demo->virtualTreeInfo->SetText(message);
    }

    void OnDataGridSelection(LUI::DataGrid& grid, int, int newIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->virtualGridInfo)
            return;
        wchar_t buffer[256]{};
        ::wsprintfW(buffer,
                    L"Selected data row: %d / 100000. Realized row UI objects: %u. First realized row: %d.",
                    newIndex + 1,
                    static_cast<unsigned int>(grid.RealizedRowCount()),
                    grid.FirstRealizedDataIndex() + 1);
        demo->virtualGridInfo->SetText(buffer);
    }

    void OnDataGridRowClick(LUI::DataGrid& grid, int rowIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->virtualGridInfo)
            return;
        wchar_t buffer[256]{};
        ::wsprintfW(buffer,
                    L"Row click: %d. Selected: %d. Realized row UI objects: %u.",
                    rowIndex + 1,
                    grid.SelectedIndex() + 1,
                    static_cast<unsigned int>(grid.RealizedRowCount()));
        demo->virtualGridInfo->SetText(buffer);
    }

    void OnDataGridRowDoubleClick(LUI::DataGrid& grid, int rowIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->virtualGridInfo)
            return;
        wchar_t buffer[256]{};
        ::wsprintfW(buffer, L"Row double-click: %d. This is a separate DataGrid event.", rowIndex + 1);
        demo->virtualGridInfo->SetText(buffer);
        (void)grid;
    }

    void OnDataGridHeaderClick(LUI::DataGrid& grid, int columnIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->virtualGridInfo)
            return;
        const LUI::DataGridColumn* column = grid.ColumnAt(static_cast<LKT::usize>(columnIndex));
        LKT::String message(L"Header click: column ");
        wchar_t number[32]{};
        ::wsprintfW(number, L"%d", columnIndex + 1);
        message.Append(number);
        if (column)
        {
            message.Append(L" - ");
            message.Append(column->Header());
        }
        demo->virtualGridInfo->SetText(message);
    }

    void OnDataGridColumnWidth(LUI::DataGrid&, int columnIndex, float oldWidth, float newWidth, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->virtualGridInfo)
            return;
        wchar_t buffer[256]{};
        ::wsprintfW(buffer,
                    L"Column %d resized: %d DIP -> %d DIP.",
                    columnIndex + 1,
                    static_cast<int>(oldWidth + 0.5f),
                    static_cast<int>(newWidth + 0.5f));
        demo->virtualGridInfo->SetText(buffer);
    }

    void OnMenuPopupCommand(unsigned int command, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;

        switch (command)
        {
            case MenuClose:
                demo->window->Close();
                break;
            case MenuNewDemo:
                SetStatus(demo, L"New demo command selected from the hierarchical PopupMenu.");
                break;
            case MenuRefresh:
                demo->window->Invalidate();
                SetStatus(demo, L"Window invalidated from File > Refresh.");
                break;
            case MenuShowStatus:
                SetStatus(demo, L"MenuBar + hierarchical windowless PopupMenu is active.");
                break;
            case MenuThemeDark:
                ApplyTheme(demo, LUI::ThemeKind::Dark, L"Dark");
                break;
            case MenuThemeLight:
                ApplyTheme(demo, LUI::ThemeKind::Light, L"Light");
                break;
            case MenuThemeOcean:
                ApplyTheme(demo, LUI::ThemeKind::OceanBlue, L"Ocean Blue");
                break;
            case MenuThemeNeon:
                ApplyTheme(demo, LUI::ThemeKind::NeonViolet, L"Neon Violet");
                break;
            case MenuThemeCrimson:
                ApplyTheme(demo, LUI::ThemeKind::CrimsonEmber, L"Crimson Ember");
                break;
            case MenuThemeTeal:
                ApplyTheme(demo, LUI::ThemeKind::MintTeal, L"Mint Teal");
                break;
            case MenuThemeSunset:
                ApplyTheme(demo, LUI::ThemeKind::SunsetSurf, L"Sunset Surf");
                break;
            case MenuThemeOrchid:
                ApplyTheme(demo, LUI::ThemeKind::OrchidHaze, L"Orchid Haze");
                break;
            case MenuThemeSolar:
                ApplyTheme(demo, LUI::ThemeKind::SolarBloom, L"Solar Bloom");
                break;
            case MenuThemePearl:
                ApplyTheme(demo, LUI::ThemeKind::PearlSilk, L"Pearl Silk");
                break;
            case MenuDiagnosticsRendering:
                SetStatus(demo, L"Tools > Diagnostics > Rendering selected. Three popup-menu levels are active.");
                break;
            case MenuDiagnosticsInput:
                SetStatus(demo, L"Tools > Diagnostics > Input selected.");
                break;
            case MenuDiagnosticsLayout:
                SetStatus(demo, L"Tools > Diagnostics > Layout selected.");
                break;
            case MenuAbout:
                ShowAbout(demo);
                break;
            default:
                break;
        }
    }

    void OnMenu(LUI::MenuBar& sender, unsigned int id, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;

        LUI::PopupMenu menu;
        switch (id)
        {
            case 100: // File
                menu.AddItem(MenuNewDemo, L"&New demo", L"Plus", L"Ctrl+N");
                menu.AddItem(MenuRefresh, L"&Refresh", L"Refresh", L"Ctrl+R");
                menu.AddSeparator();
                menu.AddItem(MenuClose, L"&Close", L"Close", L"Ctrl+Q");
                break;

            case 101: // Edit
                menu.AddItem(MenuShowStatus, L"&Show status", L"Info");
                menu.AddSeparator();
                menu.AddItem(0, L"Undo (demo)", false);
                menu.AddItem(0, L"Redo (demo)", false);
                break;

            case 102: // View
            {
                LUI::PopupMenu* theme = menu.AddSubMenu(0, L"&Theme", L"Palette");
                if (theme)
                {
                    theme->AddItem(MenuThemeDark, L"&Dark", L"Palette");
                    theme->AddItem(MenuThemeLight, L"&Light", L"Palette");
                    theme->AddSeparator();
                    theme->AddItem(MenuThemeOcean, L"&Ocean Blue", L"Palette");
                    theme->AddItem(MenuThemeNeon, L"&Neon Violet", L"Palette");
                    theme->AddItem(MenuThemeCrimson, L"&Crimson Ember", L"Palette");
                    theme->AddItem(MenuThemeTeal, L"&Mint Teal", L"Palette");
                    theme->AddSeparator();
                    theme->AddItem(MenuThemeSunset, L"&Sunset Surf", L"Palette");
                    theme->AddItem(MenuThemeOrchid, L"Orchid &Haze", L"Palette");
                    theme->AddItem(MenuThemeSolar, L"Solar &Bloom", L"Palette");
                    theme->AddItem(MenuThemePearl, L"&Pearl Silk", L"Palette");
                }
                menu.AddItem(MenuShowStatus, L"Theme &coverage status", L"Info");
                break;
            }

            case 103: // Tools - deliberately demonstrates more than two levels.
            {
                LUI::PopupMenu* diagnostics = menu.AddSubMenu(0, L"&Diagnostics", L"Settings");
                if (diagnostics)
                {
                    LUI::PopupMenu* rendering = diagnostics->AddSubMenu(0, L"&Rendering", L"Eye");
                    if (rendering)
                    {
                        rendering->AddItem(MenuDiagnosticsRendering, L"&Render / theme status", L"Eye");
                        LUI::PopupMenu* advanced = rendering->AddSubMenu(0, L"&Advanced", L"Settings");
                        if (advanced)
                        {
                            advanced->AddItem(MenuDiagnosticsLayout, L"&Layout pass", L"Code");
                            advanced->AddItem(MenuDiagnosticsInput, L"&Input routing", L"Edit");
                        }
                    }
                    diagnostics->AddItem(MenuDiagnosticsInput, L"&Input", L"Edit");
                    diagnostics->AddItem(MenuDiagnosticsLayout, L"&Layout", L"Code");
                }
                menu.AddItem(MenuRefresh, L"&Invalidate window", L"Refresh", L"Ctrl+R");
                break;
            }

            case 104: // Help
                menu.AddItem(MenuAbout, L"&About LumaDemo", L"Info");
                break;

            default:
                menu.AddItem(MenuShowStatus, L"&Show status", L"Info");
                break;
        }

        const LUI::Rect itemBounds = sender.ItemBounds(id);
        menu.Show(
            *demo->window, {itemBounds.x, itemBounds.y + itemBounds.height + 2.0f}, &OnMenuPopupCommand, demo, &sender);
    }

    void OnTrayMenuCommand(LUI::TrayIcon& tray, unsigned int command, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        switch (command)
        {
            case 1:
                ::ShowWindow(demo->window->Handle(), SW_RESTORE);
                ::SetForegroundWindow(demo->window->Handle());
                if (demo->trayStatus)
                    demo->trayStatus->SetText(L"Tray command: Show LumaDemo");
                break;
            case 2:
                tray.StartFlashing(360, 0);
                if (demo->trayStatus)
                    demo->trayStatus->SetText(L"Tray flashing: on (Master Timer driven)");
                break;
            case 3:
                tray.StopFlashing();
                if (demo->trayStatus)
                    demo->trayStatus->SetText(L"Tray flashing: off");
                break;
            case 4:
                tray.ShowBalloon(L"LumaUI v1.20.29", L"TrayIcon notification + context menu + flashing are active.");
                if (demo->trayStatus)
                    demo->trayStatus->SetText(L"Tray notification requested");
                break;
            case 9:
                demo->window->Close();
                break;
            default:
                break;
        }
    }

    void OnTray(LUI::TrayIcon&, unsigned int mouseMessage, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->window)
            return;
        if (mouseMessage == WM_LBUTTONDBLCLK)
        {
            ::ShowWindow(demo->window->Handle(), SW_RESTORE);
            ::SetForegroundWindow(demo->window->Handle());
            if (demo->trayStatus)
                demo->trayStatus->SetText(L"Tray double-click: restored LumaDemo");
        }
    }

    void OnTrayHide(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->window)
        {
            demo->window->Hide();
            if (demo->trayStatus)
                demo->trayStatus->SetText(L"Main window hidden. Double-click or use the tray menu to restore it.");
        }
    }

    void OnTrayFlash(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->tray)
        {
            demo->tray->StartFlashing(360, 0);
            if (demo->trayStatus)
                demo->trayStatus->SetText(L"Tray flashing: on (Master Timer driven)");
        }
    }

    void OnTrayStopFlash(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->tray)
        {
            demo->tray->StopFlashing();
            if (demo->trayStatus)
                demo->trayStatus->SetText(L"Tray flashing: off");
        }
    }

    void OnTrayBalloon(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (demo && demo->tray)
        {
            demo->tray->ShowBalloon(L"LumaUI v1.20.29", L"Notification-area support is active.");
            if (demo->trayStatus)
                demo->trayStatus->SetText(L"Tray notification requested");
        }
    }

    void OnTabHeaderHover(LUI::TabControl& sender, int oldIndex, int newIndex, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->tabHoverStatus)
            return;
        wchar_t buffer[192]{};
        swprintf_s(buffer,
                   192,
                   L"Header hover: %d -> %d | SelectedIndex: %d (hover does not select)",
                   oldIndex,
                   newIndex,
                   sender.SelectedIndex());
        demo->tabHoverStatus->SetText(buffer);
    }

    void OnTabHeaderMenu(LUI::TabControl&, int tabIndex, int menuIndex, const LKT::String& text, void* context)
    {
        DemoContext* demo = static_cast<DemoContext*>(context);
        if (!demo || !demo->tabHoverStatus)
            return;
        wchar_t buffer[256]{};
        swprintf_s(buffer, 256, L"Header menu: tab %d, item %d: %s", tabIndex, menuIndex, text.CStr());
        demo->tabHoverStatus->SetText(buffer);
    }

    LUI::TabItem* OnEditableTabAdd(LUI::TabControl&, void*)
    {
        static int nextTab = 1;
        wchar_t header[64]{};
        swprintf_s(header, 64, L"Document %d", nextTab++);
        LUI::TabItem* item = new LUI::TabItem();
        if (!item)
            return nullptr;
        item->SetHeader(header);
        item->SetIcon(L"ControlTabItem");
        item->SetClosable(true);
        LUI::TextBlock* body = new LUI::TextBlock();
        if (body)
        {
            wchar_t text[128]{};
            swprintf_s(text, 128, L"Dynamically added page: %s", header);
            body->SetText(text);
            body->SetFontSize(20.0f);
            body->SetMargin({24.0f, 24.0f, 24.0f, 24.0f});
            item->AddChild(body);
        }
        return item;
    }

    bool OnEditableTabClose(LUI::TabControl&, int, void*)
    {
        return true;
    }

    bool VirtualListGroupKey(LUI::ListView&, int index, LKT::String& groupKey, void*)
    {
        wchar_t buffer[64]{};
        const int group = index / 10000;
        swprintf_s(buffer, 64, L"Rows %05d - %05d", group * 10000 + 1, (group + 1) * 10000);
        groupKey = buffer;
        return true;
    }

    bool DemoListGroupKey(LUI::ListView&, int index, LKT::String& groupKey, void*)
    {
        if (index < 3)
            groupKey = L"Design";
        else if (index < 6)
            groupKey = L"Engineering";
        else
            groupKey = L"Marketing";
        return true;
    }

    class SingleColumnDemoSource final : public LUI::IListViewSource
    {
    public:
        int ItemCount() const noexcept override
        {
            return 100000;
        }

        bool GetItemText(int index, int subItem, LKT::String& text) const override
        {
            if (index < 0 || index >= ItemCount() || subItem != 0)
                return false;
            wchar_t value[64]{};
            swprintf_s(value, 64, L"Virtual row %06d", index + 1);
            text = value;
            return true;
        }
    };

    float CustomRowHeight(LUI::ListView&, int index, void*)
    {
        return index % 3 == 0 ? 72.0f : (index % 3 == 1 ? 44.0f : 56.0f);
    }

    void RenderCustomRow(
        LUI::ListView& sender, LUI::RenderContext& c, int index, const LKT::String& text, const LUI::Rect& r, void*)
    {
        c.DrawText(text, {r.x + 10, r.y, r.width - 20, r.height * 0.55f}, 14.0f, sender.EffectiveForeground());
        wchar_t note[96]{};
        swprintf_s(note, 96, L"source index %d / height %.0f DIP", index, r.height);
        c.DrawText(note,
                   {r.x + 10, r.y + r.height * 0.55f, r.width - 20, r.height * 0.45f},
                   11.0f,
                   sender.ResolveThemeColor(LUI::ThemeColorRole::MutedText, LUI::Color::FromRgb(137, 145, 158)));
    }

    bool IsCustomRowMarked(LUI::ListView&, int index, const LKT::String&, void* context)
    {
        DemoContext* d = static_cast<DemoContext*>(context);
        return index >= 0 && index < 30 && d->markedRows[index];
    }

    void ToggleCustomRow(LUI::ListView& list, int index, const LKT::String&, void* context)
    {
        DemoContext* d = static_cast<DemoContext*>(context);
        if (index >= 0 && index < 30)
            d->markedRows[index] = !d->markedRows[index];
        list.InvalidateVisual();
    }

    void AppendListBatch(LUI::ListView& list, void* context)
    {
        DemoContext* d = static_cast<DemoContext*>(context);
        const int first = list.ItemCount(), end = LKT::Min(240, first + 24);
        list.BeginUpdate();
        wchar_t value[96]{};
        for (int i = first; i < end; ++i)
        {
            swprintf_s(value, 96, L"Loaded item %03d", i + 1);
            list.AddItem(value);
        }
        list.EndUpdate();
        list.SetHasMoreItems(end < 240);
        list.CompleteLoadMore();
        if (d && d->loadMoreStatus)
        {
            swprintf_s(value, 96, L"%d items / %s", end, end < 240 ? L"scroll to load more" : L"all items loaded");
            d->loadMoreStatus->SetText(value);
        }
    }

    void OnVirtualListMiddle(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* d = static_cast<DemoContext*>(context);
        if (d->virtualList100k)
            d->virtualList100k->ScrollToIndex(50000, LUI::ListViewScrollAlignment::Center);
    }

    void OnVirtualListLastGroup(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        DemoContext* d = static_cast<DemoContext*>(context);
        if (d->virtualList100k)
            d->virtualList100k->ScrollToGroup(L"Rows 90001 - 100000");
    }

    enum class DemoWindowLayoutSource
    {
        DiskXaml,
        DiskZip,
        ResourceXaml,
        ResourceZip
    };

    // Change this one value to exercise each supported root-layout source. The demo
    // defaults to the hardest deployment path: an encrypted ZIP embedded as RCDATA.
    static const DemoWindowLayoutSource DemoLayoutSource = DemoWindowLayoutSource::ResourceZip;

    bool EnsureDemoResourceAvailable(int resourceId, const wchar_t* symbolicName, LKT::String& error)
    {
        HMODULE module = ::GetModuleHandleW(nullptr);
        if (module && ::FindResourceW(module, MAKEINTRESOURCEW(resourceId), RT_RCDATA))
            return true;

        wchar_t message[512]{};
        swprintf_s(message,
                   512,
                   L"The RCDATA resource %s (ID %d) is not linked into LumaDemo.exe. "
                   L"Verify that Examples\\LumaDemo\\LumaDemo.rc and resource.h are present, "
                   L"that LumaDemo.rc is included as a ResourceCompile item, then Clean and Rebuild the project.",
                   symbolicName ? symbolicName : L"<unknown>",
                   resourceId);
        error = message;
        return false;
    }

    bool LoadDemoWindow(LUI::Window& window, LKT::String& error)
    {
        switch (DemoLayoutSource)
        {
            case DemoWindowLayoutSource::DiskZip:
            {
                LUI::XamlWindowLoadOptions options{};
                options.sourceKind = LUI::XamlWindowSourceKind::Zip;
                options.xamlEntry = L"MainWindow.xaml";
                options.zipPassword = L"LumaDemo#2026";
                return LUI::XamlReader::LoadWindow(L"main.zip", window, options, &error);
            }
            case DemoWindowLayoutSource::ResourceXaml:
                if (!EnsureDemoResourceAvailable(IDC_FILE_MAIN_WINDOW_XAML, L"IDC_FILE_MAIN_WINDOW_XAML", error))
                    return false;
                return LUI::XamlReader::LoadWindow(IDC_FILE_MAIN_WINDOW_XAML, window, &error);
            case DemoWindowLayoutSource::ResourceZip:
            {
                if (!EnsureDemoResourceAvailable(IDC_MAIN_ZIP, L"IDC_MAIN_ZIP", error))
                    return false;
                LUI::XamlWindowLoadOptions options{};
                options.sourceKind = LUI::XamlWindowSourceKind::Zip;
                options.xamlEntry = L"MainWindow.xaml";
                options.zipPassword = L"LumaDemo#2026";
                return LUI::XamlReader::LoadWindow(IDC_MAIN_ZIP, window, options, &error);
            }
            case DemoWindowLayoutSource::DiskXaml:
            default:
                return LUI::XamlReader::LoadWindow(L"MainWindow.xaml", window, &error);
        }
    }

}

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR commandLine, int showCommand)
{
    LUI::Application app;
    if (!app.Initialize())
    {
        ::MessageBoxW(nullptr, L"LumaUI initialization failed.", L"LumaDemo", MB_ICONERROR);
        return 1;
    }

    VirtualDemoSource virtualSource;
    VirtualTreeDemoSource virtualTreeSource;
    ListViewDemoSource listViewSource;
    SingleColumnDemoSource singleColumnSource;
    LUI::Window window;
    LKT::String error;
    if (!LoadDemoWindow(window, error))
    {
        ::MessageBoxW(nullptr, error.CStr(), L"LumaDemo XAML error", MB_ICONERROR);
        return 2;
    }

    // Declared after Window: handlers detach before their visual owners die.
    LumaDemo::GalleryNavigation galleryNavigation;
    LUI::TreeView* galleryTree = dynamic_cast<LUI::TreeView*>(window.FindName(L"galleryTree"));
    LUI::TabControl* galleryTabs = dynamic_cast<LUI::TabControl*>(window.FindName(L"galleryTabs"));
    if (!galleryNavigation.Attach(galleryTree, galleryTabs))
    {
        ::MessageBoxW(nullptr,
                      L"Unable to initialize the gallery navigation tree. Verify the packaged MainWindow.xaml.",
                      L"LumaDemo",
                      MB_ICONERROR);
        return 3;
    }
    LUI::TextBlock* navigationStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"galleryNavigationStatus"));
    if (navigationStatus)
    {
        wchar_t text[64]{};
        swprintf_s(text, 64, L"%d pages | Tree <-> Tabs", galleryNavigation.PageCount());
        navigationStatus->SetText(text);
    }

    DemoContext context{};
    context.window = &window;
    InitializeCaption(context);
    context.nameBox = dynamic_cast<LUI::TextBox*>(window.FindName(L"__unused_nameBox"));
    context.projectBox = dynamic_cast<LUI::TextBox*>(window.FindName(L"__unused_mirrorBox"));
    context.statusText = dynamic_cast<LUI::TextBlock*>(window.FindName(L"__unused_statusText"));
    context.themeCombo = dynamic_cast<LUI::ComboBox*>(window.FindName(L"__unused_themeCombo"));
    context.virtualList100k = dynamic_cast<LUI::ListView*>(window.FindName(L"virtualList100k"));
    context.groupedListDemo = dynamic_cast<LUI::ListView*>(window.FindName(L"groupedListDemo"));
    context.listViewDemo = dynamic_cast<LUI::ListView*>(window.FindName(L"listViewDemo"));
    context.listViewStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"listViewStatus"));
    context.projectTree = dynamic_cast<LUI::TreeView*>(window.FindName(L"__unused_projectTree"));
    context.virtualTreeMillion = dynamic_cast<LUI::TreeView*>(window.FindName(L"virtualTreeMillion"));
    context.virtualTreeInfo = dynamic_cast<LUI::TextBlock*>(window.FindName(L"virtualTreeInfo"));
    context.virtualGrid = dynamic_cast<LUI::DataGrid*>(window.FindName(L"virtualGrid"));
    context.virtualGridInfo = dynamic_cast<LUI::TextBlock*>(window.FindName(L"virtualGridInfo"));
    context.inputSearch = dynamic_cast<LUI::TextBox*>(window.FindName(L"inputSearch"));
    context.inputSearchStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"inputSearchStatus"));
    context.numberDemo = dynamic_cast<LUI::TextBox*>(window.FindName(L"numberDemo"));
    context.numberDemoStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"numberDemoStatus"));
    context.demoBreadcrumb = dynamic_cast<LUI::Breadcrumb*>(window.FindName(L"demoBreadcrumb"));
    context.breadcrumbStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"breadcrumbStatus"));
    context.themeStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"themeStatus"));
    context.frostStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"frostStatus"));
    context.frostModeStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"frostModeStatus"));
    context.tabHoverStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"tabHoverStatus"));
    context.hoverDemoTabs = dynamic_cast<LUI::TabControl*>(window.FindName(L"hoverDemoTabs"));
    context.editableTabs = dynamic_cast<LUI::TabControl*>(window.FindName(L"editableTabs"));
    context.transparentEditableTabs = dynamic_cast<LUI::TabControl*>(window.FindName(L"transparentEditableTabs"));
    context.trayStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"trayStatus"));
    LUI::Map* mapDemo = dynamic_cast<LUI::Map*>(window.FindName(L"mapDemo"));
    LUI::ComboBox* multiSelectDemo = dynamic_cast<LUI::ComboBox*>(window.FindName(L"multiSelectDemo"));

    LUI::Button* launchButton = dynamic_cast<LUI::Button*>(window.FindName(L"__unused_launchButton"));
    LUI::Button* closeButton = dynamic_cast<LUI::Button*>(window.FindName(L"__unused_closeButton"));
    LUI::Button* threadButton = dynamic_cast<LUI::Button*>(window.FindName(L"__unused_threadButton"));
    LUI::MenuBar* mainMenu = dynamic_cast<LUI::MenuBar*>(window.FindName(L"mainMenu"));
    LUI::Button* themeDarkButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeDarkButton"));
    LUI::Button* themeLightButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeLightButton"));
    LUI::Button* themeOceanButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeOceanButton"));
    LUI::Button* themeNeonButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeNeonButton"));
    LUI::Button* themeCrimsonButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeCrimsonButton"));
    LUI::Button* themeTealButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeTealButton"));
    LUI::Button* themeSunsetButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeSunsetButton"));
    LUI::Button* themeOrchidButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeOrchidButton"));
    LUI::Button* themeSolarButton = dynamic_cast<LUI::Button*>(window.FindName(L"themeSolarButton"));
    LUI::Button* themePearlButton = dynamic_cast<LUI::Button*>(window.FindName(L"themePearlButton"));
    LUI::Button* frostEnableButton = dynamic_cast<LUI::Button*>(window.FindName(L"frostEnableButton"));
    LUI::Button* frostRefreshButton = dynamic_cast<LUI::Button*>(window.FindName(L"frostRefreshButton"));
    LUI::Button* frostDisableButton = dynamic_cast<LUI::Button*>(window.FindName(L"frostDisableButton"));
    LUI::Button* frostSolidModeButton = dynamic_cast<LUI::Button*>(window.FindName(L"frostSolidModeButton"));
    LUI::Button* frostFrameModeButton = dynamic_cast<LUI::Button*>(window.FindName(L"frostFrameModeButton"));
    LUI::Button* listViewIconButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewIconButton"));
    LUI::Button* listViewListButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewListButton"));
    LUI::Button* listViewDetailsButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewDetailsButton"));
    LUI::Button* listViewTileButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewTileButton"));
    LUI::Button* listViewContentButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewContentButton"));
    LUI::Button* listViewSortAscButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewSortAscButton"));
    LUI::Button* listViewSortDescButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewSortDescButton"));
    LUI::Button* listViewGroupAscButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewGroupAscButton"));
    LUI::Button* listViewGroupDescButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewGroupDescButton"));
    LUI::Button* listViewGroupOffButton = dynamic_cast<LUI::Button*>(window.FindName(L"listViewGroupOffButton"));
    LUI::Button* trayHideButton = dynamic_cast<LUI::Button*>(window.FindName(L"trayHideButton"));
    LUI::Button* trayFlashButton = dynamic_cast<LUI::Button*>(window.FindName(L"trayFlashButton"));
    LUI::Button* trayStopFlashButton = dynamic_cast<LUI::Button*>(window.FindName(L"trayStopFlashButton"));
    LUI::Button* trayBalloonButton = dynamic_cast<LUI::Button*>(window.FindName(L"trayBalloonButton"));

    if (launchButton)
        launchButton->SetClickHandler(&OnLaunch, &context);
    if (closeButton)
        closeButton->SetClickHandler(&OnClose, &context);
    if (threadButton)
        threadButton->SetClickHandler(&OnWorker, &context);
    if (context.themeCombo)
        context.themeCombo->SetSelectionChangedHandler(&OnSelectorChanged, &context);
    if (mainMenu)
    {
        mainMenu->ClearItems();
        mainMenu->AddItem(100, L"&File", L"File");
        mainMenu->AddItem(101, L"&Edit", L"Edit");
        mainMenu->AddItem(102, L"&View", L"Eye");
        mainMenu->AddItem(103, L"&Tools", L"Settings");
        mainMenu->AddItem(104, L"&Help", L"Question");
        mainMenu->SetMenuClickHandler(&OnMenu, &context);
    }
    if (themeDarkButton)
        themeDarkButton->SetClickHandler(&OnThemeDark, &context);
    if (themeLightButton)
        themeLightButton->SetClickHandler(&OnThemeLight, &context);
    if (themeOceanButton)
        themeOceanButton->SetClickHandler(&OnThemeOcean, &context);
    if (themeNeonButton)
        themeNeonButton->SetClickHandler(&OnThemeNeon, &context);
    if (themeCrimsonButton)
        themeCrimsonButton->SetClickHandler(&OnThemeCrimson, &context);
    if (themeTealButton)
        themeTealButton->SetClickHandler(&OnThemeTeal, &context);
    if (themeSunsetButton)
        themeSunsetButton->SetClickHandler(&OnThemeSunset, &context);
    if (themeOrchidButton)
        themeOrchidButton->SetClickHandler(&OnThemeOrchid, &context);
    if (themeSolarButton)
        themeSolarButton->SetClickHandler(&OnThemeSolar, &context);
    if (themePearlButton)
        themePearlButton->SetClickHandler(&OnThemePearl, &context);
    if (frostEnableButton)
        frostEnableButton->SetClickHandler(&OnFrostEnable, &context);
    if (frostRefreshButton)
        frostRefreshButton->SetClickHandler(&OnFrostRefresh, &context);
    if (frostDisableButton)
        frostDisableButton->SetClickHandler(&OnFrostDisable, &context);
    if (frostSolidModeButton)
        frostSolidModeButton->SetClickHandler(&OnFrostSolidMode, &context);
    if (frostFrameModeButton)
        frostFrameModeButton->SetClickHandler(&OnFrostFrameMode, &context);
    if (listViewIconButton)
        listViewIconButton->SetClickHandler(&OnListViewIcon, &context);
    if (listViewListButton)
        listViewListButton->SetClickHandler(&OnListViewList, &context);
    if (listViewDetailsButton)
        listViewDetailsButton->SetClickHandler(&OnListViewDetails, &context);
    if (listViewTileButton)
        listViewTileButton->SetClickHandler(&OnListViewTile, &context);
    if (listViewContentButton)
        listViewContentButton->SetClickHandler(&OnListViewContent, &context);
    if (listViewSortAscButton)
        listViewSortAscButton->SetClickHandler(&OnListViewSortAscending, &context);
    if (listViewSortDescButton)
        listViewSortDescButton->SetClickHandler(&OnListViewSortDescending, &context);
    if (listViewGroupAscButton)
        listViewGroupAscButton->SetClickHandler(&OnListViewGroupAscending, &context);
    if (listViewGroupDescButton)
        listViewGroupDescButton->SetClickHandler(&OnListViewGroupDescending, &context);
    if (listViewGroupOffButton)
        listViewGroupOffButton->SetClickHandler(&OnListViewGroupOff, &context);
    if (trayHideButton)
        trayHideButton->SetClickHandler(&OnTrayHide, &context);
    if (trayFlashButton)
        trayFlashButton->SetClickHandler(&OnTrayFlash, &context);
    if (trayStopFlashButton)
        trayStopFlashButton->SetClickHandler(&OnTrayStopFlash, &context);
    if (trayBalloonButton)
        trayBalloonButton->SetClickHandler(&OnTrayBalloon, &context);
    if (context.inputSearch)
        context.inputSearch->SetSubmitHandler(&OnInputSearch, &context);
    if (context.numberDemo)
        context.numberDemo->SetNumberChangedHandler(&OnNumberChanged, &context);
    if (context.demoBreadcrumb)
    {
        context.demoBreadcrumb->SetSegmentClickHandler(&OnBreadcrumbSegment, &context);
        context.demoBreadcrumb->SetPathCommittedHandler(&OnBreadcrumbPathCommitted, &context);
    }
    if (context.listViewDemo)
    {
        context.listViewDemo->SetDataSource(&listViewSource, false);
        context.listViewDemo->SetGrouping(&GroupListViewItems, LUI::ListViewGroupDirection::Ascending, &listViewSource);
        context.listViewDemo->SetSort(0, LUI::ListViewSortDirection::Ascending, &CompareListViewItems, &listViewSource);
        context.listViewDemo->SetColumnClickHandler(&OnListViewColumnClick, &context);
        context.listViewDemo->SetSelectedIndex(0);
        UpdateListViewStatus(&context, L"Details view");
    }

    if (context.virtualList100k)
    {
        context.virtualList100k->BeginUpdate();
        context.virtualList100k->SetDataSource(&singleColumnSource, false);
        context.virtualList100k->SetGrouping(&VirtualListGroupKey, LUI::ListViewGroupDirection::Ascending);
        context.virtualList100k->SetStickyGroupHeaders(true);
        context.virtualList100k->EndUpdate();
        context.virtualList100k->SetSelectedIndex(50000);
    }
    if (context.groupedListDemo)
    {
        context.groupedListDemo->SetGrouping(&DemoListGroupKey, LUI::ListViewGroupDirection::Ascending);
        context.groupedListDemo->SetStickyGroupHeaders(true);
    }
    context.customRowsList = dynamic_cast<LUI::ListView*>(window.FindName(L"customRowsList"));
    context.loadMoreList = dynamic_cast<LUI::ListView*>(window.FindName(L"loadMoreList"));
    context.loadMoreStatus = dynamic_cast<LUI::TextBlock*>(window.FindName(L"loadMoreStatus"));
    if (context.customRowsList)
    {
        context.customRowsList->BeginUpdate();
        wchar_t name[64]{};
        for (int i = 0; i < 30; ++i)
        {
            swprintf_s(name, 64, L"Custom item %02d", i + 1);
            context.customRowsList->AddItem(name);
        }
        context.customRowsList->SetItemHeightProvider(&CustomRowHeight);
        context.customRowsList->SetItemRenderHandler(&RenderCustomRow);
        context.customRowsList->SetItemMarkedHandler(&IsCustomRowMarked, &context);
        context.customRowsList->SetItemInvokedHandler(&ToggleCustomRow, &context);
        context.customRowsList->EndUpdate();
    }
    if (context.loadMoreList)
    {
        AppendListBatch(*context.loadMoreList, &context);
        context.loadMoreList->SetLoadMoreRequestedHandler(&AppendListBatch, &context);
    }
    if (LUI::Button* button = dynamic_cast<LUI::Button*>(window.FindName(L"virtualListMiddleButton")))
        button->SetClickHandler(&OnVirtualListMiddle, &context);
    if (LUI::Button* button = dynamic_cast<LUI::Button*>(window.FindName(L"virtualListGroupButton")))
        button->SetClickHandler(&OnVirtualListLastGroup, &context);

    LUI::TabControl* hoverSamples[] = {context.hoverDemoTabs, context.editableTabs, context.transparentEditableTabs};
    for (unsigned int i = 0; i < 3; ++i)
    {
        if (!hoverSamples[i])
            continue;
        hoverSamples[i]->SetHeaderHoverChangedHandler(&OnTabHeaderHover, &context);
        hoverSamples[i]->SetHeaderMenuInvokedHandler(&OnTabHeaderMenu, &context);
    }
    if (context.editableTabs)
    {
        context.editableTabs->SetAddRequestedHandler(&OnEditableTabAdd, &context);
        context.editableTabs->SetCloseRequestedHandler(&OnEditableTabClose, &context);
    }
    if (context.transparentEditableTabs)
    {
        context.transparentEditableTabs->SetAddRequestedHandler(&OnEditableTabAdd, &context);
        context.transparentEditableTabs->SetCloseRequestedHandler(&OnEditableTabClose, &context);
    }
    if (multiSelectDemo)
    {
        multiSelectDemo->AddSelectedValue(LKT::String(L"Win32"));
        multiSelectDemo->AddSelectedValue(LKT::String(L"Direct2D"));
    }

    if (mapDemo)
        LumaDemo::LoadMapDemoData(*mapDemo);

    if (context.projectTree)
        context.projectTree->SetSelectionChangedHandler(&OnTreeChanged, &context);
    if (context.virtualTreeMillion)
    {
        context.virtualTreeMillion->SetDataSource(&virtualTreeSource, false);
        context.virtualTreeMillion->SetSelectionChangedHandler(&OnVirtualTreeChanged, &context);
        context.virtualTreeMillion->SetSelectedIndex(500500);
        context.virtualTreeMillion->ScrollToNode(500500);
        if (context.virtualTreeInfo)
            context.virtualTreeInfo->SetText(
                L"1,000,000 source nodes · source-backed virtualization · only viewport labels are requested/rendered");
    }
    if (context.virtualGrid)
    {
        context.virtualGrid->SetDataSource(&virtualSource, false);
        context.virtualGrid->SetSelectionChangedHandler(&OnDataGridSelection, &context);
        context.virtualGrid->SetRowClickHandler(&OnDataGridRowClick, &context);
        context.virtualGrid->SetRowDoubleClickHandler(&OnDataGridRowDoubleClick, &context);
        context.virtualGrid->SetColumnHeaderClickHandler(&OnDataGridHeaderClick, &context);
        context.virtualGrid->SetColumnWidthChangedHandler(&OnDataGridColumnWidth, &context);
    }

    LUI::TrayIcon tray;
    context.tray = &tray;
    tray.SetEventHandler(&OnTray, &context);
    tray.SetMenuCommandHandler(&OnTrayMenuCommand, &context);
    tray.AddMenuItem(1, L"Show LumaDemo");
    tray.AddMenuSeparator();
    tray.AddMenuItem(2, L"Start flashing");
    tray.AddMenuItem(3, L"Stop flashing");
    tray.AddMenuItem(4, L"Show notification");
    tray.AddMenuSeparator();
    tray.AddMenuItem(9, L"Exit");
    tray.Create(::LoadIconW(nullptr, IDI_APPLICATION), L"LumaUI v1.20.29");

    window.AddAccelerator(MenuNewDemo, 'N', true, false, false, &OnWindowAccelerator, &context);
    window.AddAccelerator(MenuRefresh, 'R', true, false, false, &OnWindowAccelerator, &context);
    window.AddAccelerator(MenuClose, 'Q', true, false, false, &OnWindowAccelerator, &context);

    window.SetFpsOverlayEnabled(true);
    LumaDemo::InputFormatDemo inputFormatDemo;
    inputFormatDemo.Attach(window);
    LumaDemo::InputEditingDemo inputEditingDemo;
    inputEditingDemo.Attach(window);
    LumaDemo::CodeEditingDemo codeEditingDemo;
    codeEditingDemo.Attach(window);
    LumaDemo::NavigationDemo navigationDemo;
    navigationDemo.Attach(window);
    LumaDemo::FloatPanelDemo floatPanelDemo;
    floatPanelDemo.Attach(window);
    LumaDemo::ComponentUpgradeDemo componentUpgradeDemo;
    componentUpgradeDemo.Attach(window);
    LumaDemo::ProgressBarDemo progressBarDemo;
    progressBarDemo.Attach(window);
    LumaDemo::CollapseDrawerDemo collapseDrawerDemo;
    collapseDrawerDemo.Attach(window);
    LumaDemo::MenuPlacementDemo menuPlacementDemo;
    menuPlacementDemo.Attach(window);
    LumaDemo::MaskedInputDemo maskedInputDemo;
    maskedInputDemo.Attach(window);
    LumaDemo::WireTextBlockDemo(window);
    LumaDemo::FloatConfirmationDemo floatConfirmationDemo;
    floatConfirmationDemo.Initialize(window);
    LumaDemo::FloatingFeedbackDemo floatingFeedbackDemo;
    floatingFeedbackDemo.Attach(window);
    LumaDemo::DataEventsDemo dataEventsDemo;
    dataEventsDemo.Attach(window);
    LumaDemo::ReadmeCapture readmeCapture;
    readmeCapture.Configure(window, commandLine);
    if (readmeCapture.Requested())
        galleryNavigation.Rebuild();
    window.Show(showCommand);
    readmeCapture.Complete(window);
    if (!readmeCapture.Requested() && context.nameBox)
        context.nameBox->Focus();

    const int exitCode = app.Run();
    UninitializeCaption(context);
    if (context.workerThread)
    {
        ::WaitForSingleObject(context.workerThread, 2000);
        ::CloseHandle(context.workerThread);
        context.workerThread = nullptr;
    }
    return exitCode;
}
