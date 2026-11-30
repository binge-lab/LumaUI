#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/Core/InputFormatValidator.h>
#include <LumaUI/Core/MaskedInput.h>
#include <LumaUI/Core/CodeDocument.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Text/StringArray.h>
#include <LumaKit/Core/Types.h>

namespace LUI
{
    class ListView;
    class PopupMenu;
    class CodeEditor;

    // IDs 1..10 are reserved for the built-in context-menu commands.
    // Application context-menu commands should use IDs >= 0x10000.
    enum class TextEditCommand : unsigned int
    {
        Undo = 1,
        Redo,
        Cut,
        Copy,
        Paste,
        Delete,
        SelectAll,
        FormatCode,
        FoldAll,
        UnfoldAll
    };
    enum class InputSize
    {
        Small,
        Middle,
        Large
    };

    enum class InputVariant
    {
        Outlined,
        Filled,
        Borderless,
        Underlined
    };

    enum class InputStatus
    {
        Normal,
        Warning,
        Error
    };

    enum class TextInputMode
    {
        Text,
        Number
    };

    class TextBox : public Control
    {
    public:
        void OnMouseCaptureLost() override;
        CursorKind QueryCursor(Point point) const noexcept override;
        // The default menu is populated before Opening. Clear it to replace it,
        // append entries to extend it, or return false to cancel this opening.
        typedef bool (*ContextMenuOpeningHandler)(TextBox& sender, PopupMenu& menu, void* context);
        typedef void (*ContextMenuCommandHandler)(TextBox& sender, unsigned int commandId, void* context);
        typedef void (*TextChangedHandler)(TextBox& sender, void* context);
        typedef void (*SubmitHandler)(TextBox& sender, const LKT::String& text, void* context);
        typedef void (*NumberChangedHandler)(TextBox& sender, double value, void* context);
        typedef void (*SuggestionSelectedHandler)(TextBox& sender, const LKT::String& value, void* context);
        typedef void (*SuggestionSearchHandler)(TextBox& sender, const LKT::String& value, void* context);

        typedef InputValidationState (*InputValidatorHandler)(
            TextBox& sender, const LKT::String& value, bool finalValidation, LKT::String& message, void* context);
        typedef void (*ValidationChangedHandler)(TextBox& sender, const InputValidationResult& result, void* context);
        typedef void (*InputRejectedHandler)(TextBox& sender, InputValidationError reason, void* context);

        TextBox();
        ~TextBox() override;

        // Code mode uses the same TextBox identity, bindings and focus owner.
        // PlainText restores ordinary input. Password/numeric/masked input and
        // code mode are mutually exclusive; selecting those modes leaves code mode.
        bool SetCodeLanguage(CodeLanguage value);
        CodeLanguage Language() const noexcept { return m_codeLanguage; }
        bool IsCodeMode() const noexcept { return m_codeLanguage != CodeLanguage::PlainText; }
        bool FormatCode(LKT::String& error);
        LKT::String CodeFormatError() const;
        void FoldAllCode(bool collapsed);
        bool ToggleCodeFold(int line);
        void SetCodeTabSize(int value) noexcept;
        int CodeTabSize() const noexcept { return m_codeTabSize; }
        void SetShowLineNumbers(bool value) noexcept;
        bool ShowLineNumbers() const noexcept { return m_showLineNumbers; }
        void SetCodeFolding(bool value) noexcept;
        bool CodeFolding() const noexcept { return m_codeFolding; }
        void SetSyntaxHighlighting(bool value) noexcept;
        bool SyntaxHighlighting() const noexcept { return m_syntaxHighlighting; }
        const CodeDocument* CodeModel() const noexcept;
        void AttachToWindow(Window* window) override;

        // Mask indices include fixed literals; Text() never includes prompt glyphs.
        // Use TryGetInputValue for business data: partial Text() is not a valid value.
        void SetInputEditMode(InputEditMode value);

        InputEditMode EditMode() const noexcept
        {
            return m_inputEditMode;
        }

        bool IsMaskedInput() const noexcept
        {
            return m_mask.IsConfigured();
        }

        bool IsMaskComplete() const noexcept
        {
            return IsMaskedInput() && m_mask.IsComplete();
        }

        // PromptChar/MaskedText retain their v1.19.8 structural snapshot contract.
        // On-screen empty slots use examples, never prompt characters or real data.
        void SetMaskExample(const LKT::String& value);

