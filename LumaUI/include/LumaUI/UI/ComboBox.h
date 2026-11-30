#pragma once

#include <LumaUI/UI/Selector.h>
#include <LumaKit/Text/StringArray.h>

namespace LUI
{
    class ListView;

    class ComboBox final : public Selector
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*TextChangedHandler)(ComboBox& sender, const LKT::String& text, void* context);
        typedef void (*MultiSelectionChangedHandler)(ComboBox& sender, void* context);

        ComboBox();
        ~ComboBox() override;

        void SetDropDownRows(int value) noexcept
        {
            if (!CheckAccess())
                return;
            m_dropDownRows = value < 1 ? 1 : value;
        }

        bool SetSelectedIndex(int index) override;

        void SetEditable(bool value) noexcept;

        bool IsEditable() const noexcept
        {
            return m_editable;
        }

        void SetText(const LKT::String& value);

        void SetText(const wchar_t* value)
        {
            SetText(LKT::String(value));
        }

        const LKT::String& Text() const noexcept
        {
            return m_editText;
        }

        void SetTextChangedHandler(TextChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_textChanged = handler;
                m_textChangedContext = context;
            }
        }

        void SetMultiSelect(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_multiSelect = value;
                if (value)
                    m_editable = true;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        bool MultiSelect() const noexcept
        {
            return m_multiSelect;
        }

        void SetAllowCustomValues(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_allowCustomValues = value;
                if (value)
                    m_editable = true;
            }
        }

        bool AllowCustomValues() const noexcept
        {
            return m_allowCustomValues;
        }

        const LKT::StringArray& SelectedValues() const noexcept
        {
            return m_selectedValues;
        }

        bool AddSelectedValue(const LKT::String& value);
        bool RemoveSelectedValue(const LKT::String& value);
        bool RemoveSelectedValueAt(LKT::usize index);
        void ClearSelectedValues();
        bool IsValueSelected(const LKT::String& value) const noexcept;

        void SetMultiSelectionChangedHandler(MultiSelectionChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_multiChanged = handler;
                m_multiChangedContext = context;
            }
        }

        bool IsOpen() const noexcept;
        void SetOpen(bool value);
        void CloseDropDown();

        void OnMouseDown(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        void OnTextInput(TextInputEventArgs& args) override;
        void OnImeComposition(ImeCompositionEventArgs& args) override;
        bool GetTextInputCaretRect(Rect& rect) const override;
        void OnGotFocus(FocusEventArgs& args) override;
        void OnLostFocus(FocusEventArgs& args) override;
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        static void OnPopupSingleInvoked(ListView& sender, int newIndex, const LKT::String& value, void* context);
        static void OnPopupItemInvoked(ListView& sender, int index, const LKT::String& value, void* context);
        static bool OnPopupItemMarked(ListView& sender, int index, const LKT::String& value, void* context);
        bool OpenDropDown();
        int FindExactItem(const LKT::String& value) const noexcept;
        void ReplaceTextRange(LKT::usize start, LKT::usize length, const LKT::String& replacement);
        void NotifyTextChanged();
        Rect EditViewportRect() const noexcept;
        Rect EditTextLayoutRect() const;
        void ReconcileEditScrollOffset();
        bool CalculateCaretRect(LKT::usize index, Rect& rect) const;
        LKT::usize HitTestCaret(Point point) const;
        void EnsureCaretVisible();
        void RestartCaretBlink();
        int HitTagClose(Point point) const noexcept;
        float DrawTags(RenderContext& context, bool draw) const;
        void CommitCustomTag();
        void RaiseMultiSelectionChanged();

        int m_dropDownRows = 6;
        bool m_multiSelect = false;
        bool m_allowCustomValues = false;
        LKT::StringArray m_selectedValues;
        MultiSelectionChangedHandler m_multiChanged = nullptr;
        void* m_multiChangedContext = nullptr;
        mutable int m_hoverTagClose = -1;
        ListView* m_popupList = nullptr;
        bool m_editable = false;
        LKT::String m_editText;
        LKT::usize m_caret = 0;
        float m_editOffsetX = 0.0f;
        unsigned long long m_caretEpoch = 0;
        bool m_caretVisible = true;
        TextChangedHandler m_textChanged = nullptr;
        void* m_textChangedContext = nullptr;
    };
}
