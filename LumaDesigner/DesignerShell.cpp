#include "DesignerShell.h"
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <math.h>

namespace
{
    void SetGridRows(LUI::Grid& grid, const wchar_t* definitions)
    {
        LUI::GridLengthArray values;
        LUI::Grid::ParseDefinitions(definitions, values);
        grid.SetRows(values);
    }

    void SetGridColumns(LUI::Grid& grid, const wchar_t* definitions)
    {
        LUI::GridLengthArray values;
        LUI::Grid::ParseDefinitions(definitions, values);
        grid.SetColumns(values);
    }

    LUI::SplitterPanel* Part(float initial, float minimum)
    {
        LUI::SplitterPanel* pane = new LUI::SplitterPanel();
        pane->SetDefaultSize(initial);
        pane->SetMinimumSize(minimum);
        pane->SetClipToBounds(true);
        return pane;
    }

    void Extent(LUI::SplitterPanel& pane, float value)
    {
        if (fabsf(pane.PaneSize() - value) > 0.1f)
            pane.SetPaneSize(value);
    }
}

LUI::Grid* DesignerShell::Pane(const wchar_t* title, const wchar_t* iconName,
                               LUI::UIElement* content, LUI::Button* close)
{
    LUI::Grid* pane = new LUI::Grid();
    SetGridRows(*pane, L"32,*");
    pane->SetPadding({4, 4, 4, 4});
    pane->SetClipToBounds(true);
    LUI::Grid* heading = new LUI::Grid();
    SetGridColumns(*heading, close ? L"24,*,26" : L"24,*");
    LUI::Icon* icon = new LUI::Icon();
    icon->SetIcon(iconName);
    icon->SetIconSize(17);
    icon->SetWidth(18);
    icon->SetHeight(22);
    icon->SetVerticalAlignment(LUI::VerticalAlignment::Center);
    heading->AddChild(icon);
    LUI::TextBlock* label = new LUI::TextBlock();
    label->SetText(title);
    label->SetFontSize(13);
    label->SetGridColumn(1);
    heading->AddChild(label);
    if (close)
    {
        close->SetGridColumn(2);
        close->SetType(LUI::ButtonType::Text);
        close->SetIcon(L"Close");
        close->SetToolTip(L"隐藏 XAML 编辑区（视图菜单可恢复）");
        heading->AddChild(close);
    }
    pane->AddChild(heading);
    content->SetGridRow(1);
    pane->AddChild(content);
    return pane;
}

DesignerShell::DesignerShell(LUI::UIElement* toolbox, LUI::UIElement* canvas, LUI::UIElement* source,
                             LUI::UIElement* outline, LUI::UIElement* properties)
    : m_canvas(canvas)
{
    SetName(L"designerShell");
    SetClipToBounds(true);
    SetGridRows(*this, L"36,*,28");
    m_menu = new LUI::MenuBar();
    m_menu->SetName(L"designerMenu");
    AddChild(m_menu);
    m_outer = new LUI::Splitter();
    m_outer->SetName(L"workspaceSplitter");
    m_outer->SetOrientation(LUI::Orientation::Horizontal);
    m_outer->SetDividerSize(5);
    m_outer->SetGridRow(1);
    m_outer->SetResizeEndHandler(EndResize, this);
    AddChild(m_outer);
    m_toolPane = Part(238, 150);
    m_centerPane = Part(-1, 340);
    m_rightPane = Part(330, 250);
    m_outer->AddChild(m_toolPane);
    m_outer->AddChild(m_centerPane);
    m_outer->AddChild(m_rightPane);
    m_toolPane->AddChild(Pane(L"控件工具箱 · 拖入设计区", L"ControlPanel", toolbox));
    m_center = new LUI::Splitter();
    m_center->SetName(L"canvasSourceSplitter");
    m_center->SetOrientation(LUI::Orientation::Vertical);
    m_center->SetDividerSize(5);
    m_center->SetResizeEndHandler(EndResize, this);
    m_centerPane->AddChild(m_center);
    m_canvasPane = Part(-1, 180);
    m_sourcePane = Part(280, 110);
    m_center->AddChild(m_canvasPane);
    m_center->AddChild(m_sourcePane);
    m_canvasPane->AddChild(Pane(L"设计画布 · 选择 / 拖动 / 调整尺寸", L"ControlCanvas", canvas));
    LUI::Button* hide = new LUI::Button();
    hide->SetClickHandler(HideSource, this);
    m_sourcePane->AddChild(Pane(L"XAML · Ctrl+Enter 应用", L"ControlTextBox", source, hide));
    m_inspector = new LUI::Splitter();
    m_inspector->SetName(L"outlinePropertiesSplitter");
    m_inspector->SetOrientation(LUI::Orientation::Vertical);
    m_inspector->SetDividerSize(5);
    m_inspector->SetResizeEndHandler(EndResize, this);
    m_rightPane->AddChild(m_inspector);
    m_treePane = Part(275, 130);
    m_propertiesPane = Part(-1, 170);
    m_inspector->AddChild(m_treePane);
    m_inspector->AddChild(m_propertiesPane);
    m_treePane->AddChild(Pane(L"页面结构树 · 拖动重挂接", L"ControlTreeView", outline));
    m_propertiesPane->AddChild(Pane(L"分类属性 · 双击值修改", L"ControlDataGrid", properties));
    m_status = new LUI::TextBlock();
    m_status->SetGridRow(2);
    m_status->SetFontSize(12);
    m_status->SetMargin({10, 0, 10, 0});
    m_status->SetText(L"就绪");
    AddChild(m_status);
}

