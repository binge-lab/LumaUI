#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Platform/Clipboard.h>
#include <LumaUI/Core/Application.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <math.h>

namespace
{
    LUI::TextFlowMetrics Flow(const LKT::String& text, float fontSize, float width, bool wrap)
    {
        LUI::Application* application = LUI::Application::Current();
        if (application && application->DWriteFactory())
        {
            LUI::RenderContext metrics(nullptr, application->DWriteFactory());
            const LUI::TextFlowMetrics measured = metrics.MeasureTextFlow(text, fontSize, width, wrap);
            if (measured.lineCount)
                return measured;
        }
        // Only for detached/pre-Application measurement and portable tests.
        // Production uses the exact DirectWrite layout used by DrawTextEx.
        LUI::TextFlowMetrics result{};
        if (width <= 0.0f)
            return result;
        result.lineCount = 1;
        result.lastLineHeight = fontSize * 1.45f;
        float x = 0.0f, maximum = 0.0f;
        for (LKT::usize i = 0; i < text.Length(); ++i)
        {
            const wchar_t character = text[i];
            if (character == L'\r')
                continue;
            if (character == L'\n')
            {
                maximum = LKT::Max(maximum, x);
                x = 0.0f;
                ++result.lineCount;
                continue;
            }
            const float advance = fontSize * (character >= 0x2e80 ? 1.0f : 0.56f);
            if (wrap && x > 0.0f && x + advance > width)
            {
                maximum = LKT::Max(maximum, x);
                x = 0.0f;
                ++result.lineCount;
            }
            x += advance;
        }
        result.trailing = {x, (result.lineCount - 1) * result.lastLineHeight};
        result.size = {LKT::Max(maximum, x), result.lineCount * result.lastLineHeight};
        return result;
    }

    LUI::Rect At(const LUI::Rect& relative, const LUI::Rect& owner)
    {
        return {owner.x + relative.x, owner.y + relative.y, relative.width, relative.height};
    }

    LKT::usize SafePrefix(const LKT::String& text, LKT::usize length)
    {
        // Never split UTF-16 surrogate pairs or a CR/LF pair.
        if (length && length < text.Length())
        {
            const unsigned int last = static_cast<unsigned int>(text[length - 1]);
            const unsigned int next = static_cast<unsigned int>(text[length]);
            if ((last >= 0xd800 && last <= 0xdbff && next >= 0xdc00 && next <= 0xdfff) ||
                (last == L'\r' && next == L'\n'))
                --length;
        }
        return length;
    }
}

namespace LUI
{
    void TextBlock::EnsureParagraphButtons()
    {
        if (m_ellipsis && m_expandable && !m_expandButton)
        {
            m_expandButton = new Button();
            m_expandButton->SetType(ButtonType::Link);
            m_expandButton->SetFontSize(13.0f);
            m_expandButton->SetHeight(22.0f);
            m_expandButton->SetPadding({4.0f, 0.0f, 4.0f, 0.0f});
            m_expandButton->SetText(L"");
            m_expandButton->SetIcon(m_expanded ? L"Up" : L"More");
            m_expandButton->SetToolTip(m_expanded ? m_collapseText : m_expandText);
            m_expandButton->SetWidth(24.0f);
            m_expandButton->SetForeground(Color::FromRgb(22, 119, 255));
            m_expandButton->SetFocusBorderThickness(0.0f);
            m_expandButton->SetBorderEnabled(false);
            m_expandButton->SetClickHandler(&TextBlock::ExpandClicked, this);
            m_expandButton->SetParent(this);
            m_expandButton->AttachToWindow(OwningWindow());
        }
        if (m_copyable && !m_copyButton)
        {
            m_copyButton = new Button();
            m_copyButton->SetType(ButtonType::Text);
            m_copyButton->SetForeground(Color::FromRgb(22, 119, 255));
            m_copyButton->SetFocusBorderThickness(0.0f);
            m_copyButton->SetBorderEnabled(false);
            m_copyButton->SetText(L"");
            m_copyButton->SetIcon(L"Copy");
            m_copyButton->SetToolTip(L"复制全文");
            m_copyButton->SetWidth(24.0f);
            m_copyButton->SetHeight(22.0f);
            m_copyButton->SetPadding(Thickness(0.0f));
            m_copyButton->SetClickHandler(&TextBlock::CopyClicked, this);
            m_copyButton->SetParent(this);
            m_copyButton->AttachToWindow(OwningWindow());
        }
    }

