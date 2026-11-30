#include <LumaUI/UI/ComboBox.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Core/Application.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <math.h>

namespace LUI
{
    ComboBox::ComboBox()
    {
        SetCornerRadius(8.0f);
        SetClipToBounds(true);
        SetPadding(Thickness(12.0f, 7.0f, 34.0f, 7.0f));
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        SetFocusBorderThickness(2.0f);
    }

    ComboBox::~ComboBox()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
        m_popupList = nullptr;
    }

    bool ComboBox::IsValueSelected(const LKT::String& value) const noexcept
    {
        for (LKT::usize i = 0; i < m_selectedValues.Count(); ++i)
            if (m_selectedValues[i] == value)
                return true;
        return false;
    }

    void ComboBox::RaiseMultiSelectionChanged()
    {
        NotifyPropertyChanged(L"SelectedValues");
        InvalidateLayout();
        InvalidateVisual();
        if (m_multiChanged)
            m_multiChanged(*this, m_multiChangedContext);
    }

    bool ComboBox::AddSelectedValue(const LKT::String& value)
    {
        if (!CheckAccess() || value.IsEmpty() || IsValueSelected(value))
            return false;
        if (!m_allowCustomValues && FindExactItem(value) < 0)
            return false;
        if (!m_selectedValues.Add(value))
            return false;
        RaiseMultiSelectionChanged();
        return true;
    }

    bool ComboBox::RemoveSelectedValueAt(LKT::usize index)
    {
        if (!CheckAccess() || index >= m_selectedValues.Count())
            return false;
        if (!m_selectedValues.RemoveAt(index))
            return false;
        RaiseMultiSelectionChanged();
        return true;
    }

    bool ComboBox::RemoveSelectedValue(const LKT::String& value)
    {
        if (!CheckAccess())
            return false;
        for (LKT::usize i = 0; i < m_selectedValues.Count(); ++i)
            if (m_selectedValues[i] == value)
                return RemoveSelectedValueAt(i);
        return false;
    }

    void ComboBox::ClearSelectedValues()
    {
        if (!CheckAccess() || m_selectedValues.IsEmpty())
            return;
        m_selectedValues.Clear();
        RaiseMultiSelectionChanged();
    }

    void ComboBox::CommitCustomTag()
    {
        if (!m_multiSelect || m_editText.IsEmpty())
            return;
        if (m_allowCustomValues || FindExactItem(m_editText) >= 0)
        {
            AddSelectedValue(m_editText);
            m_editText.Clear();
            m_caret = 0;
            m_editOffsetX = 0.0f;
            NotifyTextChanged();
        }
    }

    float ComboBox::DrawTags(RenderContext& context, bool draw) const
    {
        if (!m_multiSelect || m_selectedValues.IsEmpty())
            return Bounds().x + m_padding.left;
        const Rect b = Bounds();
        float x = b.x + m_padding.left;
        const float top = b.y + (b.height - 26.0f) * 0.5f;
        const float maxX = b.x + b.width - m_padding.right - 28.0f;
        const Color fill = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const Color text = EffectiveForeground();
        const Color close = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        for (LKT::usize i = 0; i < m_selectedValues.Count(); ++i)
        {
            const float width =
                LKT::Max(48.0f, static_cast<float>(m_selectedValues[i].Length()) * m_fontSize * 0.54f + 30.0f);
            if (x + width > maxX)
                break;
            Rect tag{x, top, width, 26.0f};
            if (draw)
            {
                context.FillRoundedRectangle(tag, 6.0f, fill);
                context.DrawRoundedRectangle(tag, 6.0f, border, 1.0f);
                Rect tr{tag.x + 8.0f, tag.y, LKT::Max(0.0f, tag.width - 27.0f), tag.height};
                context.DrawText(m_selectedValues[i],
                                 tr,
                                 LKT::Max(11.0f, m_fontSize * 0.86f),
                                 text,
                                 DWRITE_TEXT_ALIGNMENT_LEADING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                Icon::DrawNamed(context, L"Close", {tag.x + tag.width - 18.0f, tag.y + 7.0f, 12.0f, 12.0f}, close);
            }
            x += width + 5.0f;
        }
        return x;
    }

    int ComboBox::HitTagClose(Point point) const noexcept
    {
        if (!m_multiSelect)
            return -1;
        const Rect b = Bounds();
        float x = b.x + m_padding.left;
        const float top = b.y + (b.height - 26.0f) * 0.5f;
        const float maxX = b.x + b.width - m_padding.right - 28.0f;
        for (LKT::usize i = 0; i < m_selectedValues.Count(); ++i)
        {
            const float width =
                LKT::Max(48.0f, static_cast<float>(m_selectedValues[i].Length()) * m_fontSize * 0.54f + 30.0f);
            if (x + width > maxX)
                break;
            Rect close{x + width - 23.0f, top + 2.0f, 21.0f, 22.0f};
            if (close.Contains(point))
                return static_cast<int>(i);
            x += width + 5.0f;
        }
        return -1;
    }

    int ComboBox::FindExactItem(const LKT::String& value) const noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
            if (m_items[i] == value)
                return static_cast<int>(i);
        return -1;
    }

    void ComboBox::NotifyTextChanged()
    {
        NotifyPropertyChanged(L"Text");
        InvalidateVisual();
        if (m_textChanged)
            m_textChanged(*this, m_editText, m_textChangedContext);
    }

    void ComboBox::SetEditable(bool value) noexcept
    {
        if (!CheckAccess() || m_editable == value)
            return;
        m_editable = value;
        if (m_editable && m_editText.IsEmpty())
        {
            const LKT::String* item = SelectedItem();
            if (item)
            {
                m_editText = *item;
                m_caret = m_editText.Length();
            }
        }
        m_editOffsetX = 0.0f;
        if (OwningWindow())
        {
            if (m_editable && IsFocused())
                RestartCaretBlink();
            else
                OwningWindow()->UnregisterAnimationClient(this);
        }
        NotifyPropertyChanged(L"IsEditable");
        InvalidateVisual();
    }

    bool ComboBox::SetSelectedIndex(int index)
    {
        if (!Selector::SetSelectedIndex(index))
            return false;
        if (index >= 0)
        {
            const LKT::String* item = SelectedItem();
            if (item && m_editText != *item)
            {
                m_editText = *item;
                m_caret = m_editText.Length();
                m_editOffsetX = 0.0f;
                NotifyTextChanged();
                EnsureCaretVisible();
            }
        }
        return true;
    }

    void ComboBox::SetText(const LKT::String& value)
    {
        if (!CheckAccess() || m_editText == value)
            return;
        m_editText = value;
        m_caret = m_editText.Length();
        m_editOffsetX = 0.0f;
        const int exact = FindExactItem(value);
        if (exact != m_selectedIndex)
            Selector::SetSelectedIndex(exact);
        NotifyTextChanged();
        EnsureCaretVisible();
    }

    void ComboBox::ReplaceTextRange(LKT::usize start, LKT::usize length, const LKT::String& replacement)
    {
        start = LKT::Min(start, m_editText.Length());
        length = LKT::Min(length, m_editText.Length() - start);
        LKT::String next = m_editText.SubString(0, start);
        next.Append(replacement);
        if (start + length < m_editText.Length())
            next.Append(m_editText.CStr() + start + length, m_editText.Length() - start - length);
        m_editText = next;
        m_caret = start + replacement.Length();
        const int exact = FindExactItem(m_editText);
        if (exact != m_selectedIndex)
            Selector::SetSelectedIndex(exact);
        NotifyTextChanged();
        EnsureCaretVisible();
    }

    Rect ComboBox::EditViewportRect() const noexcept
    {
        Rect rect = Bounds();
        float left = m_padding.left;
        if (m_multiSelect && !m_selectedValues.IsEmpty())
        {
            float x = Bounds().x + m_padding.left;
            const float maxX = Bounds().x + Bounds().width - m_padding.right - 28.0f;
            for (LKT::usize i = 0; i < m_selectedValues.Count(); ++i)
            {
                const float width =
                    LKT::Max(48.0f, static_cast<float>(m_selectedValues[i].Length()) * m_fontSize * 0.54f + 30.0f);
                if (x + width > maxX)
                    break;
                x += width + 5.0f;
            }
            left = LKT::Max(left, x - Bounds().x + 2.0f);
        }
        rect.x += left;
        rect.width = LKT::Max(0.0f, rect.width - left - m_padding.right);
        rect.y += m_padding.top;
        rect.height = LKT::Max(0.0f, rect.height - m_padding.top - m_padding.bottom);
        return rect;
    }

    Rect ComboBox::EditTextLayoutRect() const
    {
        const Rect viewport = EditViewportRect();
        if (viewport.width <= 4.0f || viewport.height <= 0.0f)
            return {viewport.x, viewport.y, 0.0f, 0.0f};

        float lineHeight = m_fontSize * 1.35f;
        float textWidth = 0.0f;
        Application* app = Application::Current();
        if (app && app->DWriteFactory())
        {
            RenderContext context(nullptr, app->DWriteFactory());
            const Size sample = context.MeasureText(LKT::String(L"Mg"), m_fontSize, 1000.0f, 1000.0f, false);
            const Size measured = context.MeasureText(m_editText, m_fontSize, 100000.0f, 1000.0f, false);
            lineHeight = LKT::Max(lineHeight, LKT::Max(sample.height, measured.height));
            textWidth = LKT::Max(0.0f, measured.width);
        }

        // Use one origin and one finite layout for drawing, caret positioning and
        // pointer hit testing. The viewport performs the horizontal clipping.
        return {viewport.x + 2.0f - m_editOffsetX,
                viewport.y + (viewport.height - lineHeight) * 0.5f,
                LKT::Max(viewport.width - 4.0f, textWidth + 4.0f),
                lineHeight};
    }

    bool ComboBox::CalculateCaretRect(LKT::usize index, Rect& rect) const
    {
        const Rect viewport = EditViewportRect();
        if (viewport.width <= 4.0f || viewport.height <= 0.0f)
            return false;

        const Rect layout = EditTextLayoutRect();
        Application* app = Application::Current();
        if (m_editText.IsEmpty() || !app || !app->DWriteFactory())
        {
            const float height = LKT::Min(viewport.height, layout.height);
            rect = {layout.x, viewport.y + (viewport.height - height) * 0.5f, 1.2f, height};
            return height > 0.0f;
        }

        RenderContext context(nullptr, app->DWriteFactory());
        Rect nativeCaret{};
        if (!context.HitTestTextPosition(
                m_editText, m_fontSize, layout, LKT::Min(index, m_editText.Length()), false, false, nativeCaret))
            return false;

        const float top = LKT::Max(viewport.y, nativeCaret.y);
        const float bottom = LKT::Min(viewport.y + viewport.height, nativeCaret.y + nativeCaret.height);
        rect = {nativeCaret.x, top, 1.2f, LKT::Max(0.0f, bottom - top)};
        return rect.height > 0.0f;
    }

    LKT::usize ComboBox::HitTestCaret(Point point) const
    {
        if (m_editText.IsEmpty())
            return 0;
        Application* app = Application::Current();
        if (!app || !app->DWriteFactory())
            return m_editText.Length();

        const Rect layout = EditTextLayoutRect();
        if (layout.width <= 0.0f || layout.height <= 0.0f)
            return m_editText.Length();

        RenderContext context(nullptr, app->DWriteFactory());
        LKT::usize position = 0;
        bool trailing = false;
        if (!context.HitTestTextPoint(m_editText, m_fontSize, layout, point, false, position, trailing))
            return m_editText.Length();
        return LKT::Min(position, m_editText.Length());
    }

    void ComboBox::ReconcileEditScrollOffset()
    {
        const Rect viewport = EditViewportRect();
        // XAML assigns Text/SelectedIndex before the first Arrange. A zero-width
        // viewport is not horizontal overflow. Never calculate scrolling from it.
        if (!m_editable || m_editText.IsEmpty() ||
            viewport.width <= 4.0f || viewport.height <= 0.0f)
        {
            m_editOffsetX = 0.0f;
            return;
        }

        Application* app = Application::Current();
        if (!app || !app->DWriteFactory())
        {
            m_editOffsetX = 0.0f;
            return;
        }

        RenderContext context(nullptr, app->DWriteFactory());
        const Size measured = context.MeasureText(m_editText, m_fontSize, 100000.0f, 1000.0f, false);
        const float availableWidth = viewport.width - 4.0f;
        const float maximumOffset = LKT::Max(0.0f, measured.width - availableWidth);
        m_editOffsetX = LKT::Clamp(m_editOffsetX, 0.0f, maximumOffset);
        // Unfocused controls retain a valid reading position but must not scroll
        // themselves to the insertion point merely because layout was requested.
        if (maximumOffset <= 0.0f || !IsFocused())
            return;

        Rect caret{};
        if (!CalculateCaretRect(m_caret, caret))
            return;
        const float leftLimit = viewport.x + 2.0f;
        const float rightLimit = viewport.x + viewport.width - 2.0f;
        if (caret.x < leftLimit)
            m_editOffsetX -= leftLimit - caret.x;
        else if (caret.x > rightLimit)
            m_editOffsetX += caret.x - rightLimit;
        m_editOffsetX = LKT::Clamp(m_editOffsetX, 0.0f, maximumOffset);
    }

    void ComboBox::EnsureCaretVisible()
    {
        if (!m_editable)
            return;
        RestartCaretBlink();
        ReconcileEditScrollOffset();
    }

    bool ComboBox::IsOpen() const noexcept
    {
        return OwningWindow() && OwningWindow()->IsPopupOpenFor(this);
    }

    void ComboBox::SetOpen(bool value)
    {
        if (!CheckAccess())
            return;
        if (value)
            OpenDropDown();
        else
            CloseDropDown();
    }

    bool ComboBox::OpenDropDown()
    {
        if (!CheckAccess() || !OwningWindow() || m_items.IsEmpty())
            return false;
        if (IsOpen())
            return true;

        ListView* list = new ListView();
        if (!list)
            return false;
        list->SetViewMode(ListViewMode::List);
        list->SetListLayout(ListViewListLayout::SingleColumn);
        list->SetPadding({4.0f, 4.0f, 4.0f, 4.0f});
        list->SetAlternatingRows(false);
        list->SetGridLinesVisible(false);
        list->SetCornerRadius(6.0f);
        list->SetRowHeight(m_itemHeight);
        list->SetFontSize(m_fontSize);

        if (m_multiSelect)
        {
            // A multi-select popup is a set, not a second copy of the source list.
            // Keep the first occurrence of each value so one value can appear and
            // be selected only once even when Items contains duplicates.
            LKT::StringArray popupValues;
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
            {
                bool duplicate = false;
                for (LKT::usize j = 0; j < popupValues.Count(); ++j)
                {
                    if (popupValues[j] == m_items[i])
                    {
                        duplicate = true;
                        break;
                    }
                }
                if (!duplicate && popupValues.Add(m_items[i]))
                    list->AddItem(m_items[i]);
            }
            list->SetSelectedIndex(-1);
            list->SetSelectionVisualEnabled(false);
            list->SetItemMarkedHandler(&ComboBox::OnPopupItemMarked, this);
            list->SetItemInvokedHandler(&ComboBox::OnPopupItemInvoked, this);
        }
        else
        {
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
                list->AddItem(m_items[i]);
            list->SetSelectedIndex(m_selectedIndex);
            list->SetItemInvokedHandler(&ComboBox::OnPopupSingleInvoked, this);
        }

        const int rows = LKT::Min(m_dropDownRows, static_cast<int>(list->ItemCount()));
        const float popupHeight = LKT::Max(m_itemHeight + 8.0f, rows * m_itemHeight + 8.0f);
        Rect popupBounds{Bounds().x, Bounds().y + Bounds().height + 2.0f, LKT::Max(80.0f, Bounds().width), popupHeight};
        // Publish the popup pointer only after Window accepts ownership.
        // ShowPopup may synchronously destroy a previous popup.
        m_popupList = nullptr;
        const bool preserveEditFocus = m_editable || m_multiSelect;
        if (preserveEditFocus)
            list->SetFocusable(false);
        if (!OwningWindow()->ShowPopup(list, popupBounds, this, preserveEditFocus))
            return false;
        m_popupList = list;
        if (!preserveEditFocus)
            list->Focus();
        InvalidateVisual();
        return true;
    }

    void ComboBox::CloseDropDown()
    {
        if (!CheckAccess())
            return;
        if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            OwningWindow()->ClosePopup();
        m_popupList = nullptr;
        InvalidateVisual();
    }

    void ComboBox::OnPopupSingleInvoked(ListView&, int newIndex, const LKT::String&, void* context)
    {
        ComboBox* combo = static_cast<ComboBox*>(context);
        if (!combo)
            return;
        combo->SetSelectedIndex(newIndex);
        combo->CloseDropDown();
    }

    bool ComboBox::OnPopupItemMarked(ListView&, int index, const LKT::String& value, void* context)
    {
        ComboBox* combo = static_cast<ComboBox*>(context);
        return combo && index >= 0 && combo->IsValueSelected(value);
    }

    void ComboBox::OnPopupItemInvoked(ListView& list, int index, const LKT::String& value, void* context)
    {
        ComboBox* combo = static_cast<ComboBox*>(context);
        if (!combo || index < 0)
            return;
        if (combo->IsValueSelected(value))
            combo->RemoveSelectedValue(value);
        else
            combo->AddSelectedValue(value);
        // The popup stays open in multi-select mode. Repaint it immediately so
        // the check mark/selection surface always matches the tag collection.
        list.InvalidateVisual();
        combo->m_editText.Clear();
        combo->m_caret = 0;
        combo->m_editOffsetX = 0.0f;
        combo->NotifyTextChanged();
        combo->Focus();
    }

    void ComboBox::OnMouseDown(MouseEventArgs& args)
    {
        Focus();
        if (m_multiSelect)
        {
            const int closeIndex = HitTagClose(args.position);
            if (closeIndex >= 0)
            {
                RemoveSelectedValueAt(static_cast<LKT::usize>(closeIndex));
                args.handled = true;
                return;
            }
        }
        const float arrowArea = 32.0f;
        if (!m_editable || args.position.x >= Bounds().x + Bounds().width - arrowArea)
        {
            SetOpen(!IsOpen());
        }
        else
        {
            m_caret = HitTestCaret(args.position);
            EnsureCaretVisible();
            InvalidateVisual();
        }
        args.handled = true;
    }

    void ComboBox::OnKeyDown(KeyEventArgs& args)
    {
        const int last = static_cast<int>(m_items.Count()) - 1;
        if (args.virtualKey == VK_F4 || (args.alt && args.virtualKey == VK_DOWN))
        {
            SetOpen(!IsOpen());
            args.handled = true;
        }
        else if (args.virtualKey == VK_ESCAPE && IsOpen())
        {
            CloseDropDown();
            args.handled = true;
        }
        else if (IsOpen() && m_popupList &&
                 (args.virtualKey == VK_UP || args.virtualKey == VK_DOWN || args.virtualKey == VK_PRIOR ||
                  args.virtualKey == VK_NEXT || (args.virtualKey == VK_RETURN && m_popupList->SelectedIndex() >= 0)))
        {
            // Editing focus stays in the ComboBox; only list highlight/invocation is routed.
            m_popupList->OnKeyDown(args);
        }
        else if (m_editable)
        {
            if (args.virtualKey == VK_LEFT)
            {
                if (m_caret > 0)
                    --m_caret;
                EnsureCaretVisible();
                InvalidateVisual();
                args.handled = true;
            }
            else if (args.virtualKey == VK_RIGHT)
            {
                if (m_caret < m_editText.Length())
                    ++m_caret;
                EnsureCaretVisible();
                InvalidateVisual();
                args.handled = true;
            }
            else if (args.virtualKey == VK_HOME)
            {
                m_caret = 0;
                EnsureCaretVisible();
                InvalidateVisual();
                args.handled = true;
            }
            else if (args.virtualKey == VK_END)
            {
                m_caret = m_editText.Length();
                EnsureCaretVisible();
                InvalidateVisual();
                args.handled = true;
            }
            else if (args.virtualKey == VK_BACK)
            {
                if (m_caret > 0)
                    ReplaceTextRange(m_caret - 1, 1, LKT::String());
                else if (m_multiSelect && m_editText.IsEmpty() && !m_selectedValues.IsEmpty())
                    RemoveSelectedValueAt(m_selectedValues.Count() - 1);
                args.handled = true;
            }
            else if (args.virtualKey == VK_DELETE && m_caret < m_editText.Length())
            {
                ReplaceTextRange(m_caret, 1, LKT::String());
                args.handled = true;
            }
            else if (args.virtualKey == VK_DOWN && !IsOpen())
            {
                OpenDropDown();
                args.handled = true;
            }
            else if (args.virtualKey == VK_RETURN)
            {
                if (m_multiSelect)
                {
                    CommitCustomTag();
                    args.handled = true;
                }
                else if (IsOpen())
                {
                    CloseDropDown();
                    args.handled = true;
                }
            }
        }
        else if (args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE)
        {
            SetOpen(!IsOpen());
            args.handled = true;
        }
        else if (!IsOpen() && args.virtualKey == VK_UP && last >= 0)
        {
            SetSelectedIndex(m_selectedIndex <= 0 ? 0 : m_selectedIndex - 1);
            args.handled = true;
        }
        else if (!IsOpen() && args.virtualKey == VK_DOWN && last >= 0)
        {
            SetSelectedIndex(m_selectedIndex < 0 ? 0 : LKT::Min(last, m_selectedIndex + 1));
            args.handled = true;
        }
    }

    void ComboBox::OnTextInput(TextInputEventArgs& args)
    {
        if (!m_editable || args.character < 0x20 || args.character == 0x7F)
            return;
        wchar_t text[2]{args.character, 0};
        ReplaceTextRange(m_caret, 0, LKT::String(text));
        args.handled = true;
    }

    void ComboBox::OnImeComposition(ImeCompositionEventArgs& args)
    {
        if (!m_editable || !args.committed || args.text.IsEmpty())
            return;
        ReplaceTextRange(m_caret, 0, args.text);
        args.handled = true;
    }

    bool ComboBox::GetTextInputCaretRect(Rect& rect) const
    {
        if (!m_editable || !IsFocused())
            return false;
        return CalculateCaretRect(m_caret, rect);
    }

    bool ComboBox::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        if (!Focusable() || Bounds().width <= 0.0f || Bounds().height <= 0.0f)
            return false;
        rect = Bounds();
        cornerRadius = CornerRadius();
        return true;
    }

    void ComboBox::RestartCaretBlink()
    {
        m_caretEpoch = ::GetTickCount64();
        m_caretVisible = true;
        if (OwningWindow() && m_editable && IsFocused())
            OwningWindow()->RegisterAnimationClient(this);
    }

    void ComboBox::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        Selector::AttachToWindow(window);
        if (window && m_editable && IsFocused())
            RestartCaretBlink();
    }

    void ComboBox::OnGotFocus(FocusEventArgs&)
    {
        RestartCaretBlink();
        EnsureCaretVisible();
        InvalidateVisual();
    }

    void ComboBox::OnLostFocus(FocusEventArgs&)
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
        m_caretVisible = false;
        ReconcileEditScrollOffset();
        InvalidateVisual();
    }

    void ComboBox::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_editable || !IsFocused())
            return;
        const bool visible = ((now >= m_caretEpoch ? now - m_caretEpoch : 0) / 500ull) % 2ull == 0;
        if (visible != m_caretVisible)
        {
            m_caretVisible = visible;
            InvalidateAnimationVisual();
        }
    }

    Size ComboBox::MeasureOverride(const Size& availableSize)
    {
        const float height =
            LKT::Min(availableSize.height, LKT::Max(38.0f, m_itemHeight + m_padding.top + m_padding.bottom));
        return {LKT::Min(availableSize.width, 220.0f), height};
    }

    void ComboBox::ArrangeOverride(const Size& finalSize)
    {
        Selector::ArrangeOverride(finalSize);
        // Layout may change width, font, Padding or the area left after tags.
        // Reconcile without restarting blink, invalidating layout or dispatching input.
        ReconcileEditScrollOffset();
    }

    void ComboBox::OnRender(RenderContext& context)
    {
        const Color textColor = EffectiveForeground();
        const LKT::String* selected = SelectedItem();
        const LKT::String& display = m_editable ? m_editText : (selected ? *selected : m_editText);
        if (m_multiSelect)
            DrawTags(context, true);
        const Rect viewport = EditViewportRect();
        if (viewport.width > 0.0f && viewport.height > 0.0f)
        {
            context.PushClip(viewport);
            // Back has already been painted exactly once by Control. Repainting
            // it here both compounded alpha and attempted to hide clipped glyphs.
            if (!display.IsEmpty())
            {
                const Rect draw = m_editable ? EditTextLayoutRect() : viewport;
                if (draw.width > 0.0f && draw.height > 0.0f)
                {
                    context.DrawText(display, draw, m_fontSize, textColor,
                                     DWRITE_TEXT_ALIGNMENT_LEADING,
                                     m_editable ? DWRITE_PARAGRAPH_ALIGNMENT_NEAR
                                                : DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                }
            }
            if (m_editable && IsFocused() && m_caretVisible)
            {
                Rect caret{};
                if (CalculateCaretRect(m_caret, caret))
                {
                    const float scale = OwningWindow() ? OwningWindow()->Dpi() / 96.0f : 1.0f;
                    const float safeScale = LKT::Max(0.25f, scale);
                    const float pixel = 1.0f / safeScale;
                    caret.x = floorf(caret.x * safeScale + 0.5f) / safeScale;
                    caret.y = ceilf(caret.y * safeScale) / safeScale;
                    caret.width = pixel;
                    caret.height = floorf(caret.height * safeScale) / safeScale;
                    if (caret.x >= viewport.x && caret.x + pixel <= viewport.x + viewport.width)
                        context.FillRectangle(caret, textColor);
                }
            }
            context.PopClip();
        }
        const Rect arrowRect{Bounds().x + Bounds().width - 25.0f,
                             Bounds().y + Bounds().height * 0.5f - 8.0f, 16.0f, 16.0f};
        Icon::DrawNamed(context, IsOpen() ? L"Up" : L"Down", arrowRect, textColor);
    }

    CursorKind ComboBox::QueryCursor(Point point) const noexcept
    {
        if (HitTagClose(point) >= 0)
            return CursorKind::Hand;
        return m_editable && EditViewportRect().Contains(point) ? CursorKind::IBeam : CursorKind::Hand;
    }

}