DesignerShell::~DesignerShell()
{
    // Hidden pane is intentionally detached (no focus/hit-test/timer work), not
    // destroyed. It is still owned here until shown or shell destruction.
    if (!m_sourceVisible)
        delete m_sourcePane;
}

void DesignerShell::SetStatus(const LKT::String& text)
{
    m_status->SetText(text);
}

void DesignerShell::RequestNormalize()
{
    if (!m_normalizePosted && OwningWindow())
    {
        m_normalizePosted = true;
        ::PostMessageW(OwningWindow()->Handle(), LayoutMessage, 0, 0);
    }
}

void DesignerShell::EndResize(LUI::Splitter&, int, float, float, void* context)
{
    static_cast<DesignerShell*>(context)->RequestNormalize();
}

void DesignerShell::HideSource(LUI::Button&, LUI::RoutedEventArgs&, void* context)
{
    DesignerShell* self = static_cast<DesignerShell*>(context);
    if (self->OwningWindow())
        ::PostMessageW(self->OwningWindow()->Handle(), ToggleSourceMessage, 0, 0);
}

void DesignerShell::SetSourceVisible(bool visible)
{
    if (m_sourceVisible == visible)
        return;
    if (!visible)
    {
        m_sourceHeight = m_sourcePane->Bounds().height;
        if (OwningWindow())
            OwningWindow()->DeactivateSubtree(m_sourcePane, m_canvas);
        m_center->RemoveChildAt(1, false);
        m_sourceVisible = false;
    }
    else
    {
        m_sourceVisible = true;
        m_center->AddChild(m_sourcePane);
        Extent(*m_sourcePane, LKT::Max(110.0f, m_sourceHeight));
    }
    Extent(*m_canvasPane, -1);
    NormalizeSizes();
    InvalidateLayout();
    InvalidateVisual();
}

void DesignerShell::NormalizeSizes()
{
    m_normalizePosted = false;
    const float width = LKT::Max(760.0f, m_outer->Bounds().width);
    const float height = m_center->Bounds().height;
    float left = m_toolPane->PaneSize() < 0 ? 238.0f : m_toolPane->PaneSize();
    float right = m_rightPane->PaneSize() < 0 ? 330.0f : m_rightPane->PaneSize();
    left = LKT::Clamp(left, 150.0f, LKT::Max(150.0f, width - 600.0f));
    right = LKT::Clamp(right, 250.0f, LKT::Max(250.0f, width - left - 350.0f));
    Extent(*m_toolPane, left);
    Extent(*m_rightPane, right);
    Extent(*m_centerPane, -1);
    Extent(*m_canvasPane, -1);
    Extent(*m_propertiesPane, -1);
    if (m_sourceVisible && height > 0)
        Extent(*m_sourcePane, LKT::Clamp(m_sourcePane->PaneSize(), 110.0f, LKT::Max(110.0f, height - 185.0f)));
    if (m_inspector->Bounds().height > 0)
        Extent(*m_treePane, LKT::Clamp(m_treePane->PaneSize(), 130.0f, LKT::Max(130.0f, m_inspector->Bounds().height - 175.0f)));
}

void DesignerShell::ResetSizes()
{
    Extent(*m_toolPane, 238);
    Extent(*m_rightPane, 330);
    Extent(*m_sourcePane, 280);
    Extent(*m_treePane, 275);
    m_sourceHeight = 280;
    NormalizeSizes();
    InvalidateLayout();
}