        const LKT::String& MaskExample() const noexcept
        {
            return m_maskExample;
        }

        bool MaskExampleApplied() const noexcept
        {
            return m_maskExampleApplied;
        }

        void SetMaskGhostOpacity(float value) noexcept;

        float MaskGhostOpacity() const noexcept
        {
            return m_maskGhostOpacity;
        }

        LKT::String MaskDisplayText() const;
        void SetMaskPromptChar(wchar_t value);

        wchar_t MaskPromptChar() const noexcept
        {
            return m_maskPromptChar;
        }

        LKT::String MaskedText() const
        {
            return IsMaskedInput() ? m_mask.Display(m_maskPromptChar) : m_text;
        }

        LKT::String RawInputText() const
        {
            return IsMaskedInput() ? m_mask.RawValue() : m_text;
        }

        bool TrySetText(const LKT::String& text);
        bool TryGetInputValue(LKT::String& value);
        bool UndoMaskEdit();
        bool RedoMaskEdit();

        // Format behavior is part of this editor, not a second native edit HWND.
        // ValidationOnly preserves invalid programmatic text. Masked assignments are atomic
        // and reject values which cannot fit the slots, preserving the previous content.
        void SetInputFormat(TextInputFormat value);

        TextInputFormat InputFormat() const noexcept
        {
            return m_inputFormat;
        }

        void SetInputMask(const LKT::String& value);

        const LKT::String& InputMask() const noexcept
        {
            return m_formatOptions.mask;
        }

        void SetRequired(bool value);

        bool Required() const noexcept
        {
            return m_formatOptions.required;
        }

        void SetMinLength(int value);

        int MinLength() const noexcept
        {
            return m_formatOptions.minLength;
        }

        void SetExactLength(int value);

        int ExactLength() const noexcept
        {
            return m_formatOptions.exactLength;
        }

        void SetTrimInput(bool value);

        bool TrimInput() const noexcept
        {
            return m_formatOptions.trim;
        }

        void SetAllowIPv6ZoneId(bool value);

        bool AllowIPv6ZoneId() const noexcept
        {
            return m_formatOptions.allowIPv6ZoneId;
        }

        void SetCharacterCase(InputCharacterCase value);

        InputCharacterCase CharacterCase() const noexcept
        {
            return m_formatOptions.characterCase;
        }

        void SetFilterInput(bool value) noexcept
        {
            if (CheckAccess())
                m_filterInput = value;
        }

        bool FilterInput() const noexcept
        {
            return m_filterInput;
        }

        void SetNormalizeOnCommit(bool value) noexcept
        {
            if (CheckAccess())
                m_normalizeOnCommit = value;
        }

        bool NormalizeOnCommit() const noexcept
        {
            return m_normalizeOnCommit;
        }

        void SetBlockInvalidSubmit(bool value) noexcept
        {
            if (CheckAccess())
                m_blockInvalidSubmit = value;
        }

        bool BlockInvalidSubmit() const noexcept
        {
            return m_blockInvalidSubmit;
        }

        void SetValidationTrigger(InputValidationTrigger value);

        InputValidationTrigger ValidationTrigger() const noexcept
        {
            return m_validationTrigger;
        }

        void SetValidationErrorText(const LKT::String& value);

        const LKT::String& ValidationErrorText() const noexcept
        {
            return m_validationErrorText;
        }

        const InputValidationResult& ValidationResult() const noexcept
        {
            return m_validationResult;
        }

        InputValidationState ValidationState() const noexcept
        {
            return m_validationResult.state;
        }

        const LKT::String& ValidationMessage() const noexcept
        {
            return m_validationResult.message;
        }

        bool IsInputValid() const noexcept
        {
            return !HasInputValidation() || m_validationResult.Accepted();
        }

        InputStatus EffectiveStatus() const noexcept;
        bool ValidateInput(bool finalValidation = true);
        bool CommitInput();
        bool NormalizeInput();
        void SetInputValidatorHandler(InputValidatorHandler handler, void* context = nullptr);

        void SetValidationChangedHandler(ValidationChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_validationChanged = handler;
                m_validationChangedContext = context;
            }
        }

