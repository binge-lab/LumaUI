#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    class Button;
    enum class TextBlockMode
    {
        Text,
        Alert,
        Divider
    };
    enum class AlertType
    {
        Info,
        Success,
        Warning,
        Error
    };
    enum class AlertVariant
    {
        Outlined,
        Filled
    };

    enum class DividerOrientation
    {
        Horizontal,
        Vertical
    };
    enum class DividerTitlePlacement
    {
        Start,
        Center,
        End
    };

    // Plain text is still the default and allocates no action/close controls.
    // Alert is a presentation of TextBlock, not a second independent widget.
    class TextBlock final : public Control
    {
    public:
        typedef bool (*AlertClosingHandler)(TextBlock& sender, void* context);
        typedef void (*AlertClosedHandler)(TextBlock& sender, void* context);
        typedef void (*AlertActionHandler)(TextBlock& sender, unsigned int command, void* context);

        typedef void (*ExpandedChangedHandler)(TextBlock& sender, bool expanded, void* context);
        typedef void (*CopiedHandler)(TextBlock& sender, bool success, void* context);

        void SetEllipsis(bool value);
        bool Ellipsis() const noexcept
        {
            return m_ellipsis;
        }
        void SetEllipsisRows(unsigned int value);
        unsigned int EllipsisRows() const noexcept
        {
            return m_ellipsisRows;
        }
        void SetExpandable(bool value);
        bool Expandable() const noexcept
        {
            return m_expandable;
        }
        void SetExpanded(bool value);
        bool Expanded() const noexcept
        {
            return m_expanded;
        }
        bool HasOverflow() const noexcept
        {
            return m_hasOverflow;
        }
        void SetExpandText(const LKT::String& value);
        void SetCollapseText(const LKT::String& value);
        void SetCopyable(bool value);
        bool Copyable() const noexcept
        {
            return m_copyable;
        }
        bool CopyText();
        const LKT::String& DisplayText() const noexcept
        {
            return m_displayText;
        }
        void SetExpandedChangedHandler(ExpandedChangedHandler handler, void* context = nullptr) noexcept;
        void SetCopiedHandler(CopiedHandler handler, void* context = nullptr) noexcept;
        void SetDividerOrientation(DividerOrientation value);
        DividerOrientation GetDividerOrientation() const noexcept
        {
            return m_dividerOrientation;
        }
        void SetTitlePlacement(DividerTitlePlacement value);
        DividerTitlePlacement TitlePlacement() const noexcept
        {
            return m_titlePlacement;
        }
        void SetDividerStyle(StrokeStyle value);
        StrokeStyle DividerStyle() const noexcept
        {
            return m_dividerStyle;
        }
        void SetDividerThickness(float value);
        float DividerThickness() const noexcept
        {
            return m_dividerThickness;
        }
        void SetDividerColor(const Color& value);
        void SetDividerTitleGap(float value);
        TextBlock() = default;
        ~TextBlock() override;
        void SetText(const LKT::String& text);

        void SetText(LKT::String&& text)
        {
            SetText(static_cast<const LKT::String&>(text));
        }
        void SetText(const wchar_t* text)
        {
            SetText(LKT::String(text));
        }
        const LKT::String& Text() const noexcept
        {
            return m_text;
        }
        // Title is an alias of Text, matching Alert terminology without duplicate storage.
        void SetTitle(const LKT::String& text)
        {
            SetText(text);
        }
        const LKT::String& Title() const noexcept
        {
            return m_text;
        }
        void SetFontSize(float value) noexcept;

        float FontSize() const noexcept
        {
            return m_fontSize;
        }
        void SetTextWrapping(bool value) noexcept;

        bool TextWrapping() const noexcept
        {
            return m_wrap;
        }
        void SetMode(TextBlockMode value);

        TextBlockMode Mode() const noexcept
        {
            return m_mode;
        }
        bool IsAlert() const noexcept
        {
            return m_mode == TextBlockMode::Alert;
        }
        // Selecting a semantic type also enables Alert presentation.
        void SetAlertType(AlertType value);
        AlertType GetAlertType() const noexcept;
        void SetAlertVariant(AlertVariant value) noexcept;

        AlertVariant GetAlertVariant() const noexcept
        {
            return m_variant;
        }
        void SetDescription(const LKT::String& value);

        const LKT::String& Description() const noexcept
        {
            return m_description;
        }
        void SetDescriptionFontSize(float value) noexcept;

        float DescriptionFontSize() const noexcept
        {
            return m_descriptionFontSize;
        }
        void SetShowIcon(bool value) noexcept;

        bool ShowIcon() const noexcept
        {
            return m_showIconExplicit ? m_showIcon : m_banner;
        }
        void SetAlertIcon(const LKT::String& value);

        const LKT::String& AlertIcon() const noexcept
        {
            return m_icon;
        }
        void SetBanner(bool value);

        bool Banner() const noexcept
        {
            return m_banner;
        }
        void SetClosable(bool value);

        bool Closable() const noexcept
        {
            return m_closable;
        }
        void SetCloseDisabled(bool value);

        bool CloseDisabled() const noexcept
        {
            return m_closeDisabled;
        }
        void SetCloseText(const LKT::String& value);

        const LKT::String& CloseText() const noexcept
        {
            return m_closeText;
        }
        void SetCloseIcon(const LKT::String& value);

        const LKT::String& CloseIcon() const noexcept
        {
            return m_closeIcon;
        }
        void SetCloseDuration(unsigned int milliseconds) noexcept;

        unsigned int CloseDuration() const noexcept
        {
            return m_closeDuration;
        }
        bool IsClosing() const noexcept
        {
            return m_closing;
        }
        bool IsClosed() const noexcept
        {
            return m_closed;
        }
        bool CloseAlert(bool animate = true);
        void ResetAlert();

        // Convenience single action and an extensible row of real Button controls.
        void SetActionText(const LKT::String& value);

        const LKT::String& ActionText() const noexcept
        {
            return m_actionText;
        }
        void SetActionDisabled(bool value);

        bool ActionDisabled() const noexcept
        {
            return m_actionDisabled;
        }
        Button* AddAction(const LKT::String& text, unsigned int command = 0);
        // On success takes ownership; on failure the caller keeps ownership.
        bool AddAction(Button* button, unsigned int command = 0);
        void SetAlertClosingHandler(AlertClosingHandler handler, void* context = nullptr) noexcept;
        void SetAlertClosedHandler(AlertClosedHandler handler, void* context = nullptr) noexcept;
        void SetAlertActionHandler(AlertActionHandler handler, void* context = nullptr) noexcept;
        void SetEnabled(bool value);

        bool IsEnabled() const noexcept
        {
            return m_enabled;
        }
        bool IsInputEnabled() const noexcept override
        {
            return m_enabled && !m_closing && !m_closed;
        }
        void SetPadding(const Thickness& value) noexcept;
        void SetCornerRadius(float value) noexcept override;
        float CornerRadius() const noexcept override;
        void SetBorderEnabled(bool value) noexcept override;
        bool BorderEnabled() const noexcept override;
        CursorKind QueryCursor(Point point) const noexcept override;
        bool AcceptsPointerAction(Point point) const noexcept override;
        UIElement* HitTest(Point point) override;
        UIElement* FindName(const LKT::String& name) override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        bool ProcessAccessKey(wchar_t key) override;
        LKT::usize ChildCount() const noexcept;
        UIElement* ChildAt(LKT::usize index) const noexcept;

        LKT::usize AutomationChildCount() const noexcept override
        {
            return ChildCount();
        }
        UIElement* AutomationChildAt(LKT::usize index) const noexcept override
        {
            return ChildAt(index);
        }
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;
        void Render(RenderContext& context) override;
        bool ProvidesOpaqueCoverage(Rect& coverage) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;
        void ResolveAppearanceState(ControlAppearanceState& state) const noexcept override;

        bool IsControlDisabled() const noexcept override
        {
            return !IsInputEnabled();
        }
    private:
        struct ActionEntry
        {
            TextBlock* owner = nullptr;
            Button* button = nullptr;
            unsigned int command = 0;
            bool visible = true;
            Rect rect{};
        };

        struct AlertLayout
        {
            Rect title{}, description{}, icon{}, close{};
            float height = 0.0f;
        };

        ActionEntry* EntryAt(LKT::usize index) const noexcept;
        bool EnsureCloseButton();
        void UpdateCloseButton();
        bool OwnsFocus() const noexcept;
        void ReleaseChildFocus();
        void CompleteClose();
        void AppearanceChanged(bool layout);
        float FadeFactor() const noexcept;
        Thickness EffectivePadding() const noexcept;
        Color AlertTone() const noexcept;
        const wchar_t* EffectiveIcon() const noexcept;
        AlertLayout BuildAlertLayout(float width);
        static Size MeasureTextValue(const LKT::String& text, float size, float width, bool wrap);
        static void CloseClicked(Button& button, RoutedEventArgs& args, void* context);
        static void ActionClicked(Button& button, RoutedEventArgs& args, void* context);

        void EnsureParagraphButtons();
        Size BuildParagraphLayout(float width);
        void ArrangeParagraphButtons();
        void RenderParagraph(RenderContext& context);
        void RenderDivider(RenderContext& context);
        Size MeasureDivider(const Size& availableSize);
        static void ExpandClicked(Button&, RoutedEventArgs&, void* context);
        static void CopyClicked(Button&, RoutedEventArgs&, void* context);
        Button* m_expandButton = nullptr;
        Button* m_copyButton = nullptr;
        bool m_ellipsis = false;
        bool m_expandable = true;
        bool m_expanded = false;
        bool m_copyable = false;
        bool m_hasOverflow = false;
        bool m_paragraphDirty = true;
        unsigned int m_ellipsisRows = 3;
        float m_paragraphWidth = -1.0f;
        Size m_paragraphSize{};
        Rect m_paragraphRect{}, m_expandRect{}, m_copyRect{};
        LKT::String m_displayText;
        LKT::String m_expandText = L"展开";
        LKT::String m_collapseText = L"收起";
        unsigned long long m_copyFeedbackUntil = 0;
        ExpandedChangedHandler m_onExpanded = nullptr;
        CopiedHandler m_onCopied = nullptr;
        void* m_expandedContext = nullptr;
        void* m_copiedContext = nullptr;
        DividerOrientation m_dividerOrientation = DividerOrientation::Horizontal;
        DividerTitlePlacement m_titlePlacement = DividerTitlePlacement::Center;
        StrokeStyle m_dividerStyle = StrokeStyle::Solid;
        float m_dividerThickness = 1.0f;
        float m_dividerTitleGap = 12.0f;
        Color m_dividerColor{};
        bool m_dividerColorExplicit = false;

        LKT::String m_text, m_description, m_icon, m_closeText, m_actionText;
        LKT::String m_closeIcon = L"Close";
        float m_fontSize = 16.0f;
        float m_descriptionFontSize = 14.0f;
        bool m_wrap = false;
        TextBlockMode m_mode = TextBlockMode::Text;
        AlertType m_alertType = AlertType::Info;
        AlertVariant m_variant = AlertVariant::Outlined;
        bool m_typeExplicit = false;
        bool m_showIcon = false, m_showIconExplicit = false;
        bool m_banner = false, m_closable = false, m_closeDisabled = false;
        bool m_paddingExplicit = false, m_cornerExplicit = false, m_alertBorderExplicit = false;
        bool m_enabled = true, m_actionDisabled = false;
        Button* m_closeButton = nullptr;
        LKT::PointerArray m_actions;
        ActionEntry* m_primaryAction = nullptr;
        AlertLayout m_layout{};
        bool m_closing = false, m_closed = false, m_closeRequested = false;
        unsigned int m_closeDuration = 200;
        unsigned long long m_closeStart = 0;
        float m_savedHeight = -1.0f, m_closeHeight = 0.0f;
        Thickness m_savedMargin{};
        AlertClosingHandler m_onClosing = nullptr;
        AlertClosedHandler m_onClosed = nullptr;
        AlertActionHandler m_onAction = nullptr;
        void* m_closingContext = nullptr;
        void* m_closedContext = nullptr;
        void* m_actionContext = nullptr;
    };
}