    void TextBlock::SetEllipsis(bool value)
    {
        if (!CheckAccess())
            return;
        m_ellipsis = value;
        EnsureParagraphButtons();
        AppearanceChanged(true);
    }

    void TextBlock::SetEllipsisRows(unsigned int value)
    {
        if (!CheckAccess())
            return;
        m_ellipsisRows = value < 1 ? 1 : (value > 1000 ? 1000 : value);
        AppearanceChanged(true);
    }

    void TextBlock::SetExpandable(bool value)
    {
        if (!CheckAccess())
            return;
        m_expandable = value;
        if (!value)
            m_expanded = false;
        EnsureParagraphButtons();
        if (m_expandButton)
        {
            m_expandButton->SetIcon(m_expanded ? L"Up" : L"More");
            m_expandButton->SetToolTip(m_expanded ? m_collapseText : m_expandText);
        }
        AppearanceChanged(true);
    }

    void TextBlock::SetExpanded(bool value)
    {
        if (!CheckAccess() || m_expanded == value || (value && !m_expandable))
            return;
        m_expanded = value;
        if (m_expandButton)
        {
            m_expandButton->SetIcon(value ? L"Up" : L"More");
            m_expandButton->SetToolTip(value ? m_collapseText : m_expandText);
        }
        AppearanceChanged(true);
        NotifyPropertyChanged(L"Expanded");
        if (m_onExpanded)
            m_onExpanded(*this, value, m_expandedContext);
    }

