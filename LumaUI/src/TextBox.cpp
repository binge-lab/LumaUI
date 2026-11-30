#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/CodeEditor.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Core/Application.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>
#include <wchar.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <float.h>
#include <wctype.h>

namespace LUI
{
    TextBox::TextBox()
    {
        SetFocusable(true);
        SetClipToBounds(true);
        m_foreground = Color::White();
        m_cornerRadius = 8.0f;
        m_padding = Thickness(12.0f, 8.0f, 12.0f, 8.0f);
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        SetFocusBorderThickness(2.0f);
        m_overlay.SetStates(&m_horizontalScroll, &m_verticalScroll);
    }

    TextBox::~TextBox()
    {
        if (OwningWindow())
            OwningWindow()->DetachPopupOwner(this);
        if (m_codeEditor)
        {
            m_codeEditor->SetChangedHandler(nullptr);
            m_codeEditor->AttachToWindow(nullptr);
            m_codeEditor->SetInputProxy(nullptr);
            m_codeEditor->SetParent(nullptr);
            delete m_codeEditor;
            m_codeEditor = nullptr;
        }
        ClearUndoHistory();
    }

    bool TextBox::SetCodeLanguage(CodeLanguage value)
    {
        if (!CheckAccess() || value < CodeLanguage::PlainText || value > CodeLanguage::Xml)
            return false;
        if (value == m_codeLanguage)
            return true;
        if (value == CodeLanguage::PlainText)
        {
            SyncCodeSelection();
            if (m_codeEditor)
                m_codeEditor->ClearUndoHistory();
            m_codeLanguage = value;
            if (m_codeEditor)
            {
                FocusEventArgs lost{};
                m_codeEditor->OnLostFocus(lost);
                m_codeEditor->AttachToWindow(nullptr);
                m_codeEditor->SetInputProxy(nullptr);
            }
            m_acceptsReturn = m_beforeCodeReturn;
            m_wordWrap = m_beforeCodeWrap;
            ClearUndoHistory();
        }
        else
        {
            // Mode conflicts fail before changing data or current input rules.
            if (m_password || IsNumberMode() || IsMaskedInput() ||
                m_inputFormat != TextInputFormat::None || m_inputEditMode == InputEditMode::Masked)
                return false;
            const bool entering = !IsCodeMode();
            if (!m_codeEditor)
                m_codeEditor = new CodeEditor();
            m_codeEditor->SetMaxLength(m_maxLength);
            if (entering && !m_codeEditor->SetText(m_text))
                return false;
            if (entering)
            {
                m_beforeCodeReturn = m_acceptsReturn;
                m_beforeCodeWrap = m_wordWrap;
                ClearUndoHistory();
                m_codeEditor->ClearUndoHistory();
            }
            m_codeLanguage = value;
            m_acceptsReturn = true;
            m_wordWrap = false;
            m_composition.Clear();
            CloseSuggestionPopup();
            m_suggestionsEnabled = false;
            m_codeEditor->SetParent(this);
            m_codeEditor->SetInputProxy(this);
            m_codeEditor->SetLanguage(value);
            m_codeEditor->SetChangedHandler(&TextBox::OnCodeTextChanged, this);
            SyncCodeOptions();
            m_codeEditor->AttachToWindow(OwningWindow());
            ArrangeCodeEditor();
            if (entering)
                m_codeEditor->Select(static_cast<int>(m_selectionAnchor), static_cast<int>(m_caretIndex));
            if (IsFocused())
            {
                FocusEventArgs got{};
                m_codeEditor->OnGotFocus(got);
            }
        }
        InvalidateLayout();
        InvalidateVisual();
        NotifyPropertyChanged(L"CodeLanguage");
        return true;
    }

    void TextBox::AttachToWindow(Window* window)
    {
        Control::AttachToWindow(window);
        if (m_codeEditor)
            m_codeEditor->AttachToWindow(IsCodeMode() ? window : nullptr);
    }

    void TextBox::SyncCodeOptions() noexcept
    {
        if (!m_codeEditor || !IsCodeMode())
            return;
        m_codeEditor->SetReadOnly(m_readOnly);
        m_codeEditor->SetEnabled(m_enabled);
        m_codeEditor->SetFontSize(m_fontSize);
        m_codeEditor->SetTabSize(m_codeTabSize);
        m_codeEditor->SetMaxLength(m_maxLength);
        m_codeEditor->SetShowLineNumbers(m_showLineNumbers);
        m_codeEditor->SetFoldingEnabled(m_codeFolding);
        m_codeEditor->SetSyntaxHighlighting(m_syntaxHighlighting);
    }

    void TextBox::ArrangeCodeEditor()
    {
        if (!IsCodeMode() || !m_codeEditor)
            return;
        const Rect b = Bounds();
        const float left = LKT::Max(2.0f, m_padding.left);
        const float top = LKT::Max(2.0f, m_padding.top);
        const Rect inner{b.x + left, b.y + top,
                         LKT::Max(0.0f, b.width - left - LKT::Max(2.0f, m_padding.right)),
                         LKT::Max(0.0f, b.height - top - LKT::Max(2.0f, m_padding.bottom))};
        m_codeEditor->Measure({inner.width, inner.height});
        m_codeEditor->Arrange(inner);
    }

    void TextBox::ArrangeOverride(const Size&)
    {
        ArrangeCodeEditor();
    }

    void TextBox::SyncCodeSelection() noexcept
    {
        if (!m_codeEditor || !IsCodeMode())
            return;
        m_caretIndex = static_cast<LKT::usize>(m_codeEditor->CaretIndex());
        m_selectionAnchor = static_cast<LKT::usize>(m_codeEditor->SelectionAnchor());
    }

    void TextBox::OnCodeTextChanged(CodeEditor& sender, void* context)
    {
        TextBox* self = static_cast<TextBox*>(context);
        if (!self || !self->IsCodeMode())
            return;
        self->m_text = sender.Text();
        self->SyncCodeSelection();
        self->InvalidateLayout();
        self->InvalidateVisual();
        self->RaiseTextChanged();
    }

    bool TextBox::FormatCode(LKT::String& error)
    {
        if (!CheckAccess() || !IsCodeMode() || !m_codeEditor)
        {
            error = L"Code mode is not enabled.";
            return false;
        }
        return m_codeEditor->Format(error);
    }

    void TextBox::FoldAllCode(bool collapsed)
    {
        if (CheckAccess() && IsCodeMode() && m_codeEditor)
            m_codeEditor->FoldAll(collapsed);
    }

    LKT::String TextBox::CodeFormatError() const
    {
        return IsCodeMode() && m_codeEditor ? m_codeEditor->LastFormatError() : LKT::String();
    }

    bool TextBox::ToggleCodeFold(int line)
    {
        return CheckAccess() && IsCodeMode() && m_codeEditor && m_codeEditor->ToggleFold(line);
    }

    const CodeDocument* TextBox::CodeModel() const noexcept
    {
        return IsCodeMode() && m_codeEditor ? &m_codeEditor->Model() : nullptr;
    }

    void TextBox::SetCodeTabSize(int value) noexcept
    {
        if (!CheckAccess()) return;
        m_codeTabSize = LKT::Clamp(value, 1, 16);
        SyncCodeOptions();
        NotifyPropertyChanged(L"CodeTabSize");
    }

    void TextBox::SetShowLineNumbers(bool value) noexcept
    {
        if (!CheckAccess()) return;
        m_showLineNumbers = value;
        SyncCodeOptions();
        NotifyPropertyChanged(L"ShowLineNumbers");
    }

    void TextBox::SetCodeFolding(bool value) noexcept
    {
        if (!CheckAccess()) return;
        m_codeFolding = value;
        SyncCodeOptions();
        NotifyPropertyChanged(L"CodeFolding");
    }

    void TextBox::SetSyntaxHighlighting(bool value) noexcept
    {
        if (!CheckAccess()) return;
        m_syntaxHighlighting = value;
        SyncCodeOptions();
        NotifyPropertyChanged(L"SyntaxHighlighting");
    }

    LKT::usize TextBox::CaretIndex() const noexcept
    {
        return IsCodeMode() && m_codeEditor ? static_cast<LKT::usize>(m_codeEditor->CaretIndex()) : m_caretIndex;
    }

    float TextBox::VerticalOffset() const noexcept
    {
        return IsCodeMode() && m_codeEditor ? m_codeEditor->VerticalOffset() : m_verticalScroll.Offset();
    }

    float TextBox::HorizontalOffset() const noexcept
    {
        return IsCodeMode() && m_codeEditor ? m_codeEditor->HorizontalOffset() : m_horizontalScroll.Offset();
    }

