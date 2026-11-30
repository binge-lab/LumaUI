#pragma once

#include <LumaUI/Core/CodeDocument.h>
#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/Window/Window.h>
#include <dwrite.h>

namespace LUI
{
    class TextBox;

    // A windowless source editor. Rendering, focus, IME and animation use the
    // containing LumaUI Window; no native edit HWND or private timer is created.
    class CodeEditor final : public Control
    {
    public:
        typedef void (*ChangedHandler)(CodeEditor& sender, void* context);

        CodeEditor();
        ~CodeEditor() override;

        const LKT::String& Text() const noexcept { return m_model.Text(); }
        // Programmatic assignment starts a new document and does not call ChangedHandler.
        bool SetText(const LKT::String& text);
        bool SetText(const wchar_t* text) { return SetText(LKT::String(text)); }
        void SetLanguage(CodeLanguage value);
        CodeLanguage Language() const noexcept { return m_model.Language(); }
        void SetTabSize(int value);
        int TabSize() const noexcept { return m_model.TabSize(); }
        void SetMaxLength(int value);
        int MaxLength() const noexcept { return m_model.MaxLength(); }
        void SetFontSize(float value);
        float FontSize() const noexcept { return m_fontSize; }
        void SetFontFamily(const LKT::String& value);
        const LKT::String& FontFamily() const noexcept { return m_fontFamily; }

        void SetReadOnly(bool value);
        bool IsReadOnly() const noexcept { return m_readOnly; }
        void SetEnabled(bool value);
        bool IsInputEnabled() const noexcept override;
        void SetShowLineNumbers(bool value);
        bool ShowLineNumbers() const noexcept { return m_showLineNumbers; }
        void SetFoldingEnabled(bool value);
        bool FoldingEnabled() const noexcept { return m_foldingEnabled; }
        void SetSyntaxHighlighting(bool value);
        bool SyntaxHighlighting() const noexcept { return m_syntaxHighlighting; }
        void SetContextMenuEnabled(bool value);
        bool ContextMenuEnabled() const noexcept { return m_contextMenuEnabled; }

        int SelectionStart() const noexcept { return m_model.SelectionStart(); }
        int SelectionLength() const noexcept { return m_model.SelectionEnd() - m_model.SelectionStart(); }
        int CaretIndex() const noexcept { return m_model.Caret(); }
        int SelectionAnchor() const noexcept { return m_model.Anchor(); }
        float VerticalOffset() const noexcept { return static_cast<float>(m_topRow) * m_rowHeight; }
        float HorizontalOffset() const noexcept { return static_cast<float>(m_left); }
        bool HasComposition() const noexcept { return m_composing; }
        LKT::String SelectedText() const { return m_model.SelectedText(); }
        // Selection endpoints are document offsets, never visible-row offsets.
        // A negative last endpoint selects through the end of the document.
        void Select(int first, int last);
        void SelectLine(unsigned int line, unsigned int column);
        bool InsertText(const LKT::String& text);
        bool Copy(bool cut = false);
        bool Paste();
        bool DeleteSelection();
        bool Undo();
        bool Redo();
        void ClearUndoHistory();
        bool CanUndo() const noexcept { return CanModify() && m_model.CanUndo(); }
        bool CanRedo() const noexcept { return CanModify() && m_model.CanRedo(); }
        bool Format(LKT::String& error);
        const LKT::String& LastFormatError() const noexcept { return m_lastFormatError; }
        void FoldAll(bool collapsed);
        bool ToggleFold(int line);
        const CodeDocument& Model() const noexcept { return m_model; }
        void SetChangedHandler(ChangedHandler handler, void* context = nullptr);

        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        void OnPointerWithinChanged(bool value) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnMouseCaptureLost() override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnPreviewKeyDown(KeyEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        void OnTextInput(TextInputEventArgs& args) override;
        void OnImeComposition(ImeCompositionEventArgs& args) override;
        void OnGotFocus(FocusEventArgs& args) override;
        void OnLostFocus(FocusEventArgs& args) override;
        void OnContextMenu(ContextMenuEventArgs& args) override;
        bool GetTextInputCaretRect(Rect& rect) const override;
        CursorKind QueryCursor(Point point) const noexcept override;

    protected:
        Size MeasureOverride(const Size& available) override;
        void ArrangeOverride(const Size& size) override;
        void OnRender(RenderContext& context) override;
        void ResolveAppearanceState(ControlAppearanceState& state) const noexcept override;
        bool IsControlDisabled() const noexcept override { return !IsInputEnabled(); }

    private:
        friend class TextBox;
        struct LineCache
        {
            int line = -1;
            IDWriteTextLayout* layout = nullptr;
        };

        // TextBox owns input and accessibility when this view implements its code mode.
        void SetInputProxy(UIElement* owner);
        bool HasEditorFocus() const noexcept;
        bool CanModify() const noexcept;
        UIElement* InputOwner() const noexcept;
        HWND HostHandle() const { return OwningWindow() ? OwningWindow()->Handle() : nullptr; }
        Point Local(Point point) const { return {point.x - Bounds().x, point.y - Bounds().y}; }
        static void MenuCommand(unsigned int id, void* context);
        bool EnsureGraphics();
        void RefreshPalette();
        void DiscardGraphics();
        void ClearLayouts();
        void UpdateGutter();
        IDWriteTextLayout* Layout(int physicalLine);
        void Changed();
        void UpdateScrollBars();
        void SyncScrollOffsets();
        void EnsureCaretVisible();
        void UpdateCaret();
        void MoveCaret(int offset, bool extend);
        void KeyDown(unsigned int key, bool control, bool shift);
        int HitOffset(Point point);
        int HitLine(Point point) const;
        void MouseSelection(Point point);
        int PageRows() const;
        void Execute(unsigned int command);
        void Tick(ULONGLONG now);

        CodeDocument m_model;
        UIElement* m_inputProxy = nullptr; // Borrowed; TextBox destroys the view before itself.
        ID2D1RenderTarget* m_target = nullptr;
        IDWriteTextFormat* m_format = nullptr;
        // Fourteen token brushes, selection/current row/gutter/numbers, six guide colors.
        ID2D1SolidColorBrush* m_brushes[24]{};
        Color m_palette[24]{};
        bool m_paletteReady = false;
        ID2D1StrokeStyle* m_dash = nullptr;
        LineCache m_cache[96]{};
        unsigned int m_nextCache = 0;
        float m_fontSize = 14.0f;
        LKT::String m_fontFamily = L"Consolas";
        float m_gutter = 66.0f, m_rowHeight = 23.0f, m_charWidth = 8.5f;
        int m_topRow = 0, m_left = 0;
        float m_preferredX = -1.0f;
        bool m_readOnly = false, m_enabled = true;
        bool m_showLineNumbers = true, m_foldingEnabled = true, m_syntaxHighlighting = true;
        bool m_contextMenuEnabled = true;
        bool m_caretCreated = false, m_caretShown = false, m_caretOn = true;
        float m_caretX = 0.0f, m_caretY = 0.0f;
        ULONGLONG m_nextBlink = 0;
        bool m_dragging = false, m_composing = false;
        LKT::String m_composition;
        LKT::String m_lastFormatError;
        Point m_dragPoint{};
        ULONGLONG m_lastDragTick = 0;
        wchar_t m_highSurrogate = 0;
        unsigned int m_dpi = 96;
        ScrollState m_horizontal, m_vertical;
        OverlayScrollBars m_scrollbars;
        ChangedHandler m_change = nullptr;
        void* m_changeContext = nullptr;
    };
}