    void TextBlock::SetExpandText(const LKT::String& value)
    {
        if (CheckAccess())
        {
            m_expandText = value;
            if (m_expandButton && !m_expanded)
                m_expandButton->SetToolTip(value);
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetCollapseText(const LKT::String& value)
    {
        if (CheckAccess())
        {
            m_collapseText = value;
            if (m_expandButton && m_expanded)
                m_expandButton->SetToolTip(value);
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetCopyable(bool value)
    {
        if (!CheckAccess())
            return;
        m_copyable = value;
        EnsureParagraphButtons();
        AppearanceChanged(true);
    }

    bool TextBlock::CopyText()
    {
        if (!CheckAccess() || !m_enabled || m_mode != TextBlockMode::Text || m_text.IsEmpty())
            return false;
        const bool success = Clipboard::SetText(OwningWindow() ? OwningWindow()->Handle() : nullptr, m_text);
        if (m_copyButton)
        {
            m_copyButton->SetIcon(success ? L"Check" : L"Copy");
            m_copyButton->SetToolTip(success ? L"已复制" : L"复制失败，请重试");
        }
        if (success)
        {
            m_copyFeedbackUntil = ::GetTickCount64() + 1500ull;
            if (OwningWindow())
                OwningWindow()->RegisterAnimationClient(this);
        }
        if (m_onCopied)
            m_onCopied(*this, success, m_copiedContext);
        return success;
    }

    void TextBlock::SetExpandedChangedHandler(ExpandedChangedHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_onExpanded = handler;
            m_expandedContext = context;
        }
    }

    void TextBlock::SetCopiedHandler(CopiedHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_onCopied = handler;
            m_copiedContext = context;
        }
    }

    void TextBlock::ExpandClicked(Button&, RoutedEventArgs& event, void* context)
    {
        event.handled = true;
        TextBlock* sender = static_cast<TextBlock*>(context);
        sender->SetExpanded(!sender->Expanded());
    }

    void TextBlock::CopyClicked(Button&, RoutedEventArgs& event, void* context)
    {
        event.handled = true;
        static_cast<TextBlock*>(context)->CopyText();
    }

    Size TextBlock::BuildParagraphLayout(float width)
    {
        if (!isfinite(width) || width > 100000.0f)
            width = 100000.0f;
        width = LKT::Max(0.0f, width);
        if (!m_paragraphDirty && m_paragraphWidth == width)
            return m_paragraphSize;
        m_paragraphDirty = false;
        m_paragraphWidth = width;
        const Thickness padding = m_paddingExplicit ? Padding() : Thickness{};
        const float inner = LKT::Max(0.0f, width - padding.left - padding.right);
        const bool wrap = m_wrap || m_ellipsis;
        m_expandRect = {};
        m_copyRect = {};
        m_displayText = m_text;
        TextFlowMetrics flow = Flow(m_text, m_fontSize, inner, wrap);
        m_hasOverflow = m_ellipsis && flow.lineCount > m_ellipsisRows;
        const bool expand = m_hasOverflow && m_expandable && m_expandButton;
        const bool copy = m_copyable && !m_text.IsEmpty() && m_copyButton;
        float expandWidth = 0.0f;
        if (expand)
        {
            expandWidth = LKT::Min(inner, 24.0f);
        }
        const float copyWidth = copy ? LKT::Min(inner, 24.0f) : 0.0f;
        const float tail = expandWidth + copyWidth + (expand && copy ? 4.0f : 0.0f);
        if (m_hasOverflow && !m_expanded)
        {
            LKT::usize low = 0, high = m_text.Length();
            // Reserve room for the interactive tail on the last permitted line.
            while (low < high)
            {
                const LKT::usize middle = low + (high - low + 1) / 2;
                LKT::String candidate = m_text.SubString(0, SafePrefix(m_text, middle));
                if (!expand)
                    candidate.Append(L"...");
                const TextFlowMetrics measured = Flow(candidate, m_fontSize, inner, true);
                const bool fits = measured.lineCount < m_ellipsisRows ||
                    (measured.lineCount == m_ellipsisRows &&
                     (tail > inner || measured.trailing.x + tail + (tail > 0.0f ? 4.0f : 0.0f) <= inner));
                if (fits)
                    low = middle;
                else
                    high = middle - 1;
            }
            m_displayText = m_text.SubString(0, SafePrefix(m_text, low));
            // Trailing blanks/newlines do not need to survive the visual abbreviation.
            while (!m_displayText.IsEmpty() &&
                   (m_displayText.Back() == L' ' || m_displayText.Back() == L'\r' || m_displayText.Back() == L'\n'))
                m_displayText = m_displayText.SubString(0, m_displayText.Length() - 1);
            if (!expand)
                m_displayText.Append(L"...");
            flow = Flow(m_displayText, m_fontSize, inner, true);
        }

        float height = flow.size.height;
        float x = flow.trailing.x + (m_displayText.IsEmpty() ? 0.0f : 4.0f);
        float y = flow.trailing.y;
        if (tail > 0.0f && x + tail > inner)
        {
            x = 0.0f;
            y = height;
        }
        if (expand && inner > 0.0f)
        {
            m_expandRect = {padding.left + x, padding.top + y, expandWidth, 22.0f};
            x += expandWidth + 4.0f;
            height = LKT::Max(height, y + 22.0f);
        }
        if (copy && inner > 0.0f)
        {
            if (x + copyWidth > inner)
            {
                x = 0.0f;
                y = height;
            }
            m_copyRect = {padding.left + x, padding.top + y, copyWidth, 22.0f};
            height = LKT::Max(height, y + 22.0f);
        }
        m_paragraphRect = {padding.left, padding.top, inner, flow.size.height};
        m_paragraphSize = {
            wrap ? width : LKT::Min(width, LKT::Max(flow.size.width, tail > 0.0f ? x + copyWidth : 0.0f) + padding.left + padding.right),
            height + padding.top + padding.bottom};
        return m_paragraphSize;
    }

    void TextBlock::ArrangeParagraphButtons()
    {
        if (m_expandButton)
        {
            m_expandButton->SetEnabled(m_enabled);
            m_expandButton->Arrange(At(m_expandRect, Bounds()));
        }
        if (m_copyButton)
        {
            m_copyButton->SetEnabled(m_enabled);
            m_copyButton->Arrange(At(m_copyRect, Bounds()));
        }
    }

    void TextBlock::RenderParagraph(RenderContext& context)
    {
        context.PushClip(Bounds());
        const Rect textRect = At(m_paragraphRect, Bounds());
        Color foreground = EffectiveForeground();
        if (!m_enabled)
            foreground.a *= 0.55f;
        if (!m_displayText.IsEmpty())
        {
            if (m_wrap || m_ellipsis)
                context.DrawTextEx(m_displayText, textRect, m_fontSize, foreground, true);
            else
            {
                Rect rect = textRect;
                if (!m_copyable && !m_ellipsis && !m_paddingExplicit)
                    rect = Bounds();
                context.DrawText(m_displayText, rect, m_fontSize, foreground);
            }
        }
        if (m_expandButton && m_expandRect.width > 0.0f)
            m_expandButton->Render(context);
        if (m_copyButton && m_copyRect.width > 0.0f)
            m_copyButton->Render(context);
        context.PopClip();
    }

    void TextBlock::SetDividerOrientation(DividerOrientation value)
    {
        if (CheckAccess())
        {
            m_dividerOrientation = value;
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetTitlePlacement(DividerTitlePlacement value)
    {
        if (CheckAccess())
        {
            m_titlePlacement = value;
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetDividerStyle(StrokeStyle value)
    {
        if (CheckAccess())
        {
            m_dividerStyle = value;
            AppearanceChanged(false);
        }
    }

    void TextBlock::SetDividerThickness(float value)
    {
        if (CheckAccess() && isfinite(value))
        {
            m_dividerThickness = LKT::Clamp(value, 0.0f, 20.0f);
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetDividerColor(const Color& value)
    {
        if (CheckAccess())
        {
            m_dividerColor = value;
            m_dividerColorExplicit = true;
            AppearanceChanged(false);
        }
    }

    void TextBlock::SetDividerTitleGap(float value)
    {
        if (CheckAccess() && isfinite(value))
        {
            m_dividerTitleGap = LKT::Clamp(value, 0.0f, 100.0f);
            AppearanceChanged(true);
        }
    }

    Size TextBlock::MeasureDivider(const Size& availableSize)
    {
        if (m_dividerOrientation == DividerOrientation::Vertical)
            return {LKT::Min(availableSize.width, 16.0f), LKT::Min(availableSize.height, 24.0f)};
        const float height = m_text.IsEmpty() ? LKT::Max(16.0f, m_dividerThickness) :
                             LKT::Max(m_fontSize * 1.45f + 12.0f, m_dividerThickness);
        return {availableSize.width, height};
    }

    void TextBlock::RenderDivider(RenderContext& context)
    {
        Rect rect = Bounds();
        const Thickness padding = m_paddingExplicit ? Padding() : Thickness{};
        rect.x += padding.left;
        rect.y += padding.top;
        rect.width = LKT::Max(0.0f, rect.width - padding.left - padding.right);
        rect.height = LKT::Max(0.0f, rect.height - padding.top - padding.bottom);
        if (rect.width <= 0.0f || rect.height <= 0.0f)
            return;
        const Color color = m_dividerColorExplicit ? m_dividerColor :
            ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(120, 120, 120));
        if (m_dividerOrientation == DividerOrientation::Vertical)
        {
            const float x = rect.x + rect.width * 0.5f;
            context.DrawLine({x, rect.y}, {x, rect.y + rect.height}, color, m_dividerThickness, m_dividerStyle);
            return;
        }
        const float y = rect.y + rect.height * 0.5f;
        if (m_text.IsEmpty())
        {
            context.DrawLine({rect.x, y}, {rect.x + rect.width, y}, color, m_dividerThickness, m_dividerStyle);
            return;
        }
        const float labelWidth = LKT::Min(rect.width, Flow(m_text, m_fontSize, 100000.0f, false).size.width);
        float x = rect.x + (rect.width - labelWidth) * 0.5f;
        if (m_titlePlacement == DividerTitlePlacement::Start)
            x = rect.x + LKT::Min(24.0f, LKT::Max(0.0f, rect.width - labelWidth));
        else if (m_titlePlacement == DividerTitlePlacement::End)
            x = rect.x + LKT::Max(0.0f, rect.width - labelWidth - 24.0f);
        const float leftEnd = LKT::Max(rect.x, x - m_dividerTitleGap);
        const float rightStart = LKT::Min(rect.x + rect.width, x + labelWidth + m_dividerTitleGap);
        if (leftEnd > rect.x)
            context.DrawLine({rect.x, y}, {leftEnd, y}, color, m_dividerThickness, m_dividerStyle);
        if (rightStart < rect.x + rect.width)
            context.DrawLine({rightStart, y}, {rect.x + rect.width, y}, color, m_dividerThickness, m_dividerStyle);
        context.PushClip(rect);
        context.DrawText(m_text, {x, rect.y, labelWidth, rect.height}, m_fontSize, EffectiveForeground());
        context.PopClip();
    }
}
