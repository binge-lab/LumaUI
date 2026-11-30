#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Core/Application.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <math.h>
#include <Windows.h>

namespace
{
    LUI::Color MixAlert(const LUI::Color& a, const LUI::Color& b, float t) noexcept
    {
        return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
    }

    LUI::Rect TranslateAlert(const LUI::Rect& r, const LUI::Rect& bounds, float offsetY = 0.0f) noexcept
    {
        return {bounds.x + r.x, bounds.y + r.y + offsetY, r.width, r.height};
    }
}

namespace LUI
{
    TextBlock::~TextBlock()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
        delete m_closeButton;
        delete m_expandButton;
        delete m_copyButton;
        for (LKT::usize i = 0; i < m_actions.Count(); ++i)
        {
            ActionEntry* entry = EntryAt(i);
            if (entry)
            {
                delete entry->button;
                delete entry;
            }
        }
    }

    void TextBlock::AppearanceChanged(bool layout)
    {
        if (layout)
            m_paragraphDirty = true;
        InvalidateVisual();
        InvalidateCursor();
        if (layout)
            InvalidateLayout();
    }

    void TextBlock::SetText(const LKT::String& text)
    {
        if (!CheckAccess() || m_text == text)
            return;
        m_text = text;
        AppearanceChanged(true);
        NotifyPropertyChanged(L"Text");
        NotifyPropertyChanged(L"Title");
    }

    void TextBlock::SetFontSize(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_fontSize = LKT::Max(1.0f, value);
        AppearanceChanged(true);
        NotifyPropertyChanged(L"FontSize");
    }

    void TextBlock::SetTextWrapping(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_wrap = value;
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetMode(TextBlockMode value)
    {
        if (!CheckAccess() || m_mode == value)
            return;
        if (m_closing || m_closed)
            ResetAlert();
        ReleaseChildFocus();
        m_mode = value;
        m_copyFeedbackUntil = 0;
        if (m_copyButton)
            m_copyButton->SetIcon(L"Copy");
        AppearanceChanged(true);
        NotifyPropertyChanged(L"Mode");
    }

    void TextBlock::SetAlertType(AlertType value)
    {
        if (!CheckAccess())
            return;
        m_alertType = value;
        m_typeExplicit = true;
        SetMode(TextBlockMode::Alert);
        AppearanceChanged(false);
        NotifyPropertyChanged(L"AlertType");
    }

    AlertType TextBlock::GetAlertType() const noexcept
    {
        return m_typeExplicit ? m_alertType : (m_banner ? AlertType::Warning : AlertType::Info);
    }

    void TextBlock::SetAlertVariant(AlertVariant value) noexcept
    {
        if (CheckAccess())
        {
            m_variant = value;
            AppearanceChanged(false);
        }
    }

    void TextBlock::SetDescription(const LKT::String& value)
    {
        if (!CheckAccess() || m_description == value)
            return;
        m_description = value;
        AppearanceChanged(true);
        NotifyPropertyChanged(L"Description");
    }

    void TextBlock::SetDescriptionFontSize(float value) noexcept
    {
        if (!CheckAccess() || !isfinite(value))
            return;
        m_descriptionFontSize = LKT::Max(1.0f, value);
        AppearanceChanged(true);
    }

    void TextBlock::SetShowIcon(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_showIcon = value;
            m_showIconExplicit = true;
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetAlertIcon(const LKT::String& value)
    {
        if (CheckAccess())
        {
            m_icon = value;
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetBanner(bool value)
    {
        if (!CheckAccess())
            return;
        m_banner = value;
        if (value)
            SetMode(TextBlockMode::Alert);
        AppearanceChanged(true);
    }

    void TextBlock::SetPadding(const Thickness& value) noexcept
    {
        if (!CheckAccess())
            return;
        m_paddingExplicit = true;
        m_paragraphDirty = true;
        Control::SetPadding({LKT::Max(0.0f, value.left),
                             LKT::Max(0.0f, value.top),
                             LKT::Max(0.0f, value.right),
                             LKT::Max(0.0f, value.bottom)});
    }

    void TextBlock::SetCornerRadius(float value) noexcept
    {
        if (CheckAccess())
        {
            m_cornerExplicit = true;
            Control::SetCornerRadius(value);
        }
    }

    float TextBlock::CornerRadius() const noexcept
    {
        return m_cornerExplicit ? Control::CornerRadius() : (IsAlert() && !m_banner ? 8.0f : 0.0f);
    }

    void TextBlock::SetBorderEnabled(bool value) noexcept
    {
        if (CheckAccess())
        {
            m_alertBorderExplicit = true;
            Control::SetBorderEnabled(value);
        }
    }

    bool TextBlock::BorderEnabled() const noexcept
    {
        if (m_alertBorderExplicit || !IsAlert())
            return Control::BorderEnabled();
        return !m_banner && m_variant == AlertVariant::Outlined;
    }

    Thickness TextBlock::EffectivePadding() const noexcept
    {
        if (m_paddingExplicit)
            return Padding();
        return m_description.IsEmpty() || m_banner ? Thickness(12.0f, 8.0f, 12.0f, 8.0f)
                                                   : Thickness(24.0f, 20.0f, 24.0f, 20.0f);
    }

    void TextBlock::SetEnabled(bool value)
    {
        if (!CheckAccess())
            return;
        m_enabled = value;
        if (!value)
            ReleaseChildFocus();
        AppearanceChanged(false);
    }

    bool TextBlock::EnsureCloseButton()
    {
        if (m_closeButton)
            return true;
        Button* button = new Button();
        if (!button)
            return false;
        button->SetType(ButtonType::Text);
        button->SetButtonSize(ButtonSize::Small);
        button->SetPadding(Thickness(4.0f));
        button->SetFontSize(13.0f);
        button->SetClickHandler(&TextBlock::CloseClicked, this);
        button->SetParent(this);
        m_closeButton = button;
        UpdateCloseButton();
        if (OwningWindow())
            button->AttachToWindow(OwningWindow());
        return true;
    }

    void TextBlock::UpdateCloseButton()
    {
        if (!m_closeButton)
            return;
        m_closeButton->SetText(m_closeText);
        m_closeButton->SetIcon(m_closeText.IsEmpty() ? m_closeIcon : LKT::String());
        m_closeButton->SetToolTip(m_closeText.IsEmpty() ? LKT::String(L"Close alert") : m_closeText);
        m_closeButton->SetEnabled(!m_closeDisabled);
    }

    void TextBlock::SetClosable(bool value)
    {
        if (!CheckAccess())
            return;
        m_closable = value;
        if (value)
            EnsureCloseButton();
        else if (OwningWindow() && OwningWindow()->FocusedElement() == m_closeButton)
            ReleaseChildFocus();
        AppearanceChanged(true);
    }

    void TextBlock::SetCloseDisabled(bool value)
    {
        if (!CheckAccess())
            return;
        m_closeDisabled = value;
        UpdateCloseButton();
        if (value && OwningWindow() && OwningWindow()->FocusedElement() == m_closeButton)
            ReleaseChildFocus();
        AppearanceChanged(false);
    }

    void TextBlock::SetCloseText(const LKT::String& value)
    {
        if (CheckAccess())
        {
            m_closeText = value;
            UpdateCloseButton();
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetCloseIcon(const LKT::String& value)
    {
        if (CheckAccess())
        {
            m_closeIcon = value;
            UpdateCloseButton();
            AppearanceChanged(true);
        }
    }

    void TextBlock::SetCloseDuration(unsigned int milliseconds) noexcept
    {
        if (CheckAccess())
            m_closeDuration = milliseconds > 5000u ? 5000u : milliseconds;
    }

    TextBlock::ActionEntry* TextBlock::EntryAt(LKT::usize index) const noexcept
    {
        return index < m_actions.Count() ? static_cast<ActionEntry*>(m_actions.At(index)) : nullptr;
    }

    bool TextBlock::AddAction(Button* button, unsigned int command)
    {
        if (!CheckAccess() || !button || button->Parent() || button->OwningWindow())
            return false;
        ActionEntry* entry = new ActionEntry();
        if (!entry)
            return false;
        entry->owner = this;
        entry->button = button;
        entry->command = command;
        if (!m_actions.Add(entry))
        {
            delete entry;
            return false;
        }
        button->SetParent(this);
        button->SetClickHandler(&TextBlock::ActionClicked, entry);
        if (OwningWindow())
            button->AttachToWindow(OwningWindow());
        AppearanceChanged(true);
        return true;
    }

    Button* TextBlock::AddAction(const LKT::String& text, unsigned int command)
    {
        if (!CheckAccess())
            return nullptr;
        Button* button = new Button();
        if (!button)
            return nullptr;
        button->SetText(text);
        button->SetButtonSize(ButtonSize::Small);
        if (!AddAction(button, command))
        {
            delete button;
            return nullptr;
        }
        return button;
    }

    void TextBlock::SetActionText(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_actionText = value;
        if (!m_primaryAction && !value.IsEmpty())
        {
            if (!AddAction(value, 0))
                return;
            m_primaryAction = EntryAt(m_actions.Count() - 1);
        }
        if (m_primaryAction)
        {
            if (value.IsEmpty() && OwningWindow() && OwningWindow()->FocusedElement() == m_primaryAction->button)
                ReleaseChildFocus();
            m_primaryAction->visible = !value.IsEmpty();
            m_primaryAction->button->SetText(value);
            m_primaryAction->button->SetEnabled(!m_actionDisabled);
        }
        AppearanceChanged(true);
    }

    void TextBlock::SetActionDisabled(bool value)
    {
        if (!CheckAccess())
            return;
        m_actionDisabled = value;
        if (m_primaryAction)
        {
            m_primaryAction->button->SetEnabled(!value);
            if (value && OwningWindow() && OwningWindow()->FocusedElement() == m_primaryAction->button)
                ReleaseChildFocus();
        }
        AppearanceChanged(false);
    }

    void TextBlock::SetAlertClosingHandler(AlertClosingHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_onClosing = handler;
            m_closingContext = context;
        }
    }

    void TextBlock::SetAlertClosedHandler(AlertClosedHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_onClosed = handler;
            m_closedContext = context;
        }
    }

    void TextBlock::SetAlertActionHandler(AlertActionHandler handler, void* context) noexcept
    {
        if (CheckAccess())
        {
            m_onAction = handler;
            m_actionContext = context;
        }
    }

    void TextBlock::CloseClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        TextBlock* self = static_cast<TextBlock*>(context);
        if (self && self->IsInputEnabled() && self->m_closable && !self->m_closeDisabled)
            self->CloseAlert();
    }

    void TextBlock::ActionClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        ActionEntry* entry = static_cast<ActionEntry*>(context);
        if (!entry || !entry->owner || !entry->visible)
            return;
        TextBlock* self = entry->owner;
        if (!self->IsAlert() || !self->IsInputEnabled())
            return;
        // No access to sender or entry after a user callback. It may schedule teardown.
        if (self->m_onAction)
            self->m_onAction(*self, entry->command, self->m_actionContext);
    }

    bool TextBlock::OwnsFocus() const noexcept
    {
        UIElement* focus = OwningWindow() ? OwningWindow()->FocusedElement() : nullptr;
        for (UIElement* node = focus; node; node = node->Parent())
            if (node == this)
                return true;
        return false;
    }

    void TextBlock::ReleaseChildFocus()
    {
        if (OwnsFocus())
            OwningWindow()->FocusElement(nullptr);
    }

    bool TextBlock::CloseAlert(bool animate)
    {
        if (!CheckAccess() || !IsAlert() || !m_enabled || m_closing || m_closed || m_closeRequested)
            return false;
        m_closeRequested = true;
        // Closing is cancellable. Callbacks must not destroy the sender synchronously.
        const bool accepted = !m_onClosing || m_onClosing(*this, m_closingContext);
        m_closeRequested = false;
        if (!accepted || !IsAlert() || m_closed || m_closing)
            return false;
        m_savedHeight = Height();
        m_savedMargin = Margin();
        m_closeHeight = Bounds().height;
        m_closeStart = ::GetTickCount64();
        m_closing = true;
        ReleaseChildFocus();
        InvalidateCursor();
        if (!animate || !m_closeDuration || !OwningWindow() || m_closeHeight <= 0.0f)
        {
            CompleteClose();
            return true;
        }
        OwningWindow()->RegisterAnimationClient(this);
        InvalidateAnimationVisual();
        return true;
    }

    float TextBlock::FadeFactor() const noexcept
    {
        if (!m_closing)
            return m_closed ? 0.0f : 1.0f;
        const unsigned long long now = ::GetTickCount64();
        const unsigned long long elapsed = now >= m_closeStart ? now - m_closeStart : 0;
        const float t = m_closeDuration ? LKT::Clamp(static_cast<float>(elapsed) / m_closeDuration, 0.0f, 1.0f) : 1.0f;
        return 1.0f - t * t * (3.0f - 2.0f * t);
    }

    void TextBlock::CompleteClose()
    {
        m_closing = false;
        m_closed = true;
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
        // Keep the object and children alive; no deletion inside mouse-up dispatch.
        SetHeight(0.0f);
        SetMargin({m_savedMargin.left, 0.0f, m_savedMargin.right, 0.0f});
        AppearanceChanged(true);
        NotifyPropertyChanged(L"IsClosed");
        if (m_onClosed)
            m_onClosed(*this, m_closedContext);
    }

    void TextBlock::ResetAlert()
    {
        if (!CheckAccess() || (!m_closing && !m_closed))
            return;
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
        m_closing = false;
        m_closed = false;
        m_closeStart = 0;
        SetHeight(m_savedHeight);
        SetMargin(m_savedMargin);
        AppearanceChanged(true);
        NotifyPropertyChanged(L"IsClosed");
    }

    void TextBlock::OnMasterAnimationTick(unsigned long long now)
    {
        if (m_copyFeedbackUntil && now >= m_copyFeedbackUntil)
        {
            m_copyFeedbackUntil = 0;
            if (m_copyButton)
            {
                m_copyButton->SetIcon(L"Copy");
                m_copyButton->SetToolTip(L"复制全文");
            }
            if (OwningWindow() && !m_closing)
                OwningWindow()->UnregisterAnimationClient(this);
            InvalidateAnimationVisual();
        }
        if (!m_closing)
            return;
        const unsigned long long elapsed = now >= m_closeStart ? now - m_closeStart : 0;
        if (elapsed >= m_closeDuration)
        {
            CompleteClose();
            return;
        }
        // Hidden alerts advance by absolute time, but never generate per-frame layout/paint.
        if (WasRenderedInCurrentWindowPass())
        {
            const float t = LKT::Clamp(static_cast<float>(elapsed) / m_closeDuration, 0.0f, 1.0f);
            const float factor = 1.0f - t * t * (3.0f - 2.0f * t);
            SetHeight(m_closeHeight * factor);
            InvalidateAnimationVisual();
        }
    }

    void TextBlock::AttachToWindow(Window* window)
    {
        Window* old = OwningWindow();
        if (old && old != window)
            old->UnregisterAnimationClient(this);
        Control::AttachToWindow(window);
        m_paragraphDirty = true;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
            ChildAt(i)->AttachToWindow(window);
        if (window && (m_closing || m_copyFeedbackUntil))
            window->RegisterAnimationClient(this);
    }

    LKT::usize TextBlock::ChildCount() const noexcept
    {
        return m_actions.Count() + (m_closeButton ? 1u : 0u) +
               (m_expandButton ? 1u : 0u) + (m_copyButton ? 1u : 0u);
    }

    UIElement* TextBlock::ChildAt(LKT::usize index) const noexcept
    {
        if (index < m_actions.Count())
            return EntryAt(index)->button;
        index -= m_actions.Count();
        if (m_closeButton)
        {
            if (index == 0)
                return m_closeButton;
            --index;
        }
        if (m_expandButton)
        {
            if (index == 0)
                return m_expandButton;
            --index;
        }
        return index == 0 ? m_copyButton : nullptr;
    }

    UIElement* TextBlock::FindName(const LKT::String& name)
    {
        if (UIElement* own = Control::FindName(name))
            return own;
        for (LKT::usize i = 0; i < ChildCount(); ++i)
            if (UIElement* found = ChildAt(i)->FindName(name))
                return found;
        return nullptr;
    }

    void TextBlock::CollectFocusable(LKT::PointerArray& elements)
    {
        if (!IsInputEnabled() || Opacity() <= 0.001f)
            return;
        Control::CollectFocusable(elements);
        if (m_mode == TextBlockMode::Text)
        {
            if (m_expandButton && m_expandRect.width > 0.0f)
                m_expandButton->CollectFocusable(elements);
            if (m_copyButton && m_copyRect.width > 0.0f)
                m_copyButton->CollectFocusable(elements);
            return;
        }
        if (!IsAlert())
            return;
        for (LKT::usize i = 0; i < m_actions.Count(); ++i)
        {
            ActionEntry* e = EntryAt(i);
            if (e->visible && e->button->IsInputEnabled())
                e->button->CollectFocusable(elements);
        }
        if (m_closable && m_closeButton && !m_closeDisabled)
            m_closeButton->CollectFocusable(elements);
    }

    bool TextBlock::ProcessAccessKey(wchar_t key)
    {
        if (!IsAlert() || !IsInputEnabled())
            return false;
        for (LKT::usize i = 0; i < m_actions.Count(); ++i)
        {
            ActionEntry* e = EntryAt(i);
            if (e->visible && e->button->IsInputEnabled() && e->button->ProcessAccessKey(key))
                return true;
        }
        return m_closable && m_closeButton && !m_closeDisabled && m_closeButton->ProcessAccessKey(key);
    }

    CursorKind TextBlock::QueryCursor(Point point) const noexcept
    {
        return IsAlert() ? CursorKind::Arrow : Control::QueryCursor(point);
    }

    bool TextBlock::AcceptsPointerAction(Point point) const noexcept
    {
        return !IsAlert() && Control::AcceptsPointerAction(point);
    }

    UIElement* TextBlock::HitTest(Point point)
    {
        if (m_closed || Opacity() <= 0.001f || !IsPointInsideVisualClip(point))
            return nullptr;
        if (m_mode == TextBlockMode::Text && IsInputEnabled())
        {
            if (m_expandButton && m_expandRect.width > 0.0f && m_expandButton->Bounds().Contains(point))
                return m_expandButton;
            if (m_copyButton && m_copyRect.width > 0.0f && m_copyButton->Bounds().Contains(point))
                return m_copyButton;
        }
        if (IsAlert() && IsInputEnabled())
        {
            if (m_closable && m_closeButton && m_closeButton->Bounds().Contains(point))
                return m_closeButton;
            for (LKT::usize i = m_actions.Count(); i > 0; --i)
            {
                ActionEntry* e = EntryAt(i - 1);
                if (e->visible && e->button->Bounds().Contains(point))
                    return e->button;
            }
        }
        return this;
    }

    Size TextBlock::MeasureTextValue(const LKT::String& text, float size, float width, bool wrap)
    {
        if (text.IsEmpty() || width <= 0.0f)
            return {};
        Application* app = Application::Current();
        if (app && app->DWriteFactory())
        {
            RenderContext metrics(nullptr, app->DWriteFactory());
            const Size measured = metrics.MeasureText(text, size, width, 100000.0f, wrap);
            if (measured.height > 0.0f)
                return measured;
        }
        // Deterministic fallback for detached objects before Application initialization.
        float maxWidth = 0.0f, line = 0.0f, lines = 1.0f;
        for (LKT::usize i = 0; i < text.Length(); ++i)
        {
            const wchar_t ch = text.CStr()[i];
            if (ch == L'\r')
                continue;
            if (ch == L'\n')
            {
                maxWidth = LKT::Max(maxWidth, line);
                line = 0;
                ++lines;
                continue;
            }
            const float advance = size * (ch >= 0x2e80 ? 1.0f : 0.56f);
            if (wrap && line > 0.0f && line + advance > width)
            {
                maxWidth = LKT::Max(maxWidth, line);
                line = 0;
                ++lines;
            }
            line += advance;
        }
        return {LKT::Min(width, LKT::Max(maxWidth, line)), lines * size * 1.45f};
    }

    TextBlock::AlertLayout TextBlock::BuildAlertLayout(float width)
    {
        AlertLayout layout{};
        width = LKT::Max(0.0f, width);
        const Thickness p = EffectivePadding();
        const float inner = LKT::Max(0.0f, width - p.left - p.right);
        const float iconSize = m_description.IsEmpty() ? 16.0f : 24.0f;
        const float iconSpace = ShowIcon() ? LKT::Min(inner, iconSize + 12.0f) : 0.0f;
        float closeWidth = 0.0f;
        if (m_closable && m_closeButton)
        {
            closeWidth =
                m_closeText.IsEmpty() ? 26.0f : MeasureTextValue(m_closeText, 13.0f, inner, false).width + 12.0f;
            closeWidth = LKT::Min(inner, closeWidth);
        }
        const float closeSpace = closeWidth > 0 ? closeWidth + 8.0f : 0.0f;
        float actionWidth = 0.0f, actionHeight = 0.0f;
        for (LKT::usize i = 0; i < m_actions.Count(); ++i)
        {
            ActionEntry* e = EntryAt(i);
            e->rect = {};
            if (!e->visible)
                continue;
            e->button->Measure({inner, 1000.0f});
            if (actionWidth > 0)
                actionWidth += 8.0f;
            actionWidth += e->button->DesiredSize().width;
            actionHeight = LKT::Max(actionHeight, e->button->DesiredSize().height);
        }
        const bool below = actionWidth > 0.0f && inner - iconSpace - closeSpace - actionWidth - 12.0f < 160.0f;
        const float actionSpace = actionWidth > 0.0f && !below ? actionWidth + 12.0f : 0.0f;
        const float textWidth = LKT::Max(0.0f, inner - iconSpace - closeSpace - actionSpace);
        const Size title = MeasureTextValue(m_text, m_fontSize, textWidth, true);
        const Size description = MeasureTextValue(m_description, m_descriptionFontSize, textWidth, true);
        const float gap = title.height > 0.0f && description.height > 0.0f ? 6.0f : 0.0f;
        const float textHeight = title.height + gap + description.height;
        float rowHeight = LKT::Max(textHeight, LKT::Max(ShowIcon() ? iconSize : 0.0f, closeWidth > 0 ? 26.0f : 0.0f));
        if (!below)
            rowHeight = LKT::Max(rowHeight, actionHeight);
        const bool detailed = !m_description.IsEmpty();
        const float textY = p.top + (detailed ? 0.0f : (rowHeight - textHeight) * 0.5f);
        layout.title = {p.left + iconSpace, textY, textWidth, title.height};
        layout.description = {p.left + iconSpace, textY + title.height + gap, textWidth, description.height};
        if (ShowIcon())
            layout.icon = {
                p.left, p.top + (detailed ? 0.0f : (rowHeight - iconSize) * 0.5f), LKT::Min(iconSize, inner), iconSize};
        if (closeWidth > 0)
            layout.close = {LKT::Max(p.left, width - p.right - closeWidth),
                            p.top + (detailed ? 0.0f : (rowHeight - 26.0f) * 0.5f),
                            closeWidth,
                            26.0f};
        float y = p.top, x = below ? p.left : LKT::Max(p.left, width - p.right - closeSpace - actionWidth);
        if (below)
            y += rowHeight + 10.0f;
        float lineHeight = 0.0f, endY = p.top + rowHeight;
        for (LKT::usize i = 0; i < m_actions.Count(); ++i)
        {
            ActionEntry* e = EntryAt(i);
            if (!e->visible)
                continue;
            const Size desired = e->button->DesiredSize();
            const float w = LKT::Min(inner, desired.width);
            if (below && x > p.left && x + w > width - p.right)
            {
                x = p.left;
                y += lineHeight + 8.0f;
                lineHeight = 0;
            }
            const float ay = below || detailed ? y : p.top + (rowHeight - desired.height) * 0.5f;
            e->rect = {x, ay, w, desired.height};
            x += w + 8.0f;
            lineHeight = LKT::Max(lineHeight, desired.height);
            endY = LKT::Max(endY, ay + desired.height);
        }
        layout.height = endY + p.bottom;
        return layout;
    }

    Size TextBlock::MeasureOverride(const Size& availableSize)
    {
        if (m_closed)
            return {};
        if (m_mode == TextBlockMode::Divider)
            return MeasureDivider(availableSize);
        if (m_mode == TextBlockMode::Text)
        {
            const float width = Width() >= 0.0f ? LKT::Min(Width(), availableSize.width) : availableSize.width;
            return BuildParagraphLayout(width);
        }
        float width = Width() >= 0.0f ? LKT::Min(availableSize.width, Width()) : availableSize.width;
        if (!isfinite(width) || width > 100000.0f)
            width = 480.0f;
        m_layout = BuildAlertLayout(width);
        return {width, m_layout.height};
    }

    void TextBlock::ArrangeOverride(const Size& finalSize)
    {
        if (m_closed)
            return;
        if (m_mode == TextBlockMode::Text)
        {
            BuildParagraphLayout(finalSize.width);
            ArrangeParagraphButtons();
            return;
        }
        if (m_mode == TextBlockMode::Divider)
            return;
        m_layout = BuildAlertLayout(finalSize.width);
        const float height = m_closing ? m_closeHeight : finalSize.height;
        const float offset = m_description.IsEmpty() ? LKT::Max(0.0f, (height - m_layout.height) * 0.5f) : 0.0f;
        m_layout.title.y += offset;
        m_layout.description.y += offset;
        m_layout.icon.y += offset;
        m_layout.close.y += offset;
        if (m_closable && m_closeButton)
            m_closeButton->Arrange(TranslateAlert(m_layout.close, Bounds()));
        for (LKT::usize i = 0; i < m_actions.Count(); ++i)
        {
            ActionEntry* e = EntryAt(i);
            e->button->Arrange(e->visible ? TranslateAlert(e->rect, Bounds(), offset) : Rect{});
        }
    }

    Color TextBlock::AlertTone() const noexcept
    {
        switch (GetAlertType())
        {
            case AlertType::Success:
                return Color::FromRgb(82, 196, 26);
            case AlertType::Warning:
                return ResolveThemeColor(ThemeColorRole::Warning, Color::FromRgb(250, 173, 20));
            case AlertType::Error:
                return ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(255, 77, 79));
            default:
                return Color::FromRgb(22, 119, 255);
        }
    }

    const wchar_t* TextBlock::EffectiveIcon() const noexcept
    {
        if (!m_icon.IsEmpty())
            return m_icon.CStr();
        switch (GetAlertType())
        {
            case AlertType::Success:
                return L"AlertSuccess";
            case AlertType::Warning:
                return L"AlertWarning";
            case AlertType::Error:
                return L"AlertError";
            default:
                return L"AlertInfo";
        }
    }

    void TextBlock::ResolveAppearanceState(ControlAppearanceState& state) const noexcept
    {
        Control::ResolveAppearanceState(state);
        if (!IsAlert())
            return;
        const Color tone = AlertTone();
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(255, 255, 255));
        state.cornerRadius = CornerRadius();
        // Root hover is not a button hover. Only close/actions have interactive chrome.
        state.backVisible = !m_closed;
        state.useBackBrush = BackBrush() != nullptr;
        state.backBrush = BackBrush();
        state.backColor = m_backColorExplicit ? m_backColor : MixAlert(surface, tone, 0.10f);
        state.borderVisible = !m_closed && BorderEnabled();
        state.borderColor = m_borderColorExplicit ? m_borderColor : MixAlert(surface, tone, 0.38f);
        state.borderThickness = BorderThickness();
        state.borderStyle = BorderStyle();
        state.borderPresentation = ControlBorderPresentation::Outline;
        state.visualState = m_enabled ? ControlVisualState::Normal : ControlVisualState::Disabled;
        if (!m_enabled && m_disabledBackExplicit)
        {
            state.useBackBrush = false;
            state.backColor = m_disabledBackColor;
        }
    }

    bool TextBlock::ProvidesOpaqueCoverage(Rect& coverage) const noexcept
    {
        return !m_closing && !m_closed && Control::ProvidesOpaqueCoverage(coverage);
    }

    void TextBlock::Render(RenderContext& context)
    {
        if (m_closed)
            return;
        const float fade = FadeFactor();
        if (fade <= 0.001f)
            return;
        if (m_closing)
            context.PushOpacity(Bounds(), fade);
        Control::Render(context);
        if (m_closing)
            context.PopOpacity();
    }

    void TextBlock::OnRender(RenderContext& context)
    {
        if (m_mode == TextBlockMode::Divider)
        {
            RenderDivider(context);
            return;
        }
        if (m_mode == TextBlockMode::Text)
        {
            RenderParagraph(context);
            return;
        }
        // Clipping is local to content; the shared Control pipeline draws border afterwards.
        context.PushClip(Bounds());
        Color foreground = EffectiveForeground();
        if (!m_enabled)
            foreground.a *= 0.55f;
        if (ShowIcon())
        {
            Color tone = AlertTone();
            if (!m_enabled)
                tone.a *= 0.55f;
            Icon::DrawNamed(context, EffectiveIcon(), TranslateAlert(m_layout.icon, Bounds()), tone);
        }
        if (!m_text.IsEmpty())
            context.DrawTextEx(m_text, TranslateAlert(m_layout.title, Bounds()), m_fontSize, foreground, true);
        if (!m_description.IsEmpty())
            context.DrawTextEx(
                m_description, TranslateAlert(m_layout.description, Bounds()), m_descriptionFontSize, foreground, true);
        for (LKT::usize i = 0; i < m_actions.Count(); ++i)
        {
            ActionEntry* e = EntryAt(i);
            if (e->visible)
                e->button->Render(context);
        }
        if (m_closable && m_closeButton)
            m_closeButton->Render(context);
        context.PopClip();
    }
}
