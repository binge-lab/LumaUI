#pragma once
#include "DesignerCodeModel.h"
#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/Window/Window.h>
#include <dwrite.h>

// Windowless LumaUI editor. It shares the Window render target, focus, popup,
// clipboard/IME routing and sole Master Timer; it creates no HWND or timer.
class DesignerCodeEditor final : public LUI::Control
{
public:
    static constexpr UINT ApplyMessage = WM_APP + 431;
    static constexpr UINT FormatMessage = WM_APP + 432;
    typedef void (*ChangedHandler)(DesignerCodeEditor&, void*);
    DesignerCodeEditor();
    ~DesignerCodeEditor() override;
    const LKT::String& Text() const { return m_model.Text(); }
    bool SetText(const LKT::String& text);
    void Select(int first, int last);
    void SelectLine(unsigned int line, unsigned int column);
    bool Format(LKT::String& error);
    void FoldAll(bool collapsed);
    void SetChangedHandler(ChangedHandler handler, void* context = nullptr);
    bool Copy(bool cut = false);
    bool Paste();
    void UndoEdit(bool redo);
    void DeleteSelection();
    bool CanUndo() const
    {
        return m_model.CanUndo();
    }
    bool CanRedo() const
    {
        return m_model.CanRedo();
    }
    void AttachToWindow(LUI::Window* window) override;
    void OnMasterAnimationTick(unsigned long long now) override;
    void OnPointerWithinChanged(bool value) override;
    void OnMouseDown(LUI::MouseEventArgs& args) override;
    void OnMouseMove(LUI::MouseEventArgs& args) override;
    void OnMouseUp(LUI::MouseEventArgs& args) override;
    void OnMouseDoubleClick(LUI::MouseEventArgs& args) override;
    void OnMouseCaptureLost() override;
    void OnMouseWheel(LUI::MouseWheelEventArgs& args) override;
    void OnPreviewKeyDown(LUI::KeyEventArgs& args) override;
    void OnKeyDown(LUI::KeyEventArgs& args) override;
    void OnTextInput(LUI::TextInputEventArgs& args) override;
    void OnImeComposition(LUI::ImeCompositionEventArgs& args) override;
    void OnGotFocus(LUI::FocusEventArgs& args) override;
    void OnLostFocus(LUI::FocusEventArgs& args) override;
    void OnContextMenu(LUI::ContextMenuEventArgs& args) override;
    bool GetTextInputCaretRect(LUI::Rect& rect) const override;
    LUI::CursorKind QueryCursor(LUI::Point point) const noexcept override;
protected:
    LUI::Size MeasureOverride(const LUI::Size& available) override;
    void ArrangeOverride(const LUI::Size& size) override;
    void OnRender(LUI::RenderContext& context) override;
private:
    struct LineCache
    {
        int line = -1;
        IDWriteTextLayout* layout = nullptr;
    };
    HWND HostHandle() const
    {
        return OwningWindow() ? OwningWindow()->Handle() : nullptr;
    }
    LUI::Point Local(LUI::Point point) const { return {point.x - Bounds().x, point.y - Bounds().y}; }
    static void MenuCommand(unsigned int id, void* context);
    bool EnsureGraphics();
    void DiscardGraphics();
    void ClearLayouts();
    IDWriteTextLayout* Layout(int physicalLine);
    void Changed();
    void UpdateScrollBars();
    void SyncScrollOffsets();
    void EnsureCaretVisible();
    void UpdateCaret();
    void MoveCaret(int offset, bool extend);
    void KeyDown(WPARAM key);
    int HitOffset(LUI::Point point);
    int HitLine(LUI::Point point) const;
    void MouseSelection(LUI::Point point);
    int PageRows() const;
    void Execute(unsigned int command);
    void Tick(ULONGLONG now);
    DesignerCodeModel m_model;
    ID2D1RenderTarget* m_target = nullptr;
    IDWriteTextFormat* m_format = nullptr;
    ID2D1SolidColorBrush* m_brushes[20]{};
    ID2D1StrokeStyle* m_dash = nullptr;
    LineCache m_cache[96]{};
    unsigned int m_nextCache = 0;
    float m_gutter = 66.0f, m_rowHeight = 23.0f, m_charWidth = 8.5f;
    int m_topRow = 0, m_left = 0;
    float m_preferredX = -1.0f;
    bool m_caretCreated = false, m_caretShown = false, m_caretOn = true;
    float m_caretX = 0.0f, m_caretY = 0.0f;
    ULONGLONG m_nextBlink = 0;
    bool m_dragging = false, m_composing = false;
    LKT::String m_composition;
    LUI::Point m_dragPoint{};
    ULONGLONG m_lastDragTick = 0;
    wchar_t m_highSurrogate = 0;
    unsigned int m_dpi = 96;
    LUI::ScrollState m_horizontal, m_vertical;
    LUI::OverlayScrollBars m_scrollbars;
    ChangedHandler m_change = nullptr;
    void* m_changeContext = nullptr;
};
