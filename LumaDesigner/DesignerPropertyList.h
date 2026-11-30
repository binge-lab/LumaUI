#pragma once
#include "DesignerCatalog.h"
#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/ComboBox.h>

// Windowless category list plus reusable in-cell TextBox/ComboBox editors.
// Editors stay alive when their popup closes; deferred commands carry a serial
// so a pending Enter cannot accidentally modify a newly selected document node.
class DesignerPropertyList final : public LUI::Panel
{
public:
    static const UINT CommandMessage = WM_APP + 435;
    typedef bool (*ApplyHandler)(void*, int, const LKT::String&, const LKT::String&, bool, LKT::String&);
    typedef bool (*PlacementTargetHandler)(void*, int, int, LKT::String&);
    DesignerPropertyList();
    ~DesignerPropertyList() override;
    void Initialize(ApplyHandler handler, void* context, PlacementTargetHandler targetHandler = nullptr);
    void Show(const DesignerMarkup* model, int node, const LKT::String& bounds);
    void SetEditingEnabled(bool enabled);
    void CancelEdit();
    bool IsEditing(const LUI::UIElement* element) const;
    void ProcessCommand(unsigned int command, unsigned int serial);
    void CollectFocusable(LKT::PointerArray& elements) override;
    LUI::UIElement* HitTest(LUI::Point point) override;
protected:
    LUI::Size MeasureOverride(const LUI::Size& available) override;
    void ArrangeOverride(const LUI::Size& size) override;
    void OnRender(LUI::RenderContext& context) override;
private:
    struct Row
    {
        LKT::String name, value;
        const DesignerPropertyInfo* info = nullptr;
        int group = 0;
        bool explicitValue = false, readOnly = false;
    };
    enum Command : unsigned int
    {
        Begin = 1, Commit, Cancel, Reset
    };
    static bool Group(LUI::ListView&, int, LKT::String&, void*);
    static void DoubleClick(LUI::ListView&, int, void*);
    static void Input(LUI::UIElement&, LUI::InputEventKind, const LUI::RoutedEventArgs&, void*);
    static void Submit(LUI::TextBox&, const LKT::String&, void*);
    static void Choice(LUI::Selector&, int, int, void*);
    static void MenuCommand(unsigned int, void*);
    void Post(unsigned int command);
    void ClearRows();
    void AddRow(int group, const wchar_t* name, const LKT::String& value,
                const DesignerPropertyInfo* info, bool isExplicit, bool readOnly = false);
    void BeginEdit(int row);
    void CommitEdit();
    void ResetSelected();
    bool ArrangeEditor();
    void Error(const LKT::String& message);
    LUI::ListView* m_list = nullptr;
    LUI::TextBox* m_text = nullptr;
    LUI::ComboBox* m_choice = nullptr;
    LKT::PointerArray m_rows;
    ApplyHandler m_apply = nullptr;
    PlacementTargetHandler m_applyTarget = nullptr;
    const DesignerMarkup* m_model = nullptr;
    int* m_targetNodes = nullptr;
    int m_targetCount = 0;
    bool m_reference = false;
    void* m_context = nullptr;
    int m_node = -1, m_editNode = -1, m_editRow = -1;
    bool m_enabled = true, m_combo = false, m_loading = false, m_visibleEditor = false;
    unsigned int m_serial = 1;
};