        void SetInputRejectedHandler(InputRejectedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_inputRejected = handler;
                m_inputRejectedContext = context;
            }
        }

        void SetText(const LKT::String& text);

        void SetText(const wchar_t* text)
        {
            SetText(LKT::String(text));
        }

        void SetPlaceholder(const LKT::String& text)
        {
            if (!CheckAccess())
                return;
            m_placeholder = text;
            InvalidateVisual();
            NotifyPropertyChanged(L"Placeholder");
        }

        void SetPlaceholder(const wchar_t* text)
        {
            SetPlaceholder(LKT::String(text));
        }

        void SetPrefix(const LKT::String& text)
        {
            if (!CheckAccess())
                return;
            m_prefix = text;
            InvalidateLayout();
            InvalidateVisual();
        }

        void SetPrefix(const wchar_t* text)
        {
            SetPrefix(LKT::String(text));
        }

        void SetSuffix(const LKT::String& text)
        {
            if (!CheckAccess())
                return;
            m_suffix = text;
            InvalidateLayout();
            InvalidateVisual();
        }

        void SetSuffix(const wchar_t* text)
        {
            SetSuffix(LKT::String(text));
        }

        void SetSearchButtonText(const LKT::String& text)
        {
            if (!CheckAccess())
                return;
            m_searchButtonText = text;
            InvalidateLayout();
            InvalidateVisual();
        }

        void SetSearchButtonText(const wchar_t* text)
        {
            SetSearchButtonText(LKT::String(text));
        }

        void SetFontSize(float value) noexcept
        {
            if (!CheckAccess())
                return;
            m_fontSize = value > 0.0f ? value : 1.0f;
            SyncCodeOptions();
            InvalidateLayout();
            InvalidateVisual();
            NotifyPropertyChanged(L"FontSize");
        }

        void SetBorderColor(const Color& value) noexcept
        {
            Control::SetBorderColor(value);
        }

        void SetBorderStyle(StrokeStyle value) noexcept
        {
            Control::SetBorderStyle(value);
        }

        void SetFocusBorderColor(const Color& value) noexcept
        {
            UIElement::SetFocusBorderColor(value);
        }

        void SetAcceptsReturn(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_acceptsReturn =
                    IsCodeMode() ? true :
                    (m_inputMode == TextInputMode::Number || m_inputFormat != TextInputFormat::None || IsMaskedInput())
                        ? false
                        : value;
                InvalidateLayout();
                NotifyPropertyChanged(L"AcceptsReturn");
            }
        }

        void SetReadOnly(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_readOnly = value;
                SyncCodeOptions();
                InvalidateVisual();
            }
        }

        void SetEnabled(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_enabled = value;
                SetFocusable(value);
                SyncCodeOptions();
                InvalidateVisual();
            }
        }

        void SetWordWrap(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_wordWrap = (IsMaskedInput() || IsCodeMode()) ? false : value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetAllowClear(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_allowClear = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetPassword(bool value) noexcept
        {
            if (CheckAccess())
            {
                if (value && IsCodeMode())
                    SetCodeLanguage(CodeLanguage::PlainText);
                m_password = value;
                if (!value)
                    m_passwordVisible = false;
                InvalidateLayout();
                InvalidateVisual();
                NotifyPropertyChanged(L"MaskDisplayText");
            }
        }

        void SetPasswordRevealButton(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_passwordRevealButton = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetPasswordVisible(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_passwordVisible = value;
                InvalidateVisual();
                NotifyPropertyChanged(L"MaskDisplayText");
            }
        }

        void SetShowCount(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showCount = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetMaxLength(int value);

        void SetSearchButton(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_searchButton = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetAutoSize(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_autoSize = value;
                InvalidateLayout();
            }
        }

        void SetAutoSizeRows(int minRows, int maxRows) noexcept;
        void SetInputSize(InputSize value) noexcept;

        void SetVariant(InputVariant value) noexcept
        {
            if (CheckAccess())
            {
                m_variant = value;
                InvalidateVisual();
            }
        }

        void SetStatus(InputStatus value) noexcept
        {
            if (CheckAccess())
            {
                m_status = value;
                InvalidateVisual();
            }
        }

        // Numeric input support. TextBox stays the single windowless edit control;
        // number mode only changes validation, stepping and integrated actions.
        void SetInputMode(TextInputMode value);

        void SetNumberMode(bool value)
        {
            SetInputMode(value ? TextInputMode::Number : TextInputMode::Text);
        }

        void SetMinimum(double value) noexcept;

        void ClearMinimum() noexcept
        {
            if (CheckAccess())
            {
                m_hasMinimum = false;
            }
        }

        void SetMaximum(double value) noexcept;

        void ClearMaximum() noexcept
        {
            if (CheckAccess())
            {
                m_hasMaximum = false;
            }
        }

        void SetStep(double value) noexcept;
        void SetPrecision(int value) noexcept;

        void SetNumberControls(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_numberControls = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetNumberKeyboard(bool value) noexcept
        {
            if (CheckAccess())
                m_numberKeyboard = value;
        }

        void SetChangeOnWheel(bool value) noexcept
        {
            if (CheckAccess())
                m_changeOnWheel = value;
        }

        void SetClampOnBlur(bool value) noexcept
        {
            if (CheckAccess())
                m_clampOnBlur = value;
        }

        void SetDecimalSeparator(wchar_t value);
        void SetNumberValue(double value);
        bool TryGetNumberValue(double& value) const noexcept;

        void Clear();

        // Auto-complete suggestions are integrated into TextBox. The popup stays
        // windowless and keeps keyboard/IME focus on this TextBox.
        void AddSuggestion(const LKT::String& value);
        void ClearSuggestions();
        void SetSuggestions(const LKT::StringArray& values);

        const LKT::StringArray& Suggestions() const noexcept
        {
            return m_suggestions;
        }

        void SetSuggestionsEnabled(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_suggestionsEnabled = value && !IsCodeMode();
                if (!m_suggestionsEnabled)
                    CloseSuggestionPopup();
            }
        }

        bool SuggestionsEnabled() const noexcept
        {
            return m_suggestionsEnabled;
        }

        void SetSuggestionMaxVisibleRows(int value) noexcept
        {
            if (CheckAccess())
                m_suggestionMaxVisibleRows = value < 1 ? 1 : value;
        }

        void SetSuggestionCaseSensitive(bool value) noexcept
        {
            if (CheckAccess())
                m_suggestionCaseSensitive = value;
        }

        void SetSuggestionSelectedHandler(SuggestionSelectedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_suggestionSelected = handler;
                m_suggestionSelectedContext = context;
            }
        }

        void SetSuggestionSearchHandler(SuggestionSearchHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_suggestionSearch = handler;
                m_suggestionSearchContext = context;
            }
        }

        void SetTextChangedHandler(TextChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_textChanged = handler;
                m_textChangedContext = context;
            }
        }

        void SetSubmitHandler(SubmitHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_submit = handler;
                m_submitContext = context;
            }
        }

        void SetNumberChangedHandler(NumberChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_numberChanged = handler;
                m_numberChangedContext = context;
            }
        }

        const LKT::String& Text() const noexcept
        {
            return m_text;
        }

        const LKT::String& Placeholder() const noexcept
        {
            return m_placeholder;
        }

        const LKT::String& Prefix() const noexcept
        {
            return m_prefix;
        }

        const LKT::String& Suffix() const noexcept
        {
            return m_suffix;
        }

        const LKT::String& SearchButtonText() const noexcept
        {
            return m_searchButtonText;
        }

        float FontSize() const noexcept
        {
            return m_fontSize;
        }

        bool AcceptsReturn() const noexcept
        {
            return m_acceptsReturn;
        }

        bool IsReadOnly() const noexcept
        {
            return m_readOnly;
        }

        bool IsEnabled() const noexcept
        {
            return m_enabled;
        }

        bool WordWrap() const noexcept
        {
            return m_wordWrap;
        }

        bool AllowClear() const noexcept
        {
            return m_allowClear;
        }

        bool IsPassword() const noexcept
        {
            return m_password;
        }

        bool PasswordVisible() const noexcept
        {
            return m_passwordVisible;
        }

        bool PasswordRevealButton() const noexcept
        {
            return m_passwordRevealButton;
        }

        bool ShowCount() const noexcept
        {
            return m_showCount;
        }

        int MaxLength() const noexcept
        {
            return m_maxLength;
        }

        bool HasSearchButton() const noexcept
        {
            return m_searchButton;
        }

        bool AutoSize() const noexcept
        {
            return m_autoSize;
        }

        int AutoSizeMinRows() const noexcept
        {
            return m_autoSizeMinRows;
        }

        int AutoSizeMaxRows() const noexcept
        {
            return m_autoSizeMaxRows;
        }

        InputSize SizeMode() const noexcept
        {
            return m_size;
        }

        InputVariant Variant() const noexcept
        {
            return m_variant;
        }

        InputStatus Status() const noexcept
        {
            return m_status;
        }

        TextInputMode InputMode() const noexcept
        {
            return m_inputMode;
        }

        bool IsNumberMode() const noexcept
        {
            return m_inputMode == TextInputMode::Number;
        }

        bool HasMinimum() const noexcept
        {
            return m_hasMinimum;
        }

        bool HasMaximum() const noexcept
        {
            return m_hasMaximum;
        }

        double Minimum() const noexcept
        {
            return m_minimum;
        }

        double Maximum() const noexcept
        {
            return m_maximum;
        }

        double Step() const noexcept
        {
            return m_step;
        }

        int Precision() const noexcept
        {
            return m_precision;
        }

        bool NumberControls() const noexcept
        {
            return m_numberControls;
        }

        bool NumberKeyboard() const noexcept
        {
            return m_numberKeyboard;
        }

        bool ChangeOnWheel() const noexcept
        {
            return m_changeOnWheel;
        }

        bool ClampOnBlur() const noexcept
        {
            return m_clampOnBlur;
        }

        wchar_t DecimalSeparator() const noexcept
        {
            return m_decimalSeparator;
        }

        float VerticalOffset() const noexcept;
        float HorizontalOffset() const noexcept;
        LKT::usize CaretIndex() const noexcept;

        LKT::usize SelectionStart() const noexcept;
        LKT::usize SelectionLength() const noexcept;

        bool HasSelection() const noexcept
        {
            return SelectionLength() != 0;
        }

        void Select(LKT::usize start, LKT::usize length);
        void SelectAll();

        void ClearSelection() noexcept;

        bool Copy();
        bool Cut();
        bool Paste();
        bool Undo();
        bool Redo();
        void ClearUndoHistory();
        bool CanUndo() const noexcept;
        bool CanRedo() const noexcept;
        bool DeleteSelectedText();
        LKT::String SelectedText() const;
        bool CanExecuteEditCommand(TextEditCommand command) const;
        bool ExecuteEditCommand(TextEditCommand command);
        void SetContextMenuEnabled(bool value) noexcept;

        bool ContextMenuEnabled() const noexcept
        {
            return m_contextMenuEnabled;
        }

        bool IsContextMenuOpen() const noexcept
        {
            return m_contextMenuOpen;
        }

        bool BuildDefaultContextMenu(PopupMenu& menu) const;
        bool ShowContextMenu(Point clientPoint, bool keyboard = false);

        void SetContextMenuOpeningHandler(ContextMenuOpeningHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_contextMenuOpening = handler;
                m_contextMenuOpeningContext = context;
            }
        }

        void SetContextMenuCommandHandler(ContextMenuCommandHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_contextMenuCommand = handler;
                m_contextMenuCommandContext = context;
            }
        }

        void OnPointerWithinChanged(bool value) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnPreviewKeyDown(KeyEventArgs& args) override;
        void OnContextMenu(ContextMenuEventArgs& args) override;
        void OnOwnedPopupClosed() override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        void OnTextInput(TextInputEventArgs& args) override;
        void OnImeComposition(ImeCompositionEventArgs& args) override;
        void OnGotFocus(FocusEventArgs& args) override;
        void OnLostFocus(FocusEventArgs& args) override;
        bool GetTextInputCaretRect(Rect& rect) const override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;
        void ResolveAppearanceState(ControlAppearanceState& state) const noexcept override;

        bool IsControlDisabled() const noexcept override
        {
            return !m_enabled;
        }

        void GetFocusVisualStyle(Color& color, float& thickness, StrokeStyle& strokeStyle) const noexcept override;

        float FocusVisualPadding() const noexcept override
        {
            return 0.0f;
        }

    private:
        static void OnCodeTextChanged(CodeEditor& sender, void* context);
        void SyncCodeOptions() noexcept;
        void ArrangeCodeEditor();
        void SyncCodeSelection() noexcept;
        CodeEditor* m_codeEditor = nullptr;
        CodeLanguage m_codeLanguage = CodeLanguage::PlainText;
        int m_codeTabSize = 4;
        bool m_showLineNumbers = true;
        bool m_codeFolding = true;
        bool m_syntaxHighlighting = true;
        bool m_beforeCodeReturn = false;
        bool m_beforeCodeWrap = false;

        enum class HitAction
        {
            None,
            Clear,
            Reveal,
            Search,
            NumberUp,
            NumberDown
        };

        bool ConfigureInputMask(TextInputFormat format, const InputFormatOptions& options, InputEditMode mode);
        bool InsertMaskedText(const LKT::String& text, bool typedCharacter);
        void DeleteMaskedRange(LKT::usize start, LKT::usize length, LKT::usize nextCaret);

        LKT::usize EditLength() const noexcept
        {
            return IsMaskedInput() ? m_mask.Length() : m_text.Length();
        }

        float MaskCellWidth() const noexcept;
        void DrawMaskedInput(RenderContext& context, const Rect& layoutRect);
        void RefreshMaskExample();
        void SaveEditUndo();
        bool RestoreEditHistory(bool redo);

        struct EditSnapshot
        {
            LKT::String display;
            LKT::usize caret = 0;
            LKT::usize anchor = 0;
        };

        Rect TextRect() const noexcept;
        Rect TextLayoutRect() const;
        Rect ClearButtonRect() const noexcept;
        Rect RevealButtonRect() const noexcept;
        Rect SearchButtonRect() const noexcept;
        Rect NumberControlsRect() const noexcept;
        Rect NumberUpRect() const noexcept;
        Rect NumberDownRect() const noexcept;
        Rect CountRect() const noexcept;
        HitAction HitActionAt(Point point) const noexcept;
        float PrefixWidth() const noexcept;
        float SuffixWidth() const noexcept;
        float CountWidth() const noexcept;
        float NumberControlsWidth() const noexcept;
        float TrailingInteractiveWidth() const noexcept;
        float TextLineHeight() const;
        void AdjustCaretVisualRect(Rect& rect) const noexcept;
        void UpdateScrollMetrics() const;
        void EnsureCaretVisible();
        void SyncOverlay() noexcept;
        void MoveCaret(LKT::usize next, bool extendSelection);
        void MoveVertical(int direction, bool extendSelection);
        LKT::usize HitTestIndex(Point point) const;
        bool CaretRect(LKT::usize index, Rect& rect, bool includeComposition = true) const;
        void ClampCaret() noexcept;
        void CollapseSelection(bool towardStart) noexcept;
        void DeleteSelection();
        void DeleteTextRange(LKT::usize start, LKT::usize length);
        LKT::usize PreviousTextBoundary(LKT::usize index) const noexcept;
        LKT::usize NextTextBoundary(LKT::usize index) const noexcept;
        LKT::usize WordBoundary(LKT::usize index, bool forward) const noexcept;
        LKT::usize LineBoundary(bool end) const noexcept;
        void RefreshAfterEditCommand();
        bool HasSelectedData() const noexcept;
        static void OnContextMenuCommand(unsigned int command, void* context);
        bool InsertText(const LKT::String& text);
        bool HasInputValidation() const noexcept;
        void InputRulesChanged();
        bool RejectInput(InputValidationError reason);
        void InsertCharacter(wchar_t character);
        void RaiseTextChanged();
        void RaiseSubmit();
        void RaiseNumberChangedIfValid();
        bool IsNumberCandidate(const LKT::String& text) const noexcept;
        bool TryParseNumberText(const LKT::String& text, double& value) const noexcept;
        LKT::String NormalizeIncomingNumberText(const LKT::String& text) const;
        LKT::String FormatNumber(double value) const;
        double ClampNumber(double value) const noexcept;
        double RoundNumber(double value) const noexcept;
        void NormalizeNumberText(bool clampToRange);
        void StepNumber(int direction);
        bool CopySelectionToClipboard() const;
        LKT::String ReadClipboardText() const;
        LKT::String ComposedText() const;
        LKT::String DisplayText() const;
        Color EffectiveBorderColor() const noexcept;
        int LogicalLineCount() const noexcept;
        void DrawClearButton(RenderContext& context, const Rect& rect, bool hot);
        void DrawRevealButton(RenderContext& context, const Rect& rect, bool hot);
        void DrawSearchButton(RenderContext& context, const Rect& rect, bool hot);
        void DrawNumberControls(RenderContext& context);
        void DrawAdornmentText(RenderContext& context, const LKT::String& text, const Rect& rect, bool trailing);
        static void OnSuggestionInvoked(ListView& sender, int index, const LKT::String& value, void* context);
        void RefreshSuggestionPopup(bool openWhenAvailable);
        bool SuggestionMatches(const LKT::String& option, const LKT::String& query) const;
        void SetSuggestionIndex(int index);
        void AcceptSuggestion(const LKT::String& value);
        void CloseSuggestionPopup();

        LKT::StringArray m_suggestions;
        ListView* m_suggestionPopup = nullptr;
        int m_suggestionMaxVisibleRows = 6;
        bool m_suggestionCaseSensitive = false;
        bool m_suggestionsEnabled = false;
        SuggestionSelectedHandler m_suggestionSelected = nullptr;
        void* m_suggestionSelectedContext = nullptr;
        SuggestionSearchHandler m_suggestionSearch = nullptr;
        void* m_suggestionSearchContext = nullptr;
        LKT::String m_text;
        LKT::String m_placeholder;
        LKT::String m_composition;
        LKT::String m_prefix;
        LKT::String m_suffix;
        LKT::String m_searchButtonText = L"Search";
        float m_fontSize = 16.0f;
        LKT::usize m_caretIndex = 0;
        LKT::usize m_selectionAnchor = 0;
        bool m_acceptsReturn = false;
        bool m_readOnly = false;
        bool m_enabled = true;
        bool m_contextMenuEnabled = true;
        bool m_contextMenuOpen = false;
        ContextMenuOpeningHandler m_contextMenuOpening = nullptr;
        void* m_contextMenuOpeningContext = nullptr;
        ContextMenuCommandHandler m_contextMenuCommand = nullptr;
        void* m_contextMenuCommandContext = nullptr;
        bool m_mouseSelecting = false;
        bool m_wordWrap = false;
        bool m_allowClear = false;
        bool m_password = false;
        bool m_passwordVisible = false;
        bool m_passwordRevealButton = true;
        bool m_showCount = false;
        bool m_searchButton = false;
        bool m_autoSize = false;
        int m_maxLength = 0;
        int m_autoSizeMinRows = 2;
        int m_autoSizeMaxRows = 6;
        InputSize m_size = InputSize::Middle;
        InputVariant m_variant = InputVariant::Outlined;
        InputStatus m_status = InputStatus::Normal;
        TextInputMode m_inputMode = TextInputMode::Text;
        TextInputFormat m_inputFormat = TextInputFormat::None;
        InputEditMode m_inputEditMode = InputEditMode::Auto;
        MaskedInput m_mask;
        wchar_t m_maskPromptChar = L'_';
        LKT::String m_maskExample;
        LKT::String m_maskExampleLayout;
        float m_maskGhostOpacity = 0.35f;
        bool m_maskExampleApplied = false;
        bool m_maskRulesChangedText = false;
        LKT::PointerArray m_undo;
        LKT::PointerArray m_redo;
        InputFormatOptions m_formatOptions;
        InputValidationResult m_validationResult;
        InputValidationTrigger m_validationTrigger = InputValidationTrigger::LostFocus;
        LKT::String m_validationErrorText;
        bool m_filterInput = true;
        bool m_normalizeOnCommit = true;
        bool m_blockInvalidSubmit = true;
        bool m_validationDisplayed = false;
        bool m_validatingInput = false;
        unsigned long long m_inputRevision = 0;
        InputValidatorHandler m_inputValidator = nullptr;
        void* m_inputValidatorContext = nullptr;
        ValidationChangedHandler m_validationChanged = nullptr;
        void* m_validationChangedContext = nullptr;
        InputRejectedHandler m_inputRejected = nullptr;
        void* m_inputRejectedContext = nullptr;
        bool m_hasMinimum = false;
        bool m_hasMaximum = false;
        double m_minimum = 0.0;
        double m_maximum = 0.0;
        double m_step = 1.0;
        int m_precision = -1;
        bool m_numberControls = true;
        bool m_numberKeyboard = true;
        bool m_changeOnWheel = false;
        bool m_clampOnBlur = true;
        wchar_t m_decimalSeparator = L'.';
        HitAction m_hotAction = HitAction::None;
        HitAction m_pressedAction = HitAction::None;
        mutable ScrollState m_verticalScroll;
        mutable ScrollState m_horizontalScroll;
        OverlayScrollBars m_overlay;
        TextChangedHandler m_textChanged = nullptr;
        void* m_textChangedContext = nullptr;
        SubmitHandler m_submit = nullptr;
        void* m_submitContext = nullptr;
        NumberChangedHandler m_numberChanged = nullptr;
        void* m_numberChangedContext = nullptr;
    };
}
