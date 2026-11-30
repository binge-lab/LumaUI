#pragma once
#include "DesignerMarkup.h"
#include "DesignerHistory.h"
#include "DesignerSurface.h"
#include "DesignerPropertyList.h"
#include "DesignerCodeEditor.h"
#include "DesignerTreeView.h"
#include "DesignerTreeDrop.h"
#include "DesignerShell.h"
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/Core/Property.h>
#include <CommCtrl.h>

namespace DesignerCommand
{
    enum Id : unsigned int
    {
        New = 1000, Open, Save, SaveAs, Preview, Assets, ClearAssets, SelectAll,
        ApplySource, Undo, Redo, Delete, MoveUp, MoveDown, ToggleSource,
        FormatSource, FoldSource, UnfoldSource, Copy, Cut, Paste, Exit, ResetLayout,
        EditPassword, AssetsApply, AssetsCancel, About, ClosePreview
    };
}

// Existing Designer document transactions retained; the entire visible shell,
// trees, inspectors, source editor, menus and splitters now use LumaUI.
class DesignerApp final
{
public:
    ~DesignerApp();
    bool Create(HINSTANCE instance, int showCommand);
    HWND Handle() const
    {
        return m_window.Handle();
    }
    void LoadInitialDocument();
private:
    static const UINT CommandMessage = WM_APP + 440;
    static const UINT DropMessage = WM_APP + 443;
    static const UINT AddMessage = WM_APP + 444;
    static LRESULT CALLBACK SubclassProc(HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
    LRESULT WndProc(HWND, UINT, WPARAM, LPARAM);
    static void OnMenu(LUI::MenuBar&, unsigned int, void*);
    static void MenuCommand(unsigned int, void*);
    static void Accelerator(LUI::Window&, unsigned int, void*);
    static void ResourceButton(LUI::Button&, LUI::RoutedEventArgs&, void*);
    static void SourceChanged(DesignerCodeEditor&, void*);
    static void TreeSelected(LUI::TreeView&, int, int, void*);
    static void ToolActivated(DesignerTreeView&, int, void*);
    static bool TreeDrag(DesignerTreeView&, DesignerTreeView::DragPhase, int, LUI::Point, void*);
    static bool ApplyPlacementTarget(void*, int, int, LKT::String&);
    bool AttachFloatPanel(int node, int target, LKT::String& error);
    static bool ApplyProperty(void*, int, const LKT::String&, const LKT::String&, bool, LKT::String&);
    bool CreateControls();
    void BuildMenus();
    void ShowMenu(LUI::MenuBar&, unsigned int);
    void Execute(unsigned int command);
    bool EditingText() const;
    LUI::UIElement* EditTarget() const;
    void SaveMenuFocus();
    bool HandleTreeDrag(DesignerTreeView&, DesignerTreeView::DragPhase, int, LUI::Point);
    void UpdateDrag(POINT screen);
    void CompleteDrop();
    int Scale(int value) const;
    bool GetEditorText(LKT::String& text) const;
    void SetEditorText(const LKT::String& text);
    void SetStatus(const LKT::String& text);
    void UpdateTitle();
    void UpdateEnabled();
    bool ConfirmDiscard();
    void NewDocument();
    void OpenDocument();
    bool SaveDocument(bool saveAs);
    bool ChoosePath(bool save, bool zip, LKT::String& path);
    void SelectAssets();
    LUI::XamlWindowLoadOptions LoadOptions(LUI::XamlDiagnostic* diagnostic = nullptr) const;
    bool Commit(const LKT::String& source, int selection, bool recordHistory, LKT::String& error);
    bool ApplySource(bool resetHistory = false);
    void Preview();
    void ClosePreview();
    void RebuildToolbox();
    void RebuildOutline();
    void SelectNode(int index, bool syncTree = true);
    void UpdateInspector();
    void SelectError(unsigned int line, unsigned int column);
    void AddControl(int paletteIndex, const DesignerDropSite& site);
    void AddAtSelection(int paletteIndex);
    void ApplyGesture();
    void MoveNode(int node, const DesignerDropSite& site);
    void DeleteSelection();
    void ReorderSelection(bool down);
    void Undo(bool redo);
    void CancelToolDrag();
    void FormatSource();
    DesignerTreeDropTarget TreeDropAt(POINT screen) const;
    void ShowTreeDrop(POINT screen);
    void ClearTreeDrop();
    void CommitTreeDrop(int node, const DesignerTreeDropTarget& target);
    DesignerDropSite CurrentDrop(POINT screen) const;
    bool EditAttribute(int node, const LKT::String& name, const LKT::String& value, bool remove, LKT::String& error);

    LUI::Window m_window;
    HWND m_hwnd = nullptr;
    DesignerShell* m_shell = nullptr;
    DesignerTreeView* m_toolbox = nullptr;
    DesignerTreeView* m_outline = nullptr;
    DesignerSurface* m_surface = nullptr;
    DesignerCodeEditor* m_codeEditor = nullptr;
    DesignerPropertyList* m_properties = nullptr;
    LUI::TextBox* m_password = nullptr;
    LUI::FloatPanel* m_assetDialog = nullptr;
    LUI::UIElement* m_menuFocus = nullptr;
    bool m_loading = false, m_selecting = false, m_restoringHistory = false;
    bool m_dirty = false, m_sourcePending = false;
    LKT::String m_currentPath, m_savedText, m_assetsPath;
    LUI::Window* m_preview = nullptr;
    DesignerMarkup* m_model = nullptr;
    DesignerHistory m_history;
    int m_selection = 0;
    int* m_treeItems = nullptr;
    int m_treeCount = 0;
    int* m_toolIds = nullptr;
    int m_toolCount = 0;
    int m_dragPalette = -1, m_dragNode = -1;
    int m_treeHover = -1;
    ULONGLONG m_treeHoverSince = 0, m_lastTreeScroll = 0;
    unsigned int m_revision = 0, m_dragRevision = 0;
    bool m_dropAccepted = false, m_hasDrop = false, m_pendingInTree = false;
    int m_pendingPalette = -1, m_pendingNode = -1;
    unsigned int m_pendingRevision = 0;
    DesignerDropSite m_pendingSite{};
    DesignerTreeDropTarget m_pendingTree{};
};
