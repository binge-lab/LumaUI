#pragma once
#include <LumaUI/UI/Grid.h>
#include <LumaUI/UI/Splitter.h>
#include <LumaUI/UI/SplitterPanel.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>

// Exactly five content panes, laid out by three ordinary LumaUI Splitters:
// outer horizontal [toolbox | center | inspector], center vertical [canvas | XAML],
// inspector vertical [outline | properties]. No pixel MoveWindow layout exists.
class DesignerShell final : public LUI::Grid
{
public:
    static const UINT LayoutMessage = WM_APP + 441;
    static const UINT ToggleSourceMessage = WM_APP + 442;
    DesignerShell(LUI::UIElement* toolbox, LUI::UIElement* canvas, LUI::UIElement* source,
                  LUI::UIElement* outline, LUI::UIElement* properties);
    ~DesignerShell() override;
    LUI::MenuBar* Menu() const
    {
        return m_menu;
    }
    void SetStatus(const LKT::String& text);
    void SetSourceVisible(bool visible);
    bool SourceVisible() const
    {
        return m_sourceVisible;
    }
    void NormalizeSizes();
    // invoked by a coalesced posted resize message
    void ResetSizes();
    void RequestNormalize();
private:
    static void EndResize(LUI::Splitter&, int, float, float, void*);
    static void HideSource(LUI::Button&, LUI::RoutedEventArgs&, void*);
    static LUI::Grid* Pane(const wchar_t* title, const wchar_t* icon, LUI::UIElement* content,
                           LUI::Button* close = nullptr);
    LUI::MenuBar* m_menu = nullptr;
    LUI::TextBlock* m_status = nullptr;
    LUI::Splitter* m_outer = nullptr;
    LUI::Splitter* m_center = nullptr;
    LUI::Splitter* m_inspector = nullptr;
    LUI::SplitterPanel* m_toolPane = nullptr;
    LUI::SplitterPanel* m_centerPane = nullptr;
    LUI::SplitterPanel* m_rightPane = nullptr;
    LUI::SplitterPanel* m_canvasPane = nullptr;
    LUI::SplitterPanel* m_sourcePane = nullptr;
    LUI::SplitterPanel* m_treePane = nullptr;
    LUI::SplitterPanel* m_propertiesPane = nullptr;
    LUI::UIElement* m_canvas = nullptr;
    bool m_sourceVisible = true, m_normalizePosted = false;
    float m_sourceHeight = 280;
};