    void TextBox::ClearSelection() noexcept
    {
        if (!CheckAccess()) return;
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->Select(m_codeEditor->CaretIndex(), m_codeEditor->CaretIndex());
            SyncCodeSelection();
        }
        else
            m_selectionAnchor = m_caretIndex;
        InvalidateVisual();
    }

    bool TextBox::ConfigureInputMask(TextInputFormat format, const InputFormatOptions& options, InputEditMode mode)
    {
        MaskedInput next;
        LKT::String pattern;
        InputMaskProfile profile{};
        if (mode != InputEditMode::ValidationOnly && MaskedInput::ResolveMask(format, options, pattern, profile))
        {
            if (!next.Configure(pattern, profile, options.characterCase))
                return RejectInput(InputValidationError::InvalidMask);
            // Preserve positional holes when only character case or another rule changes.
            const bool same = IsMaskedInput() && pattern == m_mask.Pattern() && profile == m_mask.Profile();
            const LKT::String input = same ? m_mask.Display(m_maskPromptChar) : m_text;
            if (!next.Assign(input, m_maskPromptChar))
                return RejectInput(InputValidationError::FormatMismatch);
        }
        else if (mode != InputEditMode::ValidationOnly && format == TextInputFormat::OTP && options.exactLength > 256)
            return RejectInput(InputValidationError::InvalidMask);
        const bool unchangedShape = IsMaskedInput() && next.IsConfigured() && next.Pattern() == m_mask.Pattern() &&
                                    next.Profile() == m_mask.Profile();
        ClearUndoHistory();
        m_mask = next;
        if (IsMaskedInput())
        {
            const LKT::String value = m_mask.Value();
            m_maskRulesChangedText = m_maskRulesChangedText || value != m_text;
            m_text = value;
            m_acceptsReturn = false;
            m_wordWrap = false;
            if (!unchangedShape)
                m_caretIndex = m_mask.IsComplete() ? m_mask.Length() : m_mask.FirstEmptySlot();
        }
        else
            m_caretIndex = LKT::Min(m_caretIndex, m_text.Length());
        if (!unchangedShape)
            m_selectionAnchor = m_caretIndex;
        ClampCaret();
        m_composition.Clear();
        InvalidateLayout();
        return true;
    }

    void TextBox::SetInputEditMode(InputEditMode value)
    {
        if (!CheckAccess() || value == m_inputEditMode)
            return;
        if (value == InputEditMode::Masked && IsCodeMode())
            SetCodeLanguage(CodeLanguage::PlainText);
        if (!ConfigureInputMask(m_inputFormat, m_formatOptions, value))
            return;
        m_inputEditMode = value;
        InputRulesChanged();
        NotifyPropertyChanged(L"InputEditMode");
    }

    void TextBox::RefreshMaskExample()
    {
        m_maskExampleApplied = false;
        m_maskExampleLayout.Clear();
        if (!IsMaskedInput())
            return;
        if (!m_maskExample.IsEmpty())
            m_maskExampleApplied = m_mask.BuildExample(m_maskExample, m_maskExampleLayout);
        if (!m_maskExampleApplied)
            m_maskExampleLayout = m_mask.DefaultExample(m_inputFormat);
    }

    void TextBox::SetMaskExample(const LKT::String& value)
    {
        if (!CheckAccess() || value == m_maskExample)
            return;
        m_maskExample = value;
        RefreshMaskExample();
        // Pure appearance update: preserve caret, selection, data, and undo/redo.
        InvalidateVisual();
        NotifyPropertyChanged(L"MaskExample");
        NotifyPropertyChanged(L"MaskExampleApplied");
        NotifyPropertyChanged(L"MaskDisplayText");
    }

    void TextBox::SetMaskGhostOpacity(float value) noexcept
    {
        if (!CheckAccess())
            return;
        if (!(value >= 0.0f))
            value = 0.0f; // Also handles NaN without poisoning a brush.
        if (value > 1.0f)
            value = 1.0f;
        if (m_maskGhostOpacity == value)
            return;
        m_maskGhostOpacity = value;
        InvalidateVisual();
        NotifyPropertyChanged(L"MaskGhostOpacity");
    }

    LKT::String TextBox::MaskDisplayText() const
    {
        if (!IsMaskedInput())
            return DisplayText();
        return m_mask.DisplayExample(m_maskExampleLayout, m_password && !m_passwordVisible);
    }

    void TextBox::SetMaskPromptChar(wchar_t value)
    {
        if (!CheckAccess() || value == m_maskPromptChar)
            return;
        // Prompt is a reserved ASCII glyph; letters/digits are actual slot data.
        if (value < 0x21 || value > 0x7e || (value >= L'0' && value <= L'9') || (value >= L'A' && value <= L'Z') ||
            (value >= L'a' && value <= L'z'))
            return;
        m_maskPromptChar = value;
        ClearUndoHistory();
        InvalidateVisual();
        NotifyPropertyChanged(L"MaskedText");
    }

    bool TextBox::TryGetInputValue(LKT::String& value)
    {
        if (!CommitInput())
            return false;
        value = m_text;
        return true;
    }

    float TextBox::MaskCellWidth() const noexcept
    {
        // Fixed advances keep separators at the exact same x coordinate while
        // blanks become glyphs, independent of proportional-font text metrics.
        return LKT::Max(1.0f, m_fontSize * 0.78f);
    }

    void TextBox::DrawMaskedInput(RenderContext& context, const Rect& layout)
    {
        const float advance = MaskCellWidth();
        const Rect viewport = TextRect();
        const LKT::String display = MaskDisplayText();
        const Color foreground = m_enabled
                                     ? EffectiveForeground()
                                     : ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
        Color prompt = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
        prompt.a *= m_maskGhostOpacity;
        const Color literal = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
        if (HasSelection())
            context.FillRectangle({layout.x + static_cast<float>(SelectionStart()) * advance,
                                   layout.y,
                                   static_cast<float>(SelectionLength()) * advance,
                                   layout.height},
                                  ResolveThemeColor(ThemeColorRole::Selection, Color{0.15f, 0.45f, 0.92f, 0.55f}));
        for (LKT::usize i = 0; i < display.Length(); ++i)
        {
            const float x = layout.x + static_cast<float>(i) * advance;
            if (x + advance <= viewport.x || x >= viewport.x + viewport.width)
                continue;
            const Color color = !m_mask.IsSlot(i) ? literal : (m_mask.IsFilled(i) ? foreground : prompt);
            context.DrawText(LKT::String(display.CStr() + i, 1),
                             {x, layout.y, advance, layout.height},
                             m_fontSize,
                             color,
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    void TextBox::ClearUndoHistory()
    {
        if (IsCodeMode() && m_codeEditor)
            m_codeEditor->ClearUndoHistory();
        if (!CheckAccess())
            return;
        for (LKT::usize i = 0; i < m_undo.Count(); ++i)
            delete static_cast<EditSnapshot*>(m_undo.At(i));
        for (LKT::usize i = 0; i < m_redo.Count(); ++i)
            delete static_cast<EditSnapshot*>(m_redo.At(i));
        m_undo.Clear();
        m_redo.Clear();
    }

    void TextBox::SaveEditUndo()
    {
        for (LKT::usize i = 0; i < m_redo.Count(); ++i)
            delete static_cast<EditSnapshot*>(m_redo.At(i));
        m_redo.Clear();
        if (m_undo.Count() >= 64)
        {
            delete static_cast<EditSnapshot*>(m_undo.At(0));
            m_undo.RemoveAt(0);
        }
        EditSnapshot* snapshot = new EditSnapshot();
        snapshot->display = IsMaskedInput() ? m_mask.Display(m_maskPromptChar) : m_text;
        snapshot->caret = m_caretIndex;
        snapshot->anchor = m_selectionAnchor;
        if (!m_undo.Add(snapshot))
            delete snapshot;
    }

    bool TextBox::RestoreEditHistory(bool redo)
    {
        if (!CheckAccess() || !IsInputEnabled() || m_readOnly || !m_composition.IsEmpty())
            return false;
        LKT::PointerArray& from = redo ? m_redo : m_undo;
        LKT::PointerArray& to = redo ? m_undo : m_redo;
        if (from.IsEmpty())
            return false;
        EditSnapshot* entry = static_cast<EditSnapshot*>(from.At(from.Count() - 1));
        MaskedInput next = m_mask;
        if (IsMaskedInput() && !next.Assign(entry->display, m_maskPromptChar))
            return false;
        EditSnapshot* current = new EditSnapshot();
        current->display = IsMaskedInput() ? m_mask.Display(m_maskPromptChar) : m_text;
        current->caret = m_caretIndex;
        current->anchor = m_selectionAnchor;
        if (!to.Add(current))
        {
            delete current;
            return false;
        }
        if (IsMaskedInput())
        {
            m_mask = next;
            m_text = m_mask.Value();
        }
        else
            m_text = entry->display;
        m_caretIndex = entry->caret;
        m_selectionAnchor = entry->anchor;
        from.RemoveAt(from.Count() - 1);
        delete entry;
        m_composition.Clear();
        RaiseTextChanged();
        EnsureCaretVisible();
        InvalidateLayout();
        InvalidateVisual();
        return true;
    }

    bool TextBox::UndoMaskEdit()
    {
        return IsMaskedInput() && Undo();
    }

    bool TextBox::RedoMaskEdit()
    {
        return IsMaskedInput() && Redo();
    }

    bool TextBox::InsertMaskedText(const LKT::String& text, bool typed)
    {
        LKT::String incoming = (!typed && m_formatOptions.trim) ? LKT::StringUtil::Trim(text) : text;
        if (incoming.IsEmpty())
            return false;
        MaskedInput next = m_mask;
        LKT::usize caret = m_caretIndex;
        const LKT::usize start = HasSelection() ? SelectionStart() : caret;
        const LKT::usize length = HasSelection() ? SelectionLength() : 0;
        if (!next.Replace(start, length, incoming, caret, m_maskPromptChar, typed))
            return RejectInput(InputValidationError::InvalidCharacter);
        if (m_maxLength > 0 && next.Value().Length() > static_cast<LKT::usize>(m_maxLength))
            return RejectInput(InputValidationError::TooLong);
        const bool changed = !next.SameSlots(m_mask);
        if (changed)
            SaveEditUndo();
        m_mask = next;
        m_text = m_mask.Value();
        m_caretIndex = caret;
        m_selectionAnchor = caret;
        m_composition.Clear();
        if (changed)
            RaiseTextChanged();
        EnsureCaretVisible();
        InvalidateLayout();
        InvalidateVisual();
        return true;
    }

    void TextBox::DeleteMaskedRange(LKT::usize start, LKT::usize length, LKT::usize nextCaret)
    {
        MaskedInput next = m_mask;
        const bool changed = next.Erase(start, length);
        if (changed)
            SaveEditUndo();
        m_mask = next;
        m_text = m_mask.Value();
        m_caretIndex = LKT::Min(nextCaret, m_mask.Length());
        m_selectionAnchor = m_caretIndex;
        m_composition.Clear();
        if (changed)
            RaiseTextChanged();
        EnsureCaretVisible();
        InvalidateLayout();
        InvalidateVisual();
    }

    bool TextBox::HasInputValidation() const noexcept
    {
        return IsMaskedInput() ||
               (!IsNumberMode() && (!m_formatOptions.mask.IsEmpty() || m_inputEditMode == InputEditMode::Masked)) ||
               m_inputFormat != TextInputFormat::None || m_formatOptions.required || m_formatOptions.minLength > 0 ||
               m_formatOptions.exactLength > 0 || m_inputValidator;
    }

    void TextBox::InputRulesChanged()
    {
        ClearUndoHistory(); // Snapshots must never restore data using obsolete rules.
        RefreshMaskExample();
        ++m_inputRevision;
        m_validationDisplayed = false;
        ValidateInput(false);
        InvalidateVisual();
        NotifyPropertyChanged(L"MaskExampleApplied");
        NotifyPropertyChanged(L"MaskDisplayText");
        NotifyPropertyChanged(L"MaskedText");
        NotifyPropertyChanged(L"RawInputText");
        NotifyPropertyChanged(L"MaskComplete");
        if (m_maskRulesChangedText)
        {
            m_maskRulesChangedText = false;
            NotifyPropertyChanged(L"Text");
            if (m_textChanged)
                m_textChanged(*this, m_textChangedContext);
        }
    }

    void TextBox::SetInputFormat(TextInputFormat value)
    {
        if (CheckAccess() && value != TextInputFormat::None && IsCodeMode())
            SetCodeLanguage(CodeLanguage::PlainText);
        if (!CheckAccess() || m_inputFormat == value)
            return;
        if (!ConfigureInputMask(value, m_formatOptions, m_inputEditMode))
            return;
        m_inputFormat = value;
        if (value != TextInputFormat::None)
        {
            m_inputMode = TextInputMode::Text;
            m_acceptsReturn = false;
            m_composition.Clear();
        }
        InputRulesChanged();
        NotifyPropertyChanged(L"InputFormat");
        NotifyPropertyChanged(L"InputMode");
        InvalidateLayout();
    }

    void TextBox::SetInputMask(const LKT::String& value)
    {
        if (CheckAccess() && !value.IsEmpty() && IsCodeMode())
            SetCodeLanguage(CodeLanguage::PlainText);
        if (!CheckAccess())
            return;
        InputFormatOptions options = m_formatOptions;
        options.mask = value;
        if (!ConfigureInputMask(m_inputFormat, options, m_inputEditMode))
            return;
        m_formatOptions = options;
        if (IsMaskedInput())
        {
            m_acceptsReturn = false;
            m_wordWrap = false;
        }
        // Does not select a format: XAML attribute order must not change the result.
        InputRulesChanged();
        NotifyPropertyChanged(L"InputMask");
    }

    void TextBox::SetRequired(bool value)
    {
        if (CheckAccess())
        {
            m_formatOptions.required = value;
            InputRulesChanged();
            NotifyPropertyChanged(L"Required");
        }
    }

    void TextBox::SetMinLength(int value)
    {
        if (CheckAccess())
        {
            m_formatOptions.minLength = value < 0 ? 0 : value;
            InputRulesChanged();
        }
    }

    void TextBox::SetExactLength(int value)
    {
        if (!CheckAccess())
            return;
        InputFormatOptions options = m_formatOptions;
        options.exactLength = value < 0 ? 0 : value;
        if (!ConfigureInputMask(m_inputFormat, options, m_inputEditMode))
            return;
        m_formatOptions = options;
        InputRulesChanged();
    }

    void TextBox::SetTrimInput(bool value)
    {
        if (CheckAccess())
        {
            m_formatOptions.trim = value;
            InputRulesChanged();
        }
    }

    void TextBox::SetAllowIPv6ZoneId(bool value)
    {
        if (CheckAccess())
        {
            m_formatOptions.allowIPv6ZoneId = value;
            InputRulesChanged();
        }
    }

    void TextBox::SetCharacterCase(InputCharacterCase value)
    {
        if (!CheckAccess())
            return;
        InputFormatOptions options = m_formatOptions;
        options.characterCase = value;
        if (!ConfigureInputMask(m_inputFormat, options, m_inputEditMode))
            return;
        m_formatOptions = options;
        InputRulesChanged();
    }

    void TextBox::SetValidationTrigger(InputValidationTrigger value)
    {
        if (CheckAccess())
        {
            m_validationTrigger = value;
            InputRulesChanged();
        }
    }

    void TextBox::SetValidationErrorText(const LKT::String& value)
    {
        if (CheckAccess())
        {
            m_validationErrorText = value;
            InputRulesChanged();
        }
    }

    void TextBox::SetInputValidatorHandler(InputValidatorHandler handler, void* context)
    {
        if (CheckAccess())
        {
            m_inputValidator = handler;
            m_inputValidatorContext = context;
            InputRulesChanged();
        }
    }

    InputStatus TextBox::EffectiveStatus() const noexcept
    {
        if (m_validationDisplayed && !m_validationResult.Accepted() &&
            m_validationResult.state != InputValidationState::Unchecked)
            return InputStatus::Error;
        return m_status;
    }

    bool TextBox::ValidateInput(bool finalValidation)
    {
        if (!CheckAccess() || m_validatingInput)
            return false;
        m_validatingInput = true;
        const unsigned long long revision = m_inputRevision;
        const LKT::String snapshot = m_text;
        InputValidationResult next;
        if (HasInputValidation())
        {
            InputFormatOptions options = m_formatOptions;
            options.maxLength = m_maxLength;
            const TextInputFormat effectiveFormat =
                (IsMaskedInput() && m_inputFormat == TextInputFormat::None) ? TextInputFormat::Mask : m_inputFormat;
            next = InputFormatValidator::Validate(snapshot, effectiveFormat, options, finalValidation);
            if (IsMaskedInput() && m_mask.FilledCount() > 0 && !m_mask.IsComplete())
            {
                next.state = finalValidation ? InputValidationState::Invalid : InputValidationState::Incomplete;
                next.error = InputValidationError::LengthMismatch;
                next.message = L"Fill all required mask slots or address groups.";
            }
            else if (!IsMaskedInput() && m_inputEditMode == InputEditMode::Masked && !IsNumberMode())
            {
                next.state = InputValidationState::Invalid;
                next.error = InputValidationError::InvalidMask;
                next.message = L"This format requires an explicit InputMask for masked editing.";
            }
            if (m_inputFormat == TextInputFormat::Custom && !m_inputValidator && !snapshot.IsEmpty())
            {
                next.state = InputValidationState::Invalid;
                next.error = InputValidationError::CustomRule;
                next.message = L"Custom format requires an input validator callback.";
            }
            else if (m_inputValidator && next.Accepted() &&
                     (finalValidation || m_validationTrigger == InputValidationTrigger::TextChanged))
            {
                LKT::String message;
                const InputValidationState state =
                    m_inputValidator(*this, snapshot, finalValidation, message, m_inputValidatorContext);
                next.state = state;
                if (finalValidation &&
                    (state == InputValidationState::Unchecked || state == InputValidationState::Incomplete))
                    next.state = InputValidationState::Invalid;
                if (state == InputValidationState::Empty && !snapshot.IsEmpty())
                    next.state = InputValidationState::Invalid;
                next.error = next.Accepted() ? InputValidationError::None : InputValidationError::CustomRule;
                next.message = message;
                if (!next.Accepted() && next.message.IsEmpty())
                    next.message = L"The value does not satisfy the custom rule.";
            }
            if (m_inputValidator && next.Accepted() && !finalValidation &&
                m_validationTrigger != InputValidationTrigger::TextChanged)
                next.state = InputValidationState::Unchecked;
            if (next.state != InputValidationState::Unchecked && !next.Accepted() && !m_validationErrorText.IsEmpty())
                next.message = m_validationErrorText;
        }
        m_validatingInput = false;
        // A validator must not install a result for text/rules it changed re-entrantly.
        if (revision != m_inputRevision)
        {
            m_validationResult = InputValidationResult{};
            m_validationDisplayed = false;
            InvalidateVisual();
            return false;
        }
        const bool changed = next.state != m_validationResult.state || next.error != m_validationResult.error ||
                             next.message != m_validationResult.message;
        m_validationResult = next;
        m_validationDisplayed =
            HasInputValidation() && (finalValidation || (m_validationTrigger == InputValidationTrigger::TextChanged &&
                                                         next.state == InputValidationState::Invalid));
        InvalidateVisual();
        if (changed)
        {
            NotifyPropertyChanged(L"ValidationState");
            NotifyPropertyChanged(L"ValidationMessage");
            NotifyPropertyChanged(L"IsInputValid");
            // Copy protects the event argument if the handler edits the sender.
            const InputValidationResult published = m_validationResult;
            if (m_validationChanged)
                m_validationChanged(*this, published, m_validationChangedContext);
        }
        return revision == m_inputRevision && (!HasInputValidation() || m_validationResult.Accepted());
    }

    bool TextBox::NormalizeInput()
    {
        if (!CheckAccess() || m_readOnly || m_inputFormat == TextInputFormat::None)
            return false;
        if (IsMaskedInput())
        {
            if (!m_mask.IsComplete())
                return false;
            InputCharacterCase c = m_formatOptions.characterCase;
            if (c == InputCharacterCase::Preserve)
            {
                if (m_inputFormat == TextInputFormat::Guid || m_inputFormat == TextInputFormat::IPv6)
                    c = InputCharacterCase::Lower;
                else if (m_inputFormat == TextInputFormat::MAC)
                    c = InputCharacterCase::Upper;
            }
            MaskedInput next = m_mask;
            next.SetCharacterCase(c);
            if (!next.SameSlots(m_mask))
            {
                SaveEditUndo();
                m_mask = next;
                m_mask.SetCharacterCase(m_formatOptions.characterCase);
                m_text = m_mask.Value();
                RaiseTextChanged();
                InvalidateVisual();
            }
            // Do not fill unused IPv4/IPv6 cells with zeros on commit.
            return true;
        }
        InputFormatOptions options = m_formatOptions;
        options.maxLength = m_maxLength;
        LKT::String next;
        if (!InputFormatValidator::Normalize(m_text, m_inputFormat, options, next))
            return false;
        if (m_text != next)
        {
            SaveEditUndo();
            m_text = next;
            m_caretIndex = m_text.Length();
            m_selectionAnchor = m_caretIndex;
            RaiseTextChanged();
            EnsureCaretVisible();
            InvalidateLayout();
            InvalidateVisual();
        }
        return true;
    }

    bool TextBox::CommitInput()
    {
        if (!CheckAccess())
            return false;
        if (m_normalizeOnCommit && !m_readOnly && m_inputFormat != TextInputFormat::None)
            NormalizeInput();
        return ValidateInput(true);
    }

    bool TextBox::RejectInput(InputValidationError reason)
    {
        if (m_inputRejected)
            m_inputRejected(*this, reason, m_inputRejectedContext);
        return false;
    }

    void TextBox::AddSuggestion(const LKT::String& value)
    {
        if (!CheckAccess() || value.IsEmpty())
            return;
        m_suggestionsEnabled = true;
        m_suggestions.Add(value);
    }

    void TextBox::ClearSuggestions()
    {
        if (!CheckAccess())
            return;
        m_suggestions.Clear();
        CloseSuggestionPopup();
    }

    void TextBox::SetSuggestions(const LKT::StringArray& values)
    {
        if (!CheckAccess())
            return;
        m_suggestions = values;
        m_suggestionsEnabled = !m_suggestions.IsEmpty();
        RefreshSuggestionPopup(false);
    }

    bool TextBox::SuggestionMatches(const LKT::String& option, const LKT::String& query) const
    {
        if (query.IsEmpty())
            return true;
        if (m_suggestionCaseSensitive)
            return wcsstr(option.CStr(), query.CStr()) != nullptr;
        const LKT::String left = LKT::StringUtil::ToLower(option);
        const LKT::String right = LKT::StringUtil::ToLower(query);
        return wcsstr(left.CStr(), right.CStr()) != nullptr;
    }

    void TextBox::RefreshSuggestionPopup(bool openWhenAvailable)
    {
        if (m_contextMenuOpen || !m_suggestionsEnabled || m_inputMode != TextInputMode::Text || !OwningWindow())
            return;
        if (m_suggestionSearch)
            m_suggestionSearch(*this, Text(), m_suggestionSearchContext);

        ListView* list = new ListView();
        if (!list)
            return;
        list->SetViewMode(ListViewMode::List);
        list->SetListLayout(ListViewListLayout::SingleColumn);
        list->SetPadding({4.0f, 4.0f, 4.0f, 4.0f});
        list->SetAlternatingRows(false);
        list->SetGridLinesVisible(false);
        list->SetCornerRadius(m_cornerRadius);
        list->SetRowHeight(34.0f);
        list->SetFontSize(FontSize());
        for (LKT::usize i = 0; i < m_suggestions.Count(); ++i)
            if (SuggestionMatches(m_suggestions[i], Text()))
                list->AddItem(m_suggestions[i]);

        if (list->ItemCount() == 0)
        {
            delete list;
            CloseSuggestionPopup();
            return;
        }
        if (!openWhenAvailable && !OwningWindow()->IsPopupOpenFor(this))
        {
            delete list;
            return;
        }

        const int rows = LKT::Min(m_suggestionMaxVisibleRows, static_cast<int>(list->ItemCount()));
        Rect bounds{
            Bounds().x, Bounds().y + Bounds().height + 2.0f, LKT::Max(120.0f, Bounds().width), rows * 34.0f + 8.0f};
        list->SetFocusable(false);
        list->SetSelectedIndex(0);
        list->SetItemInvokedHandler(&TextBox::OnSuggestionInvoked, this);
        m_suggestionPopup = nullptr;
        if (!OwningWindow()->ShowPopup(list, bounds, this, true))
            return;
        m_suggestionPopup = list;
    }

    void TextBox::SetSuggestionIndex(int index)
    {
        if (!m_suggestionPopup || !OwningWindow() || !OwningWindow()->IsPopupOpenFor(this))
        {
            m_suggestionPopup = nullptr;
            return;
        }
        if (m_suggestionPopup->ItemCount() == 0)
            return;
        const int last = static_cast<int>(m_suggestionPopup->ItemCount()) - 1;
        index = LKT::Max(0, LKT::Min(last, index));
        if (index != m_suggestionPopup->SelectedIndex())
            m_suggestionPopup->SetSelectedIndex(index);
    }

    void TextBox::AcceptSuggestion(const LKT::String& value)
    {
        const LKT::usize oldCaret = m_caretIndex, oldAnchor = m_selectionAnchor;
        m_caretIndex = EditLength();
        m_selectionAnchor = 0;
        if (!InsertText(value))
        {
            m_caretIndex = oldCaret;
            m_selectionAnchor = oldAnchor;
            return;
        }
        if (m_suggestionSelected)
            m_suggestionSelected(*this, value, m_suggestionSelectedContext);
        CloseSuggestionPopup();
        Focus();
    }

    void TextBox::CloseSuggestionPopup()
    {
        if (m_contextMenuOpen)
        {
            m_suggestionPopup = nullptr;
            return;
        }
        if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            OwningWindow()->ClosePopup();
        m_suggestionPopup = nullptr;
    }

    void TextBox::OnSuggestionInvoked(ListView&, int index, const LKT::String& value, void* context)
    {
        TextBox* self = static_cast<TextBox*>(context);
        if (!self || index < 0)
            return;
        self->AcceptSuggestion(value);
    }

    void TextBox::SetText(const LKT::String& text)
    {
        TrySetText(text);
    }

    bool TextBox::TrySetText(const LKT::String& text)
    {
        if (!CheckAccess())
            return false;
        if (IsCodeMode() && m_codeEditor)
        {
            if (m_text == text)
                return true;
            if (!m_codeEditor->SetText(text))
                return false;
            m_text = m_codeEditor->Text();
            const int end = static_cast<int>(m_text.Length());
            m_codeEditor->Select(end, end);
            SyncCodeSelection();
            InvalidateLayout();
            InvalidateVisual();
            RaiseTextChanged();
            return true;
        }
        if (IsMaskedInput())
        {
            LKT::String incoming = m_formatOptions.trim ? LKT::StringUtil::Trim(text) : text;
            MaskedInput next = m_mask;
            if (!next.Assign(incoming, m_maskPromptChar))
                return RejectInput(InputValidationError::FormatMismatch);
            if (m_maxLength > 0 && next.Value().Length() > static_cast<LKT::usize>(m_maxLength))
                return RejectInput(InputValidationError::TooLong);
            if (next.SameSlots(m_mask))
                return true;
            ClearUndoHistory();
            m_mask = next;
            m_text = m_mask.Value();
            m_caretIndex = m_mask.IsComplete() ? m_mask.Length() : m_mask.FirstEmptySlot();
            m_selectionAnchor = m_caretIndex;
            m_composition.Clear();
            RaiseTextChanged();
            EnsureCaretVisible();
            InvalidateLayout();
            InvalidateVisual();
            return true;
        }
        if (m_inputEditMode == InputEditMode::Masked && !IsNumberMode())
            return RejectInput(InputValidationError::InvalidMask);
        LKT::String next = m_inputMode == TextInputMode::Number ? NormalizeIncomingNumberText(text) : text;
        if (m_inputMode == TextInputMode::Number && !IsNumberCandidate(next))
            return false;
        if (m_inputFormat == TextInputFormat::None && m_maxLength > 0 &&
            next.Length() > static_cast<LKT::usize>(m_maxLength))
            next = next.SubString(0, static_cast<LKT::usize>(m_maxLength));
        if (m_text == next)
            return true;
        ClearUndoHistory();
        m_text = next;
        m_caretIndex = m_text.Length();
        m_selectionAnchor = m_caretIndex;
        m_composition.Clear();
        RaiseTextChanged();
        InvalidateLayout();
        InvalidateVisual();
        return true;
    }

    void TextBox::SetMaxLength(int value)
    {
        if (!CheckAccess())
            return;
        m_maxLength = value < 0 ? 0 : value;
        if (IsCodeMode())
        {
            // An edit limit never truncates a source document implicitly.
            SyncCodeOptions();
            NotifyPropertyChanged(L"MaxLength");
            return;
        }
        InputRulesChanged();
        if (!IsMaskedInput() && m_inputFormat == TextInputFormat::None && m_maxLength > 0 &&
            m_text.Length() > static_cast<LKT::usize>(m_maxLength))
        {
            m_text = m_text.SubString(0, static_cast<LKT::usize>(m_maxLength));
            ClampCaret();
            RaiseTextChanged();
        }
        InvalidateLayout();
        InvalidateVisual();
    }

    void TextBox::SetAutoSizeRows(int minRows, int maxRows) noexcept
    {
        if (!CheckAccess())
            return;
        if (minRows < 1)
            minRows = 1;
        if (maxRows < minRows)
            maxRows = minRows;
        m_autoSizeMinRows = minRows;
        m_autoSizeMaxRows = maxRows;
        InvalidateLayout();
    }

    void TextBox::SetInputSize(InputSize value) noexcept
    {
        if (!CheckAccess())
            return;
        m_size = value;
        switch (value)
        {
            case InputSize::Small:
                m_fontSize = 13.0f;
                m_padding = Thickness(8.0f, 4.0f, 8.0f, 4.0f);
                break;
            case InputSize::Large:
                m_fontSize = 16.0f;
                m_padding = Thickness(12.0f, 8.0f, 12.0f, 8.0f);
                break;
            case InputSize::Middle:
            default:
                m_fontSize = 14.0f;
                m_padding = Thickness(10.0f, 6.0f, 10.0f, 6.0f);
                break;
        }
        SyncCodeOptions();
        InvalidateLayout();
        InvalidateVisual();
    }

    void TextBox::SetInputMode(TextInputMode value)
    {
        if (CheckAccess() && value == TextInputMode::Number && IsCodeMode())
            SetCodeLanguage(CodeLanguage::PlainText);
        if (!CheckAccess() || m_inputMode == value)
            return;
        m_inputMode = value;
        if (value == TextInputMode::Number)
        {
            m_inputFormat = TextInputFormat::None;
            m_mask = MaskedInput();
            ClearUndoHistory();
        }
        InputRulesChanged();
        NotifyPropertyChanged(L"InputFormat");
        if (m_inputMode == TextInputMode::Number)
        {
            m_acceptsReturn = false;
            m_password = false;
            m_passwordVisible = false;
            m_composition.Clear();
            LKT::String normalized = NormalizeIncomingNumberText(m_text);
            if (!IsNumberCandidate(normalized))
                normalized.Clear();
            if (m_text != normalized)
            {
                m_text = normalized;
                m_caretIndex = m_text.Length();
                m_selectionAnchor = m_caretIndex;
                RaiseTextChanged();
            }
        }
        InvalidateLayout();
        InvalidateVisual();
        NotifyPropertyChanged(L"InputMode");
    }

    void TextBox::SetMinimum(double value) noexcept
    {
        if (!CheckAccess() || !_finite(value))
            return;
        m_minimum = value;
        m_hasMinimum = true;
        if (m_hasMaximum && m_maximum < m_minimum)
            m_maximum = m_minimum;
        InvalidateVisual();
    }

    void TextBox::SetMaximum(double value) noexcept
    {
        if (!CheckAccess() || !_finite(value))
            return;
        m_maximum = value;
        m_hasMaximum = true;
        if (m_hasMinimum && m_maximum < m_minimum)
            m_minimum = m_maximum;
        InvalidateVisual();
    }

    void TextBox::SetStep(double value) noexcept
    {
        if (!CheckAccess() || !_finite(value) || value <= 0.0)
            return;
        m_step = value;
    }

    void TextBox::SetPrecision(int value) noexcept
    {
        if (!CheckAccess())
            return;
        m_precision = LKT::Clamp(value, -1, 12);
        if (m_inputMode == TextInputMode::Number && !m_text.IsEmpty())
            NormalizeNumberText(false);
    }

    void TextBox::SetDecimalSeparator(wchar_t value)
    {
        if (!CheckAccess())
            return;
        if (value == 0 || value == L'+' || value == L'-' || (value >= L'0' && value <= L'9'))
            return;
        if (m_decimalSeparator == value)
            return;
        double number = 0.0;
        const bool hadNumber = TryParseNumberText(m_text, number);
        m_decimalSeparator = value;
        if (hadNumber)
        {
            m_text = FormatNumber(number);
            m_caretIndex = m_text.Length();
            m_selectionAnchor = m_caretIndex;
            RaiseTextChanged();
        }
        InvalidateLayout();
        InvalidateVisual();
    }

    void TextBox::SetNumberValue(double value)
    {
        if (!CheckAccess() || !_finite(value))
            return;
        if (m_inputMode != TextInputMode::Number)
            SetInputMode(TextInputMode::Number);
        value = ClampNumber(value);
        value = RoundNumber(value);
        const LKT::String formatted = FormatNumber(value);
        if (m_text == formatted)
            return;
        ClearUndoHistory();
        m_text = formatted;
        m_caretIndex = m_text.Length();
        m_selectionAnchor = m_caretIndex;
        m_composition.Clear();
        RaiseTextChanged();
        InvalidateLayout();
        InvalidateVisual();
    }

    bool TextBox::TryGetNumberValue(double& value) const noexcept
    {
        if (m_inputMode != TextInputMode::Number)
            return false;
        return TryParseNumberText(m_text, value);
    }

    void TextBox::Clear()
    {
        if (IsCodeMode() && m_codeEditor)
        {
            if (CheckAccess() && !m_readOnly && IsInputEnabled())
            {
                m_codeEditor->Select(0, static_cast<int>(m_text.Length()));
                m_codeEditor->DeleteSelection();
            }
            return;
        }
        if (CheckAccess() && IsMaskedInput() && !m_readOnly && m_enabled)
        {
            DeleteMaskedRange(0, m_mask.Length(), m_mask.NextSlot(0));
            m_horizontalScroll.SetOffset(0.0f);
            return;
        }
        if (!CheckAccess() || m_readOnly || !IsInputEnabled() || m_text.IsEmpty())
            return;
        SaveEditUndo();
        m_text.Clear();
        m_composition.Clear();
        m_caretIndex = 0;
        m_selectionAnchor = 0;
        m_horizontalScroll.SetOffset(0.0f);
        m_verticalScroll.SetOffset(0.0f);
        RaiseTextChanged();
        InvalidateLayout();
        InvalidateVisual();
    }

    LKT::usize TextBox::SelectionStart() const noexcept
    {
        if (IsCodeMode() && m_codeEditor)
            return static_cast<LKT::usize>(m_codeEditor->SelectionStart());
        return LKT::Min(m_caretIndex, m_selectionAnchor);
    }

    LKT::usize TextBox::SelectionLength() const noexcept
    {
        if (IsCodeMode() && m_codeEditor)
            return static_cast<LKT::usize>(m_codeEditor->SelectionLength());
        const LKT::usize start = SelectionStart();
        const LKT::usize end = LKT::Max(m_caretIndex, m_selectionAnchor);
        return end - start;
    }

    void TextBox::Select(LKT::usize start, LKT::usize length)
    {
        if (!CheckAccess() || !m_enabled)
            return;
        start = LKT::Min(start, EditLength());
        length = LKT::Min(length, EditLength() - start);
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->Select(static_cast<int>(start), static_cast<int>(start + length));
            SyncCodeSelection();
            return;
        }
        if (IsMaskedInput() && length == 0)
            start = m_mask.NextSlot(start);
        m_selectionAnchor = start;
        m_caretIndex = start + length;
        EnsureCaretVisible();
        InvalidateVisual();
    }

    void TextBox::SelectAll()
    {
        Select(0, EditLength());
    }

    float TextBox::PrefixWidth() const noexcept
    {
        return m_prefix.IsEmpty() ? 0.0f : static_cast<float>(m_prefix.Length()) * m_fontSize * 0.56f + 12.0f;
    }

    float TextBox::SuffixWidth() const noexcept
    {
        return m_suffix.IsEmpty() ? 0.0f : static_cast<float>(m_suffix.Length()) * m_fontSize * 0.56f + 12.0f;
    }

    float TextBox::CountWidth() const noexcept
    {
        if (!m_showCount)
            return 0.0f;
        return m_maxLength > 0 ? 74.0f : 48.0f;
    }

    float TextBox::NumberControlsWidth() const noexcept
    {
        return (m_inputMode == TextInputMode::Number && m_numberControls) ? 26.0f : 0.0f;
    }

    float TextBox::TrailingInteractiveWidth() const noexcept
    {
        float width = 0.0f;
        if (m_allowClear && !m_text.IsEmpty() && !m_readOnly && m_enabled)
            width += 28.0f;
        if (m_password && m_passwordRevealButton && m_enabled)
            width += 32.0f;
        width += NumberControlsWidth();
        if (m_searchButton)
            width += 82.0f;
        return width;
    }

    Rect TextBox::TextRect() const noexcept
    {
        Rect rect = Bounds();
        const float left = m_padding.left + PrefixWidth();
        const float right = m_padding.right + SuffixWidth() + CountWidth() + TrailingInteractiveWidth();
        rect.x += left;
        rect.y += m_padding.top;
        rect.width = LKT::Max(0.0f, rect.width - left - right);
        rect.height = LKT::Max(0.0f, rect.height - m_padding.top - m_padding.bottom);
        return rect;
    }

    Rect TextBox::SearchButtonRect() const noexcept
    {
        if (!m_searchButton)
            return {};
        const Rect bounds = Bounds();
        return {
            bounds.x + LKT::Max(0.0f, bounds.width - 82.0f), bounds.y, LKT::Min(82.0f, bounds.width), bounds.height};
    }

    Rect TextBox::NumberControlsRect() const noexcept
    {
        const float width = NumberControlsWidth();
        if (width <= 0.0f)
            return {};
        const Rect bounds = Bounds();
        float right = bounds.x + bounds.width;
        if (m_searchButton)
            right -= 82.0f;
        return {LKT::Max(bounds.x, right - width), bounds.y, LKT::Min(width, bounds.width), bounds.height};
    }

    Rect TextBox::NumberUpRect() const noexcept
    {
        const Rect controls = NumberControlsRect();
        if (controls.width <= 0.0f)
            return {};
        const float half = controls.height * 0.5f;
        return {controls.x, controls.y, controls.width, half};
    }

    Rect TextBox::NumberDownRect() const noexcept
    {
        const Rect controls = NumberControlsRect();
        if (controls.width <= 0.0f)
            return {};
        const float half = controls.height * 0.5f;
        return {controls.x, controls.y + half, controls.width, controls.height - half};
    }

    Rect TextBox::RevealButtonRect() const noexcept
    {
        if (!m_password || !m_passwordRevealButton || !m_enabled)
            return {};
        const Rect bounds = Bounds();
        float right = bounds.x + bounds.width;
        if (m_searchButton)
            right -= 82.0f;
        right -= NumberControlsWidth();
        return {LKT::Max(bounds.x, right - 32.0f), bounds.y, LKT::Min(32.0f, bounds.width), bounds.height};
    }

    Rect TextBox::ClearButtonRect() const noexcept
    {
        if (!m_allowClear || m_text.IsEmpty() || m_readOnly || !m_enabled)
            return {};
        const Rect bounds = Bounds();
        float right = bounds.x + bounds.width;
        if (m_searchButton)
            right -= 82.0f;
        right -= NumberControlsWidth();
        if (m_password && m_passwordRevealButton && m_enabled)
            right -= 32.0f;
        return {LKT::Max(bounds.x, right - 28.0f), bounds.y, LKT::Min(28.0f, bounds.width), bounds.height};
    }

    Rect TextBox::CountRect() const noexcept
    {
        if (!m_showCount)
            return {};
        const Rect bounds = Bounds();
        float right = bounds.x + bounds.width - m_padding.right;
        right -= TrailingInteractiveWidth();
        const float width = CountWidth();
        return {LKT::Max(bounds.x, right - width), bounds.y, width, bounds.height};
    }

    TextBox::HitAction TextBox::HitActionAt(Point point) const noexcept
    {
        const Rect clear = ClearButtonRect();
        if (clear.width > 0.0f && clear.Contains(point))
            return HitAction::Clear;
        const Rect reveal = RevealButtonRect();
        if (reveal.width > 0.0f && reveal.Contains(point))
            return HitAction::Reveal;
        const Rect up = NumberUpRect();
        if (!m_readOnly && up.width > 0.0f && up.Contains(point))
            return HitAction::NumberUp;
        const Rect down = NumberDownRect();
        if (!m_readOnly && down.width > 0.0f && down.Contains(point))
            return HitAction::NumberDown;
        const Rect search = SearchButtonRect();
        if (search.width > 0.0f && search.Contains(point))
            return HitAction::Search;
        return HitAction::None;
    }

    float TextBox::TextLineHeight() const
    {
        float lineHeight = LKT::Max(1.0f, m_fontSize * 1.35f);
        Application* app = Application::Current();
        if (!app || !app->DWriteFactory())
            return lineHeight;

        RenderContext context(nullptr, app->DWriteFactory());
        const Size measured = context.MeasureText(LKT::String(L"Mg"), m_fontSize, 4096.0f, 4096.0f, false);
        if (measured.height > 0.0f)
            lineHeight = measured.height;
        return LKT::Max(1.0f, lineHeight);
    }

    void TextBox::AdjustCaretVisualRect(Rect& rect) const noexcept
    {
        if (rect.height <= 0.0f)
            return;
        const float visualHeight = LKT::Min(rect.height, LKT::Max(1.0f, m_fontSize));
        rect.y += (rect.height - visualHeight) * 0.5f;
        rect.height = visualHeight;
    }

    Rect TextBox::TextLayoutRect() const
    {
        const Rect viewport = TextRect();
        const float layoutWidth = m_wordWrap ? viewport.width : LKT::Max(viewport.width, m_horizontalScroll.Extent());
        if (!m_acceptsReturn)
        {
            const float lineHeight = LKT::Min(viewport.height, TextLineHeight());
            const float centeredY = viewport.y + LKT::Max(0.0f, (viewport.height - lineHeight) * 0.5f);
            return {viewport.x - m_horizontalScroll.Offset(), centeredY, layoutWidth, LKT::Max(1.0f, lineHeight)};
        }

        return {viewport.x - m_horizontalScroll.Offset(),
                viewport.y - m_verticalScroll.Offset(),
                layoutWidth,
                LKT::Max(viewport.height, m_verticalScroll.Extent())};
    }

    void TextBox::UpdateScrollMetrics() const
    {
        Application* app = Application::Current();
        const Rect viewport = TextRect();
        if (IsMaskedInput())
        {
            m_horizontalScroll.SetMetrics(
                viewport.width, LKT::Max(viewport.width, static_cast<float>(m_mask.Length()) * MaskCellWidth() + 4.0f));
            m_verticalScroll.SetMetrics(viewport.height, viewport.height);
            return;
        }
        if (!app || !app->DWriteFactory())
        {
            m_horizontalScroll.SetMetrics(viewport.width, viewport.width);
            m_verticalScroll.SetMetrics(viewport.height, viewport.height);
            return;
        }
        RenderContext context(nullptr, app->DWriteFactory());
        const LKT::String display = DisplayText();
        const float maxWidth = m_wordWrap ? LKT::Max(1.0f, viewport.width) : 100000.0f;
        const Size measured = context.MeasureText(
            display.IsEmpty() ? LKT::String(L" ") : display, m_fontSize, maxWidth, 100000.0f, m_wordWrap);
        m_horizontalScroll.SetMetrics(viewport.width,
                                      m_wordWrap ? viewport.width : LKT::Max(viewport.width, measured.width + 4.0f));
        if (m_acceptsReturn)
            m_verticalScroll.SetMetrics(viewport.height, LKT::Max(viewport.height, measured.height + 4.0f));
        else
            m_verticalScroll.SetMetrics(viewport.height, viewport.height);
    }

    void TextBox::SyncOverlay() noexcept
    {
        m_overlay.SetBounds(TextRect());
    }

    void TextBox::EnsureCaretVisible()
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->EnsureCaretVisible();
            return;
        }
        UpdateScrollMetrics();
        Rect caret{};
        if (!CaretRect(m_caretIndex, caret, true))
            return;
        const Rect viewport = TextRect();
        const float left = caret.x;
        const float top = caret.y;
        if (left < viewport.x + 2.0f)
            m_horizontalScroll.SetOffset(m_horizontalScroll.Offset() + left - (viewport.x + 2.0f));
        else if (left > viewport.x + viewport.width - 4.0f)
            m_horizontalScroll.SetOffset(m_horizontalScroll.Offset() + left - (viewport.x + viewport.width - 4.0f));
        if (top < viewport.y + 2.0f)
            m_verticalScroll.SetOffset(m_verticalScroll.Offset() + top - (viewport.y + 2.0f));
        else if (top + caret.height > viewport.y + viewport.height - 2.0f)
            m_verticalScroll.SetOffset(m_verticalScroll.Offset() + top + caret.height -
                                       (viewport.y + viewport.height - 2.0f));
    }

    LKT::String TextBox::ComposedText() const
    {
        if (IsMaskedInput())
            return m_mask.Display(m_maskPromptChar);
        if (m_composition.IsEmpty())
            return m_text;
        LKT::String display = m_text.SubString(0, m_caretIndex);
        display.Append(m_composition);
        if (m_caretIndex < m_text.Length())
            display.Append(m_text.CStr() + m_caretIndex, m_text.Length() - m_caretIndex);
        return display;
    }

    LKT::String TextBox::DisplayText() const
    {
        if (IsMaskedInput())
            return MaskDisplayText();
        LKT::String display = ComposedText();
        if (!m_password || m_passwordVisible)
            return display;
        for (LKT::usize i = 0; i < display.Length(); ++i)
            display[i] = L'\x2022';
        return display;
    }

    LKT::String TextBox::NormalizeIncomingNumberText(const LKT::String& text) const
    {
        LKT::String result(text);
        for (LKT::usize i = 0; i < result.Length(); ++i)
        {
            if (result[i] == L'.' || result[i] == L',')
                result[i] = m_decimalSeparator;
        }
        return result;
    }

    bool TextBox::IsNumberCandidate(const LKT::String& text) const noexcept
    {
        if (text.IsEmpty())
            return true;
        bool hasDecimal = false;
        for (LKT::usize i = 0; i < text.Length(); ++i)
        {
            const wchar_t character = text[i];
            if ((character == L'+' || character == L'-') && i == 0)
                continue;
            if (character == m_decimalSeparator)
            {
                if (hasDecimal)
                    return false;
                hasDecimal = true;
                continue;
            }
            if (character < L'0' || character > L'9')
                return false;
        }
        return true;
    }

    bool TextBox::TryParseNumberText(const LKT::String& text, double& value) const noexcept
    {
        if (text.IsEmpty() || !IsNumberCandidate(text))
            return false;
        LKT::String normalized(text);
        for (LKT::usize i = 0; i < normalized.Length(); ++i)
            if (normalized[i] == m_decimalSeparator)
                normalized[i] = L'.';
        if (normalized == L"+" || normalized == L"-" || normalized == L"." || normalized == L"+." ||
            normalized == L"-.")
            return false;
        wchar_t* end = nullptr;
        const double parsed = wcstod(normalized.CStr(), &end);
        if (!end || end == normalized.CStr() || *end != 0 || !_finite(parsed))
            return false;
        value = parsed;
        return true;
    }

    double TextBox::ClampNumber(double value) const noexcept
    {
        if (m_hasMinimum && value < m_minimum)
            value = m_minimum;
        if (m_hasMaximum && value > m_maximum)
            value = m_maximum;
        return value;
    }

    double TextBox::RoundNumber(double value) const noexcept
    {
        if (m_precision < 0)
            return value;
        double scale = 1.0;
        for (int i = 0; i < m_precision; ++i)
            scale *= 10.0;
        if (!_finite(scale) || scale <= 0.0)
            return value;
        const double scaled = value * scale;
        if (!_finite(scaled))
            return value;
        return (scaled >= 0.0 ? floor(scaled + 0.5) : ceil(scaled - 0.5)) / scale;
    }

    LKT::String TextBox::FormatNumber(double value) const
    {
        value = RoundNumber(value);
        if (value == 0.0)
            value = 0.0; // collapse negative zero
        wchar_t buffer[512]{};
        if (m_precision >= 0)
        {
            if (swprintf_s(buffer, 512, L"%.*f", m_precision, value) < 0)
                return LKT::String();
        }
        else
        {
            if (swprintf_s(buffer, 512, L"%.15f", value) < 0)
                return LKT::String();
            wchar_t* end = buffer + wcslen(buffer);
            while (end > buffer && end[-1] == L'0')
                --end;
            if (end > buffer && end[-1] == L'.')
                --end;
            *end = 0;
        }
        if (m_decimalSeparator != L'.')
            for (wchar_t* cursor = buffer; *cursor; ++cursor)
                if (*cursor == L'.')
                    *cursor = m_decimalSeparator;
        return LKT::String(buffer);
    }

    void TextBox::RaiseNumberChangedIfValid()
    {
        if (m_inputMode != TextInputMode::Number)
            return;
        double value = 0.0;
        if (!TryParseNumberText(m_text, value))
            return;
        NotifyPropertyChanged(L"NumberValue");
        if (m_numberChanged)
            m_numberChanged(*this, value, m_numberChangedContext);
    }

    void TextBox::NormalizeNumberText(bool clampToRange)
    {
        if (m_inputMode != TextInputMode::Number || m_readOnly || m_text.IsEmpty())
            return;
        double value = 0.0;
        if (!TryParseNumberText(m_text, value))
        {
            if (clampToRange)
            {
                SaveEditUndo();
                m_text.Clear();
                m_caretIndex = 0;
                m_selectionAnchor = 0;
                RaiseTextChanged();
                InvalidateLayout();
                InvalidateVisual();
            }
            return;
        }
        if (clampToRange)
            value = ClampNumber(value);
        value = RoundNumber(value);
        const LKT::String formatted = FormatNumber(value);
        if (formatted == m_text)
            return;
        SaveEditUndo();
        m_text = formatted;
        m_caretIndex = m_text.Length();
        m_selectionAnchor = m_caretIndex;
        RaiseTextChanged();
        InvalidateLayout();
        InvalidateVisual();
    }

    void TextBox::StepNumber(int direction)
    {
        if (m_inputMode != TextInputMode::Number || !m_enabled || m_readOnly || direction == 0)
            return;
        double value = 0.0;
        if (!TryParseNumberText(m_text, value))
        {
            value = 0.0;
            if (direction > 0 && m_hasMinimum && m_minimum > 0.0)
                value = m_minimum - m_step;
            else if (direction < 0 && m_hasMaximum && m_maximum < 0.0)
                value = m_maximum + m_step;
        }
        value += (direction > 0 ? m_step : -m_step);
        value = ClampNumber(value);
        value = RoundNumber(value);
        const LKT::String formatted = FormatNumber(value);
        if (formatted == m_text)
            return;
        SaveEditUndo();
        m_text = formatted;
        m_caretIndex = m_text.Length();
        m_selectionAnchor = m_caretIndex;
        m_composition.Clear();
        RaiseTextChanged();
        EnsureCaretVisible();
        InvalidateLayout();
        InvalidateVisual();
    }

    LKT::usize TextBox::HitTestIndex(Point point) const
    {
        if (IsCodeMode() && m_codeEditor)
            return static_cast<LKT::usize>(m_codeEditor->HitOffset(m_codeEditor->Local(point)));
        if (IsMaskedInput())
        {
            UpdateScrollMetrics();
            const Rect layout = TextLayoutRect();
            const float position = (point.x - layout.x) / MaskCellWidth();
            const LKT::usize i = position <= 0 ? 0 : static_cast<LKT::usize>(position + 0.5f);
            return m_mask.NextSlot(LKT::Min(i, m_mask.Length()));
        }
        Application* app = Application::Current();
        if (!app || !app->DWriteFactory())
            return 0;
        RenderContext context(nullptr, app->DWriteFactory());
        LKT::usize position = 0;
        bool trailing = false;
        UpdateScrollMetrics();
        const Rect rect = TextLayoutRect();
        const LKT::String display = DisplayText();
        if (context.HitTestTextPoint(display, m_fontSize, rect, point, m_wordWrap, position, trailing))
            return LKT::Min(position, m_text.Length());
        return m_text.Length();
    }

    bool TextBox::CaretRect(LKT::usize index, Rect& rect, bool includeComposition) const
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->GetTextInputCaretRect(rect);
        if (IsMaskedInput())
        {
            UpdateScrollMetrics();
            const Rect layout = TextLayoutRect();
            rect = {layout.x + static_cast<float>(LKT::Min(index, m_mask.Length())) * MaskCellWidth(),
                    layout.y,
                    1.2f,
                    layout.height};
            AdjustCaretVisualRect(rect);
            return true;
        }
        Application* app = Application::Current();
        if (!app || !app->DWriteFactory())
            return false;
        RenderContext context(nullptr, app->DWriteFactory());
        LKT::String display;
        if (includeComposition)
            display = DisplayText();
        else if (m_password && !m_passwordVisible)
        {
            display = m_text;
            for (LKT::usize i = 0; i < display.Length(); ++i)
                display[i] = L'\x2022';
        }
        else
            display = m_text;
        LKT::usize position = LKT::Min(index, m_text.Length());
        if (includeComposition && !m_composition.IsEmpty() && index >= m_caretIndex)
            position += m_composition.Length();
        UpdateScrollMetrics();
        if (!context.HitTestTextPosition(display, m_fontSize, TextLayoutRect(), position, false, m_wordWrap, rect))
            return false;
        AdjustCaretVisualRect(rect);
        return true;
    }

    void TextBox::OnPointerWithinChanged(bool value)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnPointerWithinChanged(value);
            return;
        }
        m_overlay.SetPointerWithin(value || m_overlay.IsDragging());
        if (!value && m_hotAction != HitAction::None)
            m_hotAction = HitAction::None;
        InvalidateVisual();
    }

    void TextBox::OnMouseLeave(MouseEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnPointerWithinChanged(false);
            return;
        }
        (void)args;
        if (m_hotAction != HitAction::None)
        {
            m_hotAction = HitAction::None;
            InvalidateVisual();
        }
    }

    void TextBox::OnMouseDown(MouseEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnMouseDown(args);
            SyncCodeSelection();
            return;
        }
        if (!m_enabled)
        {
            args.handled = true;
            return;
        }
        const HitAction action = HitActionAt(args.position);
        if (action != HitAction::None)
        {
            m_pressedAction = action;
            m_hotAction = action;
            args.handled = true;
            InvalidateVisual();
            return;
        }
        UpdateScrollMetrics();
        SyncOverlay();
        if (m_overlay.OnMouseDown(args.position))
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }
        const LKT::usize index = HitTestIndex(args.position);
        const bool shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
        if (!shift)
            m_selectionAnchor = index;
        m_caretIndex = index;
        m_mouseSelecting = true;
        m_composition.Clear();
        args.handled = true;
        InvalidateVisual();
    }

    void TextBox::OnMouseMove(MouseEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnMouseMove(args);
            SyncCodeSelection();
            return;
        }
        const HitAction hot = m_enabled ? HitActionAt(args.position) : HitAction::None;
        if (hot != m_hotAction)
        {
            m_hotAction = hot;
            InvalidateVisual();
        }
        if (m_pressedAction != HitAction::None)
        {
            args.handled = true;
            return;
        }
        if (m_overlay.OnMouseMove(args.position))
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }
        if (!m_enabled || !m_mouseSelecting || !args.leftButtonDown)
            return;
        m_caretIndex = HitTestIndex(args.position);
        ClampCaret();
        args.handled = true;
        InvalidateVisual();
    }

    void TextBox::OnMouseUp(MouseEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnMouseUp(args);
            SyncCodeSelection();
            return;
        }
        if (m_pressedAction != HitAction::None)
        {
            const HitAction pressed = m_pressedAction;
            const HitAction released = HitActionAt(args.position);
            m_pressedAction = HitAction::None;
            if (pressed == released)
            {
                if (pressed == HitAction::Clear)
                    Clear();
                else if (pressed == HitAction::Reveal)
                    SetPasswordVisible(!m_passwordVisible);
                else if (pressed == HitAction::Search)
                    RaiseSubmit();
                else if (pressed == HitAction::NumberUp)
                    StepNumber(1);
                else if (pressed == HitAction::NumberDown)
                    StepNumber(-1);
            }
            args.handled = true;
            InvalidateVisual();
            return;
        }
        if (m_overlay.OnMouseUp())
        {
            args.handled = true;
            InvalidateVisual();
            return;
        }
        m_mouseSelecting = false;
        args.handled = true;
    }

    void TextBox::OnMouseWheel(MouseWheelEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnMouseWheel(args);
            return;
        }
        if (!m_enabled)
            return;
        if (m_inputMode == TextInputMode::Number && m_changeOnWheel && IsFocused() && !m_readOnly)
        {
            if (args.delta != 0)
                StepNumber(args.delta > 0 ? 1 : -1);
            args.handled = true;
            return;
        }
        if (!m_acceptsReturn)
            return;
        UpdateScrollMetrics();
        const float wheel = static_cast<float>(args.delta) / 120.0f;
        if (m_verticalScroll.ScrollBy(-wheel * m_fontSize * 3.0f))
            InvalidateVisual();
        m_overlay.SetPointerWithin(true);
        args.handled = true;
    }

    void TextBox::MoveCaret(LKT::usize next, bool extendSelection)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            const int end = static_cast<int>(LKT::Min(next, EditLength()));
            m_codeEditor->Select(extendSelection ? m_codeEditor->SelectionAnchor() : end, end);
            SyncCodeSelection();
            return;
        }
        next = LKT::Min(next, EditLength());
        if (IsMaskedInput())
            next = m_mask.NextSlot(next);
        if (!extendSelection)
            m_selectionAnchor = next;
        m_caretIndex = next;
        m_composition.Clear();
    }

    void TextBox::CollapseSelection(bool towardStart) noexcept
    {
        if (!HasSelection())
            return;
        const LKT::usize value = towardStart ? SelectionStart() : SelectionStart() + SelectionLength();
        m_caretIndex = value;
        m_selectionAnchor = value;
    }

    void TextBox::MoveVertical(int direction, bool extendSelection)
    {
        if (!m_acceptsReturn)
            return;
        Rect caret{};
        if (!CaretRect(m_caretIndex, caret, false))
            return;
        const Point target{caret.x + 1.0f, caret.y + (direction < 0 ? -caret.height * 0.65f : caret.height * 1.65f)};
        MoveCaret(HitTestIndex(target), extendSelection);
    }

    void TextBox::OnKeyDown(KeyEventArgs& args)
    {
        if (args.handled || !IsInputEnabled())
            return;
        if (IsCodeMode() && m_codeEditor)
        {
            if (!args.alt && !args.control && (args.virtualKey == VK_APPS || (args.virtualKey == VK_F10 && args.shift)))
            {
                ShowContextMenu({}, true);
                args.handled = true;
            }
            else
            {
                m_codeEditor->OnPreviewKeyDown(args);
                if (!args.handled)
                    m_codeEditor->OnKeyDown(args);
            }
            SyncCodeSelection();
            return;
        }
        OnPreviewKeyDown(args);
        if (args.handled)
            return;
        if (!args.alt && !args.control && (args.virtualKey == VK_APPS || (args.virtualKey == VK_F10 && args.shift)))
        {
            ShowContextMenu({}, true);
            args.handled = true;
            return;
        }
        if (args.alt)
            return;
        if (!m_composition.IsEmpty())
            return;
        if (m_suggestionsEnabled && m_inputMode == TextInputMode::Text)
        {
            if (args.virtualKey == VK_ESCAPE && OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            {
                CloseSuggestionPopup();
                args.handled = true;
                return;
            }
            if (args.virtualKey == VK_DOWN)
            {
                if (!m_suggestionPopup || !OwningWindow() || !OwningWindow()->IsPopupOpenFor(this))
                    RefreshSuggestionPopup(true);
                else
                    SetSuggestionIndex(m_suggestionPopup->SelectedIndex() < 0 ? 0
                                                                              : m_suggestionPopup->SelectedIndex() + 1);
                args.handled = true;
                return;
            }
            if (args.virtualKey == VK_UP && m_suggestionPopup)
            {
                SetSuggestionIndex(m_suggestionPopup->SelectedIndex() <= 0 ? 0
                                                                           : m_suggestionPopup->SelectedIndex() - 1);
                args.handled = true;
                return;
            }
            if (args.virtualKey == VK_RETURN && m_suggestionPopup && OwningWindow() &&
                OwningWindow()->IsPopupOpenFor(this) && m_suggestionPopup->SelectedIndex() >= 0)
            {
                LKT::String value;
                if (m_suggestionPopup->GetSelectedItemText(value))
                    AcceptSuggestion(value);
                args.handled = true;
                return;
            }
        }
        if (IsMaskedInput())
        {
            if (args.virtualKey == VK_LEFT || args.virtualKey == VK_RIGHT)
            {
                const bool left = args.virtualKey == VK_LEFT;
                if (HasSelection() && !args.shift)
                    CollapseSelection(left);
                else
                {
                    LKT::usize pos = m_caretIndex;
                    if (args.control)
                        pos = left ? m_mask.PreviousGroup(pos) : m_mask.NextGroup(pos);
                    else if (left)
                    {
                        const LKT::usize previous = m_mask.PreviousSlot(pos);
                        if (previous < m_mask.Length())
                            pos = previous;
                    }
                    else
                        pos = m_mask.NextSlot(pos < m_mask.Length() ? pos + 1 : pos);
                    MoveCaret(pos, args.shift);
                }
                args.handled = true;
                EnsureCaretVisible();
                InvalidateVisual();
                return;
            }
            if (args.virtualKey == VK_BACK || args.virtualKey == VK_DELETE)
            {
                if (!m_readOnly)
                {
                    if (HasSelection())
                        DeleteSelection();
                    else
                    {
                        const LKT::usize p = args.virtualKey == VK_BACK ? m_mask.PreviousSlot(m_caretIndex)
                                                                        : m_mask.NextSlot(m_caretIndex);
                        if (p < m_mask.Length())
                            DeleteMaskedRange(p, 1, p);
                    }
                }
                args.handled = true;
                EnsureCaretVisible();
                InvalidateVisual();
                return;
            }
        }

        switch (args.virtualKey)
        {
            case VK_LEFT:
                if (HasSelection() && !args.shift)
                    CollapseSelection(true);
                else if (m_caretIndex > 0)
                    MoveCaret(args.control ? WordBoundary(m_caretIndex, false) : PreviousTextBoundary(m_caretIndex),
                              args.shift);
                args.handled = true;
                break;
            case VK_RIGHT:
                if (HasSelection() && !args.shift)
                    CollapseSelection(false);
                else if (m_caretIndex < m_text.Length())
                    MoveCaret(args.control ? WordBoundary(m_caretIndex, true) : NextTextBoundary(m_caretIndex),
                              args.shift);
                args.handled = true;
                break;
            case VK_UP:
                if (m_inputMode == TextInputMode::Number && m_numberKeyboard && !m_readOnly)
                {
                    StepNumber(1);
                    args.handled = true;
                }
                else
                {
                    MoveVertical(-1, args.shift);
                    args.handled = m_acceptsReturn;
                }
                break;
            case VK_DOWN:
                if (m_inputMode == TextInputMode::Number && m_numberKeyboard && !m_readOnly)
                {
                    StepNumber(-1);
                    args.handled = true;
                }
                else
                {
                    MoveVertical(1, args.shift);
                    args.handled = m_acceptsReturn;
                }
                break;
            case VK_HOME:
                MoveCaret(args.control ? 0 : LineBoundary(false), args.shift);
                args.handled = true;
                break;
            case VK_END:
                MoveCaret(args.control ? EditLength() : LineBoundary(true), args.shift);
                args.handled = true;
                break;
            case VK_RETURN:
                if (m_inputMode == TextInputMode::Number)
                    NormalizeNumberText(m_clampOnBlur);
                if (!m_acceptsReturn && (m_searchButton || m_submit))
                {
                    RaiseSubmit();
                    args.handled = true;
                }
                else if (m_inputMode == TextInputMode::Number)
                    args.handled = true;
                else if (!m_acceptsReturn && HasInputValidation())
                {
                    CommitInput();
                    args.handled = true;
                }
                break;
            case VK_BACK:
                if (!m_readOnly)
                {
                    if (HasSelection())
                        DeleteSelection();
                    else if (m_caretIndex > 0)
                    {
                        const LKT::usize start =
                            args.control ? WordBoundary(m_caretIndex, false) : PreviousTextBoundary(m_caretIndex);
                        DeleteTextRange(start, m_caretIndex - start);
                    }
                }
                args.handled = true;
                break;
            case VK_DELETE:
                if (!m_readOnly)
                {
                    if (HasSelection())
                        DeleteSelection();
                    else if (m_caretIndex < m_text.Length())
                    {
                        const LKT::usize end =
                            args.control ? WordBoundary(m_caretIndex, true) : NextTextBoundary(m_caretIndex);
                        DeleteTextRange(m_caretIndex, end - m_caretIndex);
                    }
                }
                args.handled = true;
                break;
            default:
                break;
        }
        if (args.handled)
        {
            EnsureCaretVisible();
            InvalidateLayout();
            InvalidateVisual();
            if (m_suggestionsEnabled && (args.virtualKey == VK_BACK || args.virtualKey == VK_DELETE))
            {
                if (m_text.IsEmpty())
                    CloseSuggestionPopup();
                else
                    RefreshSuggestionPopup(true);
            }
        }
    }

    void TextBox::OnTextInput(TextInputEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnTextInput(args);
            SyncCodeSelection();
            return;
        }
        if (!m_enabled || m_readOnly)
            return;
        if (args.character == L'\r' || args.character == L'\n')
        {
            if (!m_acceptsReturn)
                return;
            InsertCharacter(L'\n');
            EnsureCaretVisible();
            args.handled = true;
            return;
        }
        if (args.character < 0x20 || args.character == 0x7F)
            return;
        wchar_t character = args.character;
        if (m_inputMode == TextInputMode::Number)
        {
            if (character == L'.' || character == L',')
                character = m_decimalSeparator;
            if (!((character >= L'0' && character <= L'9') || character == L'+' || character == L'-' ||
                  character == m_decimalSeparator))
            {
                args.handled = true;
                return;
            }
        }
        InsertCharacter(character);
        EnsureCaretVisible();
        args.handled = true;
        if (m_suggestionsEnabled)
        {
            if (m_text.IsEmpty())
                CloseSuggestionPopup();
            else
                RefreshSuggestionPopup(true);
        }
    }

    void TextBox::OnImeComposition(ImeCompositionEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnImeComposition(args);
            SyncCodeSelection();
            return;
        }
        if (!m_enabled || m_readOnly)
            return;
        if (args.committed)
        {
            m_composition.Clear();
            if (!args.text.IsEmpty())
            {
                InsertText(args.text);
                EnsureCaretVisible();
            }
            InvalidateVisual(); // Clear IME pre-edit even when the committed payload is rejected.
            if (m_suggestionsEnabled)
            {
                if (m_text.IsEmpty())
                    CloseSuggestionPopup();
                else
                    RefreshSuggestionPopup(true);
            }
        }
        else if (m_inputMode == TextInputMode::Number || IsMaskedInput())
        {
            // Fixed masks must not shift literals for uncommitted IME text.
            // Numeric mode does not expose arbitrary IME pre-edit text inside the value.
            m_composition.Clear();
            InvalidateVisual();
        }
        else
        {
            m_composition = args.text;
            InvalidateVisual();
        }
        args.handled = true;
    }

    void TextBox::OnGotFocus(FocusEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnGotFocus(args);
            return;
        }
        (void)args;
        if (!m_enabled)
            return;
        ClampCaret();
        m_selectionAnchor = LKT::Min(m_selectionAnchor, EditLength());
        InvalidateVisual();
    }

    void TextBox::OnLostFocus(FocusEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnLostFocus(args);
            return;
        }
        (void)args;
        m_mouseSelecting = false;
        m_pressedAction = HitAction::None;
        m_composition.Clear();
        if (m_inputMode == TextInputMode::Number)
            NormalizeNumberText(m_clampOnBlur);
        if (m_validationTrigger != InputValidationTrigger::Manual && HasInputValidation())
            CommitInput();
        if (m_suggestionPopup)
            CloseSuggestionPopup();
        InvalidateVisual();
    }

    bool TextBox::GetTextInputCaretRect(Rect& rect) const
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->GetTextInputCaretRect(rect);
        return m_enabled && CaretRect(m_caretIndex, rect, true);
    }

    int TextBox::LogicalLineCount() const noexcept
    {
        int rows = 1;
        for (LKT::usize i = 0; i < m_text.Length(); ++i)
            if (m_text[i] == L'\n')
                ++rows;
        return rows;
    }

    Size TextBox::MeasureOverride(const Size& availableSize)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            const float width = availableSize.width > 0.0f && availableSize.width < 1000000.0f
                                    ? availableSize.width : 400.0f;
            m_codeEditor->Measure({width, availableSize.height});
            return {width, 180.0f + m_padding.top + m_padding.bottom};
        }
        const LKT::usize textLength =
            IsMaskedInput() ? m_mask.Length() : LKT::Max(m_text.Length(), m_placeholder.Length());
        const float adornments = PrefixWidth() + SuffixWidth() + CountWidth() + TrailingInteractiveWidth();
        const float desiredWidth = LKT::Min(
            availableSize.width,
            LKT::Max(160.0f,
                     static_cast<float>(textLength) * (IsMaskedInput() ? MaskCellWidth() : m_fontSize * 0.56f) +
                         m_padding.left + m_padding.right + adornments));
        float desiredHeight = m_fontSize * 1.55f + m_padding.top + m_padding.bottom;
        if (!m_acceptsReturn)
        {
            if (m_size == InputSize::Small)
                desiredHeight = LKT::Max(desiredHeight, 28.0f);
            else if (m_size == InputSize::Large)
                desiredHeight = LKT::Max(desiredHeight, 44.0f);
            else
                desiredHeight = LKT::Max(desiredHeight, 36.0f);
        }
        else if (m_autoSize)
        {
            int rows = LogicalLineCount();
            rows = LKT::Max(rows, m_autoSizeMinRows);
            rows = LKT::Min(rows, m_autoSizeMaxRows);
            desiredHeight = static_cast<float>(rows) * m_fontSize * 1.45f + m_padding.top + m_padding.bottom;
        }
        else
            desiredHeight = LKT::Max(desiredHeight, m_fontSize * 5.2f + m_padding.top + m_padding.bottom);
        return {desiredWidth, LKT::Min(availableSize.height, desiredHeight)};
    }

    void TextBox::GetFocusVisualStyle(Color& color, float& thickness, StrokeStyle& strokeStyle) const noexcept
    {
        UIElement::GetFocusVisualStyle(color, thickness, strokeStyle);
        if (m_status == InputStatus::Error)
            color = ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(239, 68, 68));
        else if (m_status == InputStatus::Warning)
            color = ResolveThemeColor(ThemeColorRole::Warning, Color::FromRgb(245, 158, 11));
    }

    void TextBox::ResolveAppearanceState(ControlAppearanceState& state) const noexcept
    {
        Control::ResolveAppearanceState(state);

        // TextBox variants only describe how the shared Control chrome is presented.
        // They do not own a second border/focus rendering path.
        if (m_variant == InputVariant::Underlined)
            state.borderPresentation = ControlBorderPresentation::Underline;
        else if (m_variant == InputVariant::Borderless)
            state.borderPresentation = ControlBorderPresentation::Outline;

        // The shared Control pipeline paints the shell background. TextBox only
        // supplies variant/theme defaults when the application did not provide a Back*
        // value for the active interaction state.
        bool explicitBack = HasExplicitBackColor();
        if (state.visualState == ControlVisualState::Hover)
            explicitBack = explicitBack || HasExplicitHoverBackColor();
        else if (state.visualState == ControlVisualState::Pressed)
            explicitBack = explicitBack || HasExplicitPressedBackColor();
        else if (state.visualState == ControlVisualState::Focused)
            explicitBack = explicitBack || HasExplicitFocusBackColor();
        else if (state.visualState == ControlVisualState::Disabled)
            explicitBack = explicitBack || HasExplicitDisabledBackColor();

        if (!explicitBack)
        {
            state.useBackBrush = false;
            state.backBrush = nullptr;
            if (!m_enabled || m_variant == InputVariant::Filled)
            {
                state.backVisible = true;
                state.backColor = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
            }
            else if (m_variant == InputVariant::Borderless || m_variant == InputVariant::Underlined)
                state.backVisible = false;
            else
            {
                state.backVisible = true;
                state.backColor = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
            }
        }

        const InputStatus status = EffectiveStatus();
        if (m_enabled && status == InputStatus::Error)
            state.borderColor = ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(239, 68, 68));
        else if (m_enabled && status == InputStatus::Warning)
            state.borderColor = ResolveThemeColor(ThemeColorRole::Warning, Color::FromRgb(245, 158, 11));

        const bool statusVisible = status != InputStatus::Normal;
        switch (m_variant)
        {
            case InputVariant::Outlined:
                break;
            case InputVariant::Filled:
                state.borderVisible = state.borderVisible && (IsFocused() || statusVisible);
                break;
            case InputVariant::Borderless:
                state.borderVisible = state.borderVisible && statusVisible;
                break;
            case InputVariant::Underlined:
                break;
        }
    }

    Color TextBox::EffectiveBorderColor() const noexcept
    {
        ControlAppearanceState state{};
        ResolveAppearanceState(state);
        return state.borderColor;
    }

    void TextBox::DrawAdornmentText(RenderContext& context, const LKT::String& text, const Rect& rect, bool trailing)
    {
        if (text.IsEmpty() || rect.width <= 0.0f)
            return;
        const Color color = m_enabled ? Color::FromRgb(148, 163, 184) : Color::FromRgb(71, 85, 105);
        context.DrawText(text,
                         rect,
                         m_fontSize * 0.92f,
                         color,
                         trailing ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_LEADING,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }

    void TextBox::DrawClearButton(RenderContext& context, const Rect& rect, bool hot)
    {
        if (rect.width <= 0.0f)
            return;
        const float size = 16.0f;
        const Rect icon{rect.x + (rect.width - size) * 0.5f, rect.y + (rect.height - size) * 0.5f, size, size};
        if (hot)
            context.FillRoundedRectangle(icon, 8.0f, Color::FromRgb(71, 85, 105));
        const Color color =
            hot ? Color::White() : ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        Icon::DrawNamed(context, L"Close", icon, color);
    }

    void TextBox::DrawRevealButton(RenderContext& context, const Rect& rect, bool hot)
    {
        if (rect.width <= 0.0f)
            return;
        if (hot)
            context.FillRectangle(rect, Color::FromRgb(30, 41, 59));
        const Color color =
            hot ? Color::White() : ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        const float size = LKT::Min(18.0f, LKT::Min(rect.width - 6.0f, rect.height - 6.0f));
        const Rect icon{rect.x + (rect.width - size) * 0.5f, rect.y + (rect.height - size) * 0.5f, size, size};
        Icon::DrawNamed(context, m_passwordVisible ? L"EyeInvisible" : L"Eye", icon, color);
    }

    void TextBox::DrawSearchButton(RenderContext& context, const Rect& rect, bool hot)
    {
        if (rect.width <= 0.0f)
            return;
        const Color fill = hot ? ResolveThemeColor(ThemeColorRole::AccentHover, Color::FromRgb(37, 99, 235))
                               : ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(29, 78, 216));
        context.FillRoundedRectangle(rect, m_cornerRadius, fill);
        if (m_cornerRadius > 0.0f)
        {
            const float bridge = LKT::Min(m_cornerRadius + 1.0f, rect.width);
            context.FillRectangle({rect.x, rect.y, bridge, rect.height}, fill);
        }
        const float iconSize = 16.0f;
        if (m_searchButtonText.IsEmpty())
        {
            const Rect icon{
                rect.x + (rect.width - iconSize) * 0.5f, rect.y + (rect.height - iconSize) * 0.5f, iconSize, iconSize};
            Icon::DrawNamed(context, L"Search", icon, Color::White());
        }
        else
        {
            const float textWidth = static_cast<float>(m_searchButtonText.Length()) * m_fontSize * 0.48f;
            const float total = iconSize + 6.0f + textWidth;
            const float left = rect.x + (rect.width - total) * 0.5f;
            const Rect icon{left, rect.y + (rect.height - iconSize) * 0.5f, iconSize, iconSize};
            Icon::DrawNamed(context, L"Search", icon, Color::White());
            context.DrawText(m_searchButtonText,
                             {left + iconSize + 6.0f, rect.y, textWidth + 2.0f, rect.height},
                             LKT::Max(11.0f, m_fontSize * 0.82f),
                             Color::White(),
                             DWRITE_TEXT_ALIGNMENT_CENTER,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }
    }

    void TextBox::DrawNumberControls(RenderContext& context)
    {
        const Rect controls = NumberControlsRect();
        if (controls.width <= 0.0f)
            return;
        const Rect up = NumberUpRect();
        const Rect down = NumberDownRect();
        const bool upHot = m_hotAction == HitAction::NumberUp;
        const bool downHot = m_hotAction == HitAction::NumberDown;
        const bool interactive = m_enabled && !m_readOnly;
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color divider = EffectiveBorderColor();
        // Keep hover painting inside the TextBox shell. Rectangular fills that touch
        // the right edge can leak through rounded corners on light themes.
        if (interactive && upHot)
        {
            Rect r = up;
            r.x += 1.0f;
            r.y += 1.0f;
            r.width = LKT::Max(0.0f, r.width - 2.0f);
            r.height = LKT::Max(0.0f, r.height - 1.0f);
            context.FillRoundedRectangle(r, LKT::Min(4.0f, m_cornerRadius), hover);
        }
        if (interactive && downHot)
        {
            Rect r = down;
            r.x += 1.0f;
            r.width = LKT::Max(0.0f, r.width - 2.0f);
            r.height = LKT::Max(0.0f, r.height - 1.0f);
            context.FillRoundedRectangle(r, LKT::Min(4.0f, m_cornerRadius), hover);
        }

        context.DrawLine(
            {controls.x, controls.y + 1.0f}, {controls.x, controls.y + controls.height - 1.0f}, divider, 1.0f);
        context.DrawLine({controls.x, controls.y + controls.height * 0.5f},
                         {controls.x + controls.width - 1.0f, controls.y + controls.height * 0.5f},
                         divider,
                         1.0f);

        const Color normal = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        const Color active = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(96, 165, 250));
        const Color upColor = upHot && interactive ? active : normal;
        const Color downColor = downHot && interactive ? active : normal;
        const float iconSize = LKT::Min(12.0f, LKT::Min(up.width - 4.0f, up.height - 2.0f));
        Icon::DrawNamed(context,
                        L"Up",
                        {up.x + (up.width - iconSize) * 0.5f, up.y + (up.height - iconSize) * 0.5f, iconSize, iconSize},
                        upColor);
        Icon::DrawNamed(
            context,
            L"Down",
            {down.x + (down.width - iconSize) * 0.5f, down.y + (down.height - iconSize) * 0.5f, iconSize, iconSize},
            downColor);
    }

    void TextBox::OnRender(RenderContext& context)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            ArrangeCodeEditor();
            m_codeEditor->Render(context);
            return;
        }
        const Rect bounds = Bounds();
        const float prefixWidth = PrefixWidth();
        if (prefixWidth > 0.0f)
        {
            Rect prefixRect{bounds.x + m_padding.left, bounds.y, LKT::Max(0.0f, prefixWidth - 8.0f), bounds.height};
            DrawAdornmentText(context, m_prefix, prefixRect, false);
        }

        const Rect searchRect = SearchButtonRect();
        const Rect revealRect = RevealButtonRect();
        const Rect clearRect = ClearButtonRect();
        const Rect countRect = CountRect();
        float suffixRight = bounds.x + bounds.width - m_padding.right - TrailingInteractiveWidth() - CountWidth();
        const float suffixWidth = SuffixWidth();
        if (suffixWidth > 0.0f)
        {
            Rect suffixRect{suffixRight - suffixWidth, bounds.y, suffixWidth - 6.0f, bounds.height};
            DrawAdornmentText(context, m_suffix, suffixRect, true);
        }

        if (m_showCount)
        {
            wchar_t count[48]{};
            if (m_maxLength > 0)
                swprintf(count, 48, L"%u / %d", static_cast<unsigned int>(m_text.Length()), m_maxLength);
            else
                swprintf(count, 48, L"%u", static_cast<unsigned int>(m_text.Length()));
            const Color countColor = (m_maxLength > 0 && m_text.Length() >= static_cast<LKT::usize>(m_maxLength))
                                         ? Color::FromRgb(248, 113, 113)
                                         : Color::FromRgb(100, 116, 139);
            context.DrawText(LKT::String(count),
                             countRect,
                             LKT::Max(10.0f, m_fontSize * 0.76f),
                             countColor,
                             DWRITE_TEXT_ALIGNMENT_TRAILING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        }

        DrawClearButton(context, clearRect, m_hotAction == HitAction::Clear);
        DrawRevealButton(context, revealRect, m_hotAction == HitAction::Reveal);
        DrawSearchButton(context, searchRect, m_hotAction == HitAction::Search);
        DrawNumberControls(context);

        UpdateScrollMetrics();
        SyncOverlay();
        const Rect textRect = TextRect();
        const Rect layoutRect = TextLayoutRect();
        const bool placeholder = !IsMaskedInput() && m_text.IsEmpty() && m_composition.IsEmpty();
        const LKT::String display = placeholder ? m_placeholder : DisplayText();
        const Color textColor =
            placeholder ? ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139))
                        : (m_enabled ? EffectiveForeground()
                                     : ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139)));

        context.PushClip(textRect);
        if (IsMaskedInput())
        {
            DrawMaskedInput(context, layoutRect);
            if (m_enabled && IsFocused())
            {
                Rect caret{};
                if (CaretRect(m_caretIndex, caret, false))
                    context.DrawLine(
                        {caret.x, caret.y}, {caret.x, caret.y + caret.height}, EffectiveForeground(), 1.2f);
            }
            context.PopClip();
            return;
        }
        if (!placeholder && HasSelection())
            context.DrawTextSelection(display,
                                      m_fontSize,
                                      layoutRect,
                                      SelectionStart(),
                                      SelectionLength(),
                                      m_wordWrap,
                                      ResolveThemeColor(ThemeColorRole::Selection, Color{0.15f, 0.45f, 0.92f, 0.55f}));
        context.DrawTextEx(display,
                           layoutRect,
                           m_fontSize,
                           textColor,
                           m_wordWrap,
                           DWRITE_TEXT_ALIGNMENT_LEADING,
                           DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        if (m_enabled && IsFocused())
        {
            Rect caret{};
            if (CaretRect(m_caretIndex, caret, true))
                context.DrawLine({caret.x, caret.y}, {caret.x, caret.y + caret.height}, EffectiveForeground(), 1.2f);
            if (!m_composition.IsEmpty() && (!m_password || m_passwordVisible))
            {
                Rect start{};
                Rect end{};
                if (CaretRect(m_caretIndex, start, false) &&
                    context.HitTestTextPosition(
                        display, m_fontSize, layoutRect, m_caretIndex + m_composition.Length(), false, m_wordWrap, end))
                {
                    AdjustCaretVisualRect(end);
                    context.DrawLine({start.x, start.y + start.height - 1.0f},
                                     {end.x, end.y + end.height - 1.0f},
                                     Color::FromRgb(34, 211, 238),
                                     1.2f);
                }
            }
        }
        context.PopClip();
        if (m_acceptsReturn)
        {
            Color track = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
            Color thumb = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
            track.a *= 0.28f;
            thumb.a *= 0.78f;
            m_overlay.Draw(context, track, thumb);
        }
    }

    void TextBox::ClampCaret() noexcept
    {
        if (m_caretIndex > EditLength())
            m_caretIndex = EditLength();
        if (m_selectionAnchor > EditLength())
            m_selectionAnchor = EditLength();
        if (IsMaskedInput() && !HasSelection())
            m_caretIndex = m_selectionAnchor = m_mask.NextSlot(m_caretIndex);
    }

    void TextBox::DeleteSelection()
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->DeleteSelection();
            return;
        }
        if (!HasSelection())
            return;
        const LKT::usize start = SelectionStart(), length = SelectionLength();
        if (IsMaskedInput())
        {
            DeleteMaskedRange(start, length, m_mask.NextSlot(start));
            return;
        }
        DeleteTextRange(start, length);
    }

    void TextBox::DeleteTextRange(LKT::usize start, LKT::usize length)
    {
        start = LKT::Min(start, m_text.Length());
        length = LKT::Min(length, m_text.Length() - start);
        if (!length)
            return;
        LKT::String next = m_text.SubString(0, start);
        next.Append(m_text.CStr() + start + length, m_text.Length() - start - length);
        SaveEditUndo();
        m_text = next;
        m_caretIndex = start;
        m_selectionAnchor = start;
        m_composition.Clear();
        RaiseTextChanged();
        InvalidateLayout();
        InvalidateVisual();
    }

    bool TextBox::InsertText(const LKT::String& text)
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->InsertText(text);
        if (text.IsEmpty())
            return false;
        if (IsMaskedInput())
            return InsertMaskedText(text, false);
        if (m_inputEditMode == InputEditMode::Masked && !IsNumberMode())
            return RejectInput(InputValidationError::InvalidMask);
        LKT::String incoming = m_inputMode == TextInputMode::Number ? NormalizeIncomingNumberText(text) : text;
        // Trimming a multi-character paste/IME commit never rewrites the live caret
        // or silently drops an illegal character in the middle of the payload.
        if (m_inputFormat != TextInputFormat::None && m_formatOptions.trim && incoming.Length() > 1)
            incoming = LKT::StringUtil::Trim(incoming);
        const LKT::usize start = HasSelection() ? SelectionStart() : m_caretIndex;
        const LKT::usize removeLength = HasSelection() ? SelectionLength() : 0;
        LKT::usize insertLength = incoming.Length();
        if (m_maxLength > 0)
        {
            const LKT::usize baseLength = m_text.Length() - removeLength;
            const LKT::usize maxLength = static_cast<LKT::usize>(m_maxLength);
            if (m_inputFormat != TextInputFormat::None &&
                (baseLength > maxLength || insertLength > maxLength - baseLength))
                return RejectInput(InputValidationError::TooLong);
            if (baseLength >= maxLength)
                insertLength = 0;
            else
                insertLength = LKT::Min(insertLength, maxLength - baseLength);
        }
        if (insertLength && insertLength < incoming.Length() && incoming[insertLength - 1] >= 0xd800 &&
            incoming[insertLength - 1] <= 0xdbff && incoming[insertLength] >= 0xdc00 &&
            incoming[insertLength] <= 0xdfff)
            --insertLength;
        if (insertLength == 0)
            return false;
        LKT::String next = m_text.SubString(0, start);
        next.Append(incoming.CStr(), insertLength);
        const LKT::usize suffixStart = start + removeLength;
        if (suffixStart < m_text.Length())
            next.Append(m_text.CStr() + suffixStart, m_text.Length() - suffixStart);
        if (m_inputMode == TextInputMode::Number && !IsNumberCandidate(next))
            return false;
        if (m_filterInput && m_inputFormat != TextInputFormat::None &&
            !InputFormatValidator::AllowsInput(next, m_inputFormat, m_formatOptions))
            return RejectInput(InputValidationError::InvalidCharacter);
        const bool changed = m_text != next;
        if (changed)
            SaveEditUndo();
        m_text = next;
        m_caretIndex = start + insertLength;
        m_selectionAnchor = m_caretIndex;
        if (changed)
            RaiseTextChanged();
        InvalidateLayout();
        InvalidateVisual();
        return true;
    }

    void TextBox::InsertCharacter(wchar_t character)
    {
        LKT::String text;
        text.Append(character);
        if (IsMaskedInput())
            InsertMaskedText(text, true);
        else
            InsertText(text);
    }

    void TextBox::RaiseTextChanged()
    {
        ++m_inputRevision;
        m_validationDisplayed = false;
        if (HasInputValidation())
            ValidateInput(false);
        NotifyPropertyChanged(L"Text");
        if (IsMaskedInput())
        {
            NotifyPropertyChanged(L"MaskDisplayText");
            NotifyPropertyChanged(L"MaskedText");
            NotifyPropertyChanged(L"RawInputText");
            NotifyPropertyChanged(L"MaskComplete");
        }
        if (m_textChanged)
            m_textChanged(*this, m_textChangedContext);
        RaiseNumberChangedIfValid();
    }

    void TextBox::RaiseSubmit()
    {
        if (HasInputValidation() && !CommitInput() && m_blockInvalidSubmit)
            return;
        if (m_submit)
            m_submit(*this, m_text, m_submitContext);
    }

    bool TextBox::CanUndo() const noexcept
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->CanUndo();
        return IsInputEnabled() && !m_readOnly && m_composition.IsEmpty() && !m_undo.IsEmpty();
    }

    bool TextBox::CanRedo() const noexcept
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->CanRedo();
        return IsInputEnabled() && !m_readOnly && m_composition.IsEmpty() && !m_redo.IsEmpty();
    }

    bool TextBox::Undo()
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->Undo();
        if (!RestoreEditHistory(false))
            return false;
        RefreshAfterEditCommand();
        return true;
    }

    bool TextBox::Redo()
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->Redo();
        if (!RestoreEditHistory(true))
            return false;
        RefreshAfterEditCommand();
        return true;
    }

    bool TextBox::HasSelectedData() const noexcept
    {
        if (!HasSelection())
            return false;
        if (!IsMaskedInput())
            return true;
        const LKT::usize end = SelectionStart() + SelectionLength();
        for (LKT::usize i = SelectionStart(); i < end; ++i)
            if (m_mask.IsFilled(i))
                return true;
        return false;
    }

    LKT::String TextBox::SelectedText() const
    {
        if (!CheckAccess() || m_password || !HasSelectedData())
            return {};
        if (!IsMaskedInput())
            return m_text.SubString(SelectionStart(), SelectionLength());
        // Complete values are interoperable text. Partial mask fragments keep
        // empty slot markers so copying/pasting holes cannot shift actual data.
        // Neither path reads the example/ghost display.
        if (SelectionStart() == 0 && SelectionLength() == m_mask.Length() && m_mask.IsComplete())
            return m_mask.Value();
        return m_mask.Display(m_maskPromptChar).SubString(SelectionStart(), SelectionLength());
    }

    bool TextBox::CanExecuteEditCommand(TextEditCommand command) const
    {
        if (!CheckAccess() || !IsInputEnabled())
            return false;
        const bool composing = IsCodeMode() && m_codeEditor ? m_codeEditor->HasComposition() : !m_composition.IsEmpty();
        const bool writable = !m_readOnly && !composing;
        switch (command)
        {
            case TextEditCommand::Undo:
                return CanUndo();
            case TextEditCommand::Redo:
                return CanRedo();
            case TextEditCommand::Copy:
                return !m_password && HasSelectedData();
            case TextEditCommand::Cut:
                return writable && !m_password && HasSelectedData();
            case TextEditCommand::Paste:
                return writable && ::IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE;
            case TextEditCommand::Delete:
                return writable && HasSelectedData();
            case TextEditCommand::SelectAll:
                return EditLength() != 0 && !composing;
            case TextEditCommand::FormatCode:
                return IsCodeMode() && writable;
            case TextEditCommand::FoldAll:
            case TextEditCommand::UnfoldAll:
                return IsCodeMode() && m_codeFolding && !composing;
            default:
                return false;
        }
    }

    bool TextBox::ExecuteEditCommand(TextEditCommand command)
    {
        // Re-check when invoked: a callback or another application may have
        // changed read-only state, selection or the clipboard since menu opening.
        if (!CanExecuteEditCommand(command))
            return false;
        switch (command)
        {
            case TextEditCommand::Undo:
                return Undo();
            case TextEditCommand::Redo:
                return Redo();
            case TextEditCommand::Copy:
                return Copy();
            case TextEditCommand::Cut:
                return Cut();
            case TextEditCommand::Paste:
                return Paste();
            case TextEditCommand::Delete:
                return DeleteSelectedText();
            case TextEditCommand::SelectAll:
                SelectAll();
                return true;
            case TextEditCommand::FormatCode:
            {
                LKT::String error;
                return FormatCode(error);
            }
            case TextEditCommand::FoldAll:
                FoldAllCode(true);
                return true;
            case TextEditCommand::UnfoldAll:
                FoldAllCode(false);
                return true;
            default:
                return false;
        }
    }

    void TextBox::RefreshAfterEditCommand()
    {
        EnsureCaretVisible();
        InvalidateLayout();
        InvalidateVisual();
        if (!m_contextMenuOpen && m_suggestionsEnabled)
        {
            if (m_text.IsEmpty())
                CloseSuggestionPopup();
            else
                RefreshSuggestionPopup(true);
        }
    }

    bool TextBox::DeleteSelectedText()
    {
        if (!CanExecuteEditCommand(TextEditCommand::Delete))
            return false;
        DeleteSelection();
        RefreshAfterEditCommand();
        return true;
    }

    void TextBox::SetContextMenuEnabled(bool value) noexcept
    {
        if (!CheckAccess() || m_contextMenuEnabled == value)
            return;
        m_contextMenuEnabled = value;
        if (!value && m_contextMenuOpen && OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            OwningWindow()->ClosePopup();
        NotifyPropertyChanged(L"ContextMenuEnabled");
    }

    bool TextBox::BuildDefaultContextMenu(PopupMenu& menu) const
    {
        if (!CheckAccess())
            return false;
        menu.Clear();
        const bool built = menu.AddItem(
                   static_cast<unsigned int>(TextEditCommand::Undo), L"&Undo", L"Undo", L"Ctrl+Z", CanUndo()) &&
               menu.AddItem(
                   static_cast<unsigned int>(TextEditCommand::Redo), L"&Redo", L"Redo", L"Ctrl+Y", CanRedo()) &&
               menu.AddSeparator() &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::Cut),
                            L"Cu&t",
                            L"Cut",
                            L"Ctrl+X",
                            CanExecuteEditCommand(TextEditCommand::Cut)) &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::Copy),
                            L"&Copy",
                            L"Copy",
                            L"Ctrl+C",
                            CanExecuteEditCommand(TextEditCommand::Copy)) &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::Paste),
                            L"&Paste",
                            L"Paste",
                            L"Ctrl+V",
                            CanExecuteEditCommand(TextEditCommand::Paste)) &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::Delete),
                            L"&Delete",
                            L"Delete",
                            L"Del",
                            CanExecuteEditCommand(TextEditCommand::Delete)) &&
               menu.AddSeparator() &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::SelectAll),
                            L"Select &all",
                            L"SelectAll",
                            L"Ctrl+A",
                            CanExecuteEditCommand(TextEditCommand::SelectAll));
        if (!built || !IsCodeMode())
            return built;
        return menu.AddSeparator() &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::FormatCode), L"Format code", L"", L"Ctrl+Shift+F",
                            CanExecuteEditCommand(TextEditCommand::FormatCode)) &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::FoldAll), L"Fold all", L"Up", L"",
                            CanExecuteEditCommand(TextEditCommand::FoldAll)) &&
               menu.AddItem(static_cast<unsigned int>(TextEditCommand::UnfoldAll), L"Unfold all", L"Down", L"",
                            CanExecuteEditCommand(TextEditCommand::UnfoldAll));
    }

    bool TextBox::ShowContextMenu(Point point, bool keyboard)
    {
        if (IsCodeMode() && m_codeEditor && m_codeEditor->HasComposition())
            return false;
        if (!CheckAccess() || !IsInputEnabled() || !m_contextMenuEnabled || !m_composition.IsEmpty() || !OwningWindow())
            return false;
        // Window currently has one general popup slot. Replacing a popup which
        // owns this TextBox would destroy the sender while its menu is opening.
        // Keep the existing floating editor alive; keyboard commands remain usable.
        for (UIElement* ancestor = this; ancestor; ancestor = ancestor->Parent())
            if (ancestor == OwningWindow()->PopupContent())
                return false;
        if (!Focus())
            return false;
        // Right-click must not discard an existing selection. Only an empty
        // selection follows the mouse. Keyboard invocation anchors at the caret.
        if (!keyboard && !HasSelection())
            MoveCaret(HitTestIndex(point), false);
        if (keyboard)
        {
            Rect caret{};
            const Rect viewport = TextRect();
            if (!CaretRect(m_caretIndex, caret, false))
                caret = viewport;
            point = {LKT::Clamp(caret.x, viewport.x, viewport.x + viewport.width),
                     LKT::Clamp(caret.y + caret.height, viewport.y, viewport.y + viewport.height)};
        }
        PopupMenu menu;
        if (!BuildDefaultContextMenu(menu))
            return false;
        if (m_contextMenuOpening && !m_contextMenuOpening(*this, menu, m_contextMenuOpeningContext))
            return false;
        if (!m_contextMenuEnabled || !IsInputEnabled() || menu.ItemCount() == 0)
            return false;
        // Show copies menu data; this local menu does not outlive the method.
        // Keep edit focus to prevent OnLostFocus normalization changing selection.
        m_suggestionPopup = nullptr;
        const bool shown = menu.Show(*OwningWindow(), point, &TextBox::OnContextMenuCommand, this, this, true);
        m_contextMenuOpen = shown;
        return shown;
    }

    void TextBox::OnContextMenu(ContextMenuEventArgs& args)
    {
        if (!IsInputEnabled())
            return;
        // A disabled or cancelled editor menu must not fall through to an
        // unrelated parent context menu and expose a different edit policy.
        args.handled = true;
        ShowContextMenu(args.position, args.keyboard);
    }

    void TextBox::OnOwnedPopupClosed()
    {
        m_contextMenuOpen = false;
        m_suggestionPopup = nullptr;
        InvalidateVisual();
    }

    void TextBox::OnContextMenuCommand(unsigned int command, void* context)
    {
        TextBox* self = static_cast<TextBox*>(context);
        if (!self || !self->CheckAccess() || !self->IsInputEnabled() || !self->m_contextMenuEnabled)
            return;
        if (command >= static_cast<unsigned int>(TextEditCommand::Undo) &&
            command <= static_cast<unsigned int>(TextEditCommand::UnfoldAll))
        {
            self->ExecuteEditCommand(static_cast<TextEditCommand>(command));
            return;
        }
        if (command >= 0x10000u && self->m_contextMenuCommand)
            self->m_contextMenuCommand(*self, command, self->m_contextMenuCommandContext);
    }

    void TextBox::OnPreviewKeyDown(KeyEventArgs& args)
    {
        if (args.handled || !IsInputEnabled() || args.alt)
            return;
        if (IsCodeMode() && m_codeEditor)
        {
            if (!args.control && (args.virtualKey == VK_APPS || (args.virtualKey == VK_F10 && args.shift)))
            {
                ShowContextMenu({}, true);
                args.handled = true;
                return;
            }
            m_codeEditor->OnPreviewKeyDown(args);
            SyncCodeSelection();
            return;
        }
        TextEditCommand command{};
        bool matched = true;
        if (args.control)
        {
            switch (args.virtualKey)
            {
                case 'A':
                    if (args.shift)
                        matched = false;
                    else
                        command = TextEditCommand::SelectAll;
                    break;
                case 'C':
                    if (args.shift)
                        matched = false;
                    else
                        command = TextEditCommand::Copy;
                    break;
                case 'X':
                    if (args.shift)
                        matched = false;
                    else
                        command = TextEditCommand::Cut;
                    break;
                case 'V':
                    command = TextEditCommand::Paste;
                    break; // Plain text; Ctrl+Shift+V is equivalent.
                case 'Z':
                    command = args.shift ? TextEditCommand::Redo : TextEditCommand::Undo;
                    break;
                case 'Y':
                    if (args.shift)
                        matched = false;
                    else
                        command = TextEditCommand::Redo;
                    break;
                case VK_INSERT:
                    if (args.shift)
                        matched = false;
                    else
                        command = TextEditCommand::Copy;
                    break;
                default:
                    matched = false;
                    break;
            }
        }
        else if (args.shift && args.virtualKey == VK_INSERT)
            command = TextEditCommand::Paste;
        else if (args.shift && args.virtualKey == VK_DELETE)
            command = TextEditCommand::Cut;
        else
            matched = false;
        if (!matched)
            return;
        // Consume reserved editing keys even when a command is unavailable, so a
        // read-only/password editor cannot leak them to an application accelerator.
        args.handled = true;
        ExecuteEditCommand(command);
    }

    LKT::usize TextBox::PreviousTextBoundary(LKT::usize index) const noexcept
    {
        index = LKT::Min(index, m_text.Length());
        if (!index)
            return 0;
        --index;
        if (index && ((m_text[index] >= 0xdc00 && m_text[index] <= 0xdfff && m_text[index - 1] >= 0xd800 &&
                       m_text[index - 1] <= 0xdbff) ||
                      (m_text[index] == L'\n' && m_text[index - 1] == L'\r')))
            --index;
        return index;
    }

    LKT::usize TextBox::NextTextBoundary(LKT::usize index) const noexcept
    {
        index = LKT::Min(index, m_text.Length());
        if (index == m_text.Length())
            return index;
        const wchar_t ch = m_text[index++];
        if (index < m_text.Length() &&
            ((ch >= 0xd800 && ch <= 0xdbff && m_text[index] >= 0xdc00 && m_text[index] <= 0xdfff) ||
             (ch == L'\r' && m_text[index] == L'\n')))
            ++index;
        return index;
    }

    LKT::usize TextBox::WordBoundary(LKT::usize index, bool forward) const noexcept
    {
        index = LKT::Min(index, m_text.Length());
        // Whitespace, word characters, and punctuation form separate runs.
        if (forward)
        {
            if (index < m_text.Length() && !iswspace(m_text[index]))
            {
                const bool word = iswalnum(m_text[index]) || m_text[index] == L'_';
                while (index < m_text.Length() && !iswspace(m_text[index]) &&
                       static_cast<bool>(iswalnum(m_text[index]) || m_text[index] == L'_') == word)
                    index = NextTextBoundary(index);
            }
            while (index < m_text.Length() && iswspace(m_text[index]))
                index = NextTextBoundary(index);
        }
        else
        {
            while (index && iswspace(m_text[PreviousTextBoundary(index)]))
                index = PreviousTextBoundary(index);
            if (index)
            {
                LKT::usize prev = PreviousTextBoundary(index);
                const bool word = iswalnum(m_text[prev]) || m_text[prev] == L'_';
                while (index)
                {
                    prev = PreviousTextBoundary(index);
                    if (iswspace(m_text[prev]) ||
                        static_cast<bool>(iswalnum(m_text[prev]) || m_text[prev] == L'_') != word)
                        break;
                    index = prev;
                }
            }
        }
        return index;
    }

    LKT::usize TextBox::LineBoundary(bool end) const noexcept
    {
        if (!m_acceptsReturn || IsMaskedInput())
            return end ? EditLength() : 0;
        LKT::usize p = m_caretIndex;
        if (end)
        {
            while (p < m_text.Length() && m_text[p] != L'\n' && m_text[p] != L'\r')
                ++p;
        }
        else
        {
            while (p && m_text[p - 1] != L'\n' && m_text[p - 1] != L'\r')
                --p;
        }
        return p;
    }

    void TextBox::OnMouseDoubleClick(MouseEventArgs& args)
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnMouseDoubleClick(args);
            SyncCodeSelection();
            return;
        }
        if (!IsInputEnabled() || HitActionAt(args.position) != HitAction::None)
            return;
        const LKT::usize index = HitTestIndex(args.position);
        if (IsMaskedInput())
        {
            LKT::usize start = m_mask.NextSlot(index);
            if (start == m_mask.Length())
                start = m_mask.PreviousSlot(start);
            if (start < m_mask.Length())
            {
                while (start && m_mask.IsSlot(start - 1))
                    --start;
                LKT::usize end = start;
                while (end < m_mask.Length() && m_mask.IsSlot(end))
                    ++end;
                Select(start, end - start);
            }
        }
        else if (!m_text.IsEmpty())
        {
            LKT::usize start = index < m_text.Length() ? index : PreviousTextBoundary(index);
            LKT::usize end = NextTextBoundary(start);
            const wchar_t ch = m_text[start];
            const bool space = iswspace(ch) != 0, word = iswalnum(ch) != 0 || ch == L'_';
            while (start)
            {
                const LKT::usize prev = PreviousTextBoundary(start);
                const wchar_t c = m_text[prev];
                if ((iswspace(c) != 0) != space || static_cast<bool>(iswalnum(c) || c == L'_') != word)
                    break;
                start = prev;
            }
            while (end < m_text.Length())
            {
                const wchar_t c = m_text[end];
                if ((iswspace(c) != 0) != space || static_cast<bool>(iswalnum(c) || c == L'_') != word)
                    break;
                end = NextTextBoundary(end);
            }
            Select(start, end - start);
        }
        args.handled = true;
    }

    bool TextBox::CopySelectionToClipboard() const
    {
        if (!IsInputEnabled() || m_password || !HasSelectedData())
            return false;
        LKT::String selection = SelectedText();
        if (selection.IsEmpty())
            return false;
        // CF_UNICODETEXT uses CRLF. Internal multiline text may use LF.
        if (!IsMaskedInput() && m_acceptsReturn)
        {
            LKT::String normalized;
            for (LKT::usize i = 0; i < selection.Length(); ++i)
            {
                if (selection[i] == L'\r')
                {
                    normalized.Append(L"\r\n");
                    if (i + 1 < selection.Length() && selection[i + 1] == L'\n')
                        ++i;
                }
                else if (selection[i] == L'\n')
                    normalized.Append(L"\r\n");
                else
                    normalized.Append(selection[i]);
            }
            selection = static_cast<LKT::String&&>(normalized);
        }
        if (selection.Length() > static_cast<LKT::usize>(16u * 1024u * 1024u / sizeof(wchar_t) - 1u))
            return false;
        // A real owner is required for SetClipboardData. Never clear the user's
        // clipboard when a detached editor has no active Window to own the data.
        HWND owner = OwningWindow() ? OwningWindow()->Handle() : ::GetActiveWindow();
        if (!owner)
            return false;
        const SIZE_T bytes = (selection.Length() + 1) * sizeof(wchar_t);
        HGLOBAL memory = ::GlobalAlloc(GMEM_MOVEABLE, bytes);
        if (!memory)
            return false;
        void* target = ::GlobalLock(memory);
        if (!target)
        {
            ::GlobalFree(memory);
            return false;
        }
        memcpy(target, selection.CStr(), bytes);
        ::GlobalUnlock(memory);
        // Allocation/locking happen before opening/clearing the clipboard. A busy
        // clipboard or allocation failure must not discard the previous contents.
        if (!::OpenClipboard(owner))
        {
            ::GlobalFree(memory);
            return false;
        }
        const bool success = ::EmptyClipboard() != FALSE && ::SetClipboardData(CF_UNICODETEXT, memory) != nullptr;
        ::CloseClipboard();
        if (!success)
            ::GlobalFree(memory); // The system owns it only on success.
        return success;
    }

    LKT::String TextBox::ReadClipboardText() const
    {
        LKT::String result;
        HWND owner = OwningWindow() ? OwningWindow()->Handle() : nullptr;
        if (!::OpenClipboard(owner))
            return result;
        HANDLE data = ::GetClipboardData(CF_UNICODETEXT);
        if (data)
        {
            const SIZE_T bytes = ::GlobalSize(data);
            if (bytes >= sizeof(wchar_t) && bytes <= 16u * 1024u * 1024u && bytes % sizeof(wchar_t) == 0)
            {
                const wchar_t* text = static_cast<const wchar_t*>(::GlobalLock(data));
                if (text)
                {
                    const SIZE_T capacity = bytes / sizeof(wchar_t);
                    SIZE_T length = 0;
                    while (length < capacity && text[length])
                        ++length;
                    // Never wcslen() an untrusted clipboard allocation without a bound.
                    if (length < capacity)
                        result.Assign(text, static_cast<LKT::usize>(length));
                    ::GlobalUnlock(data);
                }
            }
        }
        ::CloseClipboard();
        return result;
    }

    bool TextBox::Copy()
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->Copy();
        return CheckAccess() && IsInputEnabled() && CopySelectionToClipboard();
    }

    bool TextBox::Cut()
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->Copy(true);
        if (!CanExecuteEditCommand(TextEditCommand::Cut))
            return false;
        if (!CopySelectionToClipboard())
            return false; // Do not delete on copy failure.
        DeleteSelection();
        RefreshAfterEditCommand();
        return true;
    }

    bool TextBox::Paste()
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->Paste();
        if (!CanExecuteEditCommand(TextEditCommand::Paste))
            return false;
        LKT::String text = ReadClipboardText();
        if (text.IsEmpty())
            return false;
        if (!IsMaskedInput() && m_inputFormat == TextInputFormat::None && !IsNumberMode())
        {
            LKT::String normalized;
            for (LKT::usize i = 0; i < text.Length(); ++i)
            {
                if (text[i] == L'\r' || text[i] == L'\n')
                {
                    if (text[i] == L'\r' && i + 1 < text.Length() && text[i + 1] == L'\n')
                        ++i;
                    normalized.Append(m_acceptsReturn ? L'\n' : L' ');
                }
                else
                    normalized.Append(text[i]);
            }
            text = static_cast<LKT::String&&>(normalized);
        }
        if (!InsertText(text))
            return false; // Same transactional mask/filter path as typing.
        RefreshAfterEditCommand();
        return true;
    }

    CursorKind TextBox::QueryCursor(Point point) const noexcept
    {
        if (IsCodeMode() && m_codeEditor)
            return m_codeEditor->QueryCursor(point);
        if (!m_enabled)
            return CursorKind::Arrow;
        if (m_mouseSelecting)
            return CursorKind::IBeam;
        if (m_overlay.IsDragging() || m_overlay.IsInteractiveAt(point))
            return CursorKind::Hand;
        if (HitActionAt(point) != HitAction::None)
            return CursorKind::Hand;
        // Read-only text still supports selection/copy, therefore remains I-beam.
        return CursorKind::IBeam;
    }

    void TextBox::OnMouseCaptureLost()
    {
        if (IsCodeMode() && m_codeEditor)
        {
            m_codeEditor->OnMouseCaptureLost();
            return;
        }
        m_mouseSelecting = false;
        m_pressedAction = HitAction::None;
        m_overlay.OnMouseUp();
        InvalidateVisual();
    }

}
