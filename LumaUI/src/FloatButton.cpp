#include <LumaUI/UI/FloatButton.h>
#include <LumaUI/UI/Panel.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <wchar.h>

namespace LUI
{
    namespace
    {
        struct FloatButtonFlyoutEntry
        {
            LUI::FloatButtonFlyout* owner = nullptr;
            Button* button = nullptr;
            unsigned int commandId = 0;
            Point targetCenter{};
        };

        static FloatButtonMenuPlacement ParseFloatDirection(const LKT::String& value, FloatButtonMenuPlacement fallback)
        {
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"Right"))
                return FloatButtonMenuPlacement::Right;
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"Bottom") ||
                LKT::StringUtil::EqualsIgnoreCase(value, L"Down"))
                return FloatButtonMenuPlacement::Bottom;
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"Left"))
                return FloatButtonMenuPlacement::Left;
            if (LKT::StringUtil::EqualsIgnoreCase(value, L"Top") || LKT::StringUtil::EqualsIgnoreCase(value, L"Up"))
                return FloatButtonMenuPlacement::Top;
            return fallback;
        }

        static Point DirectionVector(FloatButtonMenuPlacement direction) noexcept
        {
            switch (direction)
            {
                case FloatButtonMenuPlacement::Right:
                    return {1.0f, 0.0f};
                case FloatButtonMenuPlacement::Bottom:
                    return {0.0f, 1.0f};
                case FloatButtonMenuPlacement::Left:
                    return {-1.0f, 0.0f};
                default:
                    return {0.0f, -1.0f};
            }
        }
    }

    // Windowless floating-action popup. The popup contains a close button at the
    // original FloatButton center plus one or more real Button children that animate
    // outward. Directional layout supports independent Top/Right/Bottom/Left branches;
    // repeated items in the same branch continue outward like a small command palette.
    class FloatButtonFlyout final : public Panel
    {
    public:
        FloatButtonFlyout(FloatButton* owner,
                          const Rect& anchor,
                          FloatButtonFloatingLayout layout,
                          FloatButtonMenuPlacement linearDirection,
                          float itemSize,
                          float gap)
            : m_owner(owner), m_anchor(anchor), m_layout(layout), m_linearDirection(linearDirection),
              m_itemSize(itemSize), m_gap(gap)
        {
            SetClipToBounds(false);
            SetFocusable(false);
        }

        ~FloatButtonFlyout() override
        {
            if (OwningWindow())
                OwningWindow()->UnregisterAnimationClient(this);
            for (LKT::usize i = 0; i < m_entries.Count(); ++i)
                delete static_cast<FloatButtonFlyoutEntry*>(m_entries.At(i));
            m_entries.Clear();
        }

        bool AddAction(const FloatButtonFloatingItem& item)
        {
            Button* button = new Button();
            FloatButtonFlyoutEntry* entry = new FloatButtonFlyoutEntry();
            if (!button || !entry)
            {
                delete button;
                delete entry;
                return false;
            }

            button->SetWidth(m_itemSize);
            button->SetHeight(m_itemSize);
            button->SetShape(ButtonShape::Circle);
            button->SetButtonSize(ButtonSize::Large);
            button->SetIcon(item.icon);
            button->SetText(L"");
            button->SetToolTip(item.toolTip);
            button->SetEnabled(item.enabled);
            button->SetType(ButtonType::Default);
            button->SetVariant(ButtonVariant::Outlined);
            button->SetClickHandler(&FloatButtonFlyout::OnActionClick, entry);
            button->SetOpacity(0.0f);

            entry->owner = this;
            entry->button = button;
            entry->commandId = item.id;
            if (!m_entries.Add(entry))
            {
                delete entry;
                delete button;
                return false;
            }
            if (!AddChild(button))
            {
                m_entries.RemoveAt(m_entries.Count() - 1);
                delete entry;
                return false;
            }
            return true;
        }

        bool AddCloseButton()
        {
            Button* button = new Button();
            FloatButtonFlyoutEntry* entry = new FloatButtonFlyoutEntry();
            if (!button || !entry)
            {
                delete button;
                delete entry;
                return false;
            }
            const float size = LKT::Max(32.0f, LKT::Min(m_anchor.width, m_anchor.height));
            button->SetWidth(size);
            button->SetHeight(size);
            button->SetShape(ButtonShape::Circle);
            button->SetButtonSize(ButtonSize::Large);
            button->SetIcon(L"Close");
            button->SetText(L"");
            button->SetToolTip(L"Close");
            button->SetType(ButtonType::Default);
            button->SetVariant(ButtonVariant::Outlined);
            button->SetClickHandler(&FloatButtonFlyout::OnActionClick, entry);

            entry->owner = this;
            entry->button = button;
            entry->commandId = 0;
            if (!m_entries.Add(entry))
            {
                delete entry;
                delete button;
                return false;
            }
            if (!AddChild(button))
            {
                m_entries.RemoveAt(m_entries.Count() - 1);
                delete entry;
                return false;
            }
            m_closeEntry = entry;
            return true;
        }

        Rect PreparePopupBounds(Window& window)
        {
            const Point center{m_anchor.x + m_anchor.width * 0.5f, m_anchor.y + m_anchor.height * 0.5f};
            RECT client{};
            ::GetClientRect(window.Handle(), &client);
            const float clientWidth = window.PixelsToDipValue(static_cast<float>(client.right - client.left));
            const float clientHeight = window.PixelsToDipValue(static_cast<float>(client.bottom - client.top));
            const float topLimit = window.CaptionHeight();
            const float radius = m_itemSize * 0.5f;
            const float step = m_itemSize + m_gap;
            int topCount = 0, rightCount = 0, bottomCount = 0, leftCount = 0;

            for (LKT::usize i = 0; i < m_entries.Count(); ++i)
            {
                FloatButtonFlyoutEntry* entry = static_cast<FloatButtonFlyoutEntry*>(m_entries.At(i));
                if (!entry || entry == m_closeEntry)
                    continue;
                FloatButtonMenuPlacement direction = m_linearDirection;
                if (m_layout == FloatButtonFloatingLayout::Directional && m_owner)
                {
                    const FloatButtonFloatingItem* source = m_owner->FloatingItemAt(i);
                    if (source)
                        direction = source->direction;
                }
                int ordinal = 1;
                switch (direction)
                {
                    case FloatButtonMenuPlacement::Right:
                        ordinal = ++rightCount;
                        break;
                    case FloatButtonMenuPlacement::Bottom:
                        ordinal = ++bottomCount;
                        break;
                    case FloatButtonMenuPlacement::Left:
                        ordinal = ++leftCount;
                        break;
                    default:
                        ordinal = ++topCount;
                        break;
                }
                const Point vector = DirectionVector(direction);
                Point target{center.x + vector.x * step * static_cast<float>(ordinal),
                             center.y + vector.y * step * static_cast<float>(ordinal)};
                // Keep every floating command fully inside the client area while leaving
                // the requested branch semantics intact for ordinary layouts.
                target.x = LKT::Max(radius + 2.0f, LKT::Min(clientWidth - radius - 2.0f, target.x));
                target.y = LKT::Max(topLimit + radius + 2.0f, LKT::Min(clientHeight - radius - 2.0f, target.y));
                entry->targetCenter = target;
            }
            if (m_closeEntry)
                m_closeEntry->targetCenter = center;

            float minX = center.x - LKT::Max(radius, m_anchor.width * 0.5f);
            float maxX = center.x + LKT::Max(radius, m_anchor.width * 0.5f);
            float minY = center.y - LKT::Max(radius, m_anchor.height * 0.5f);
            float maxY = center.y + LKT::Max(radius, m_anchor.height * 0.5f);
            for (LKT::usize i = 0; i < m_entries.Count(); ++i)
            {
                FloatButtonFlyoutEntry* entry = static_cast<FloatButtonFlyoutEntry*>(m_entries.At(i));
                if (!entry || entry == m_closeEntry)
                    continue;
                minX = LKT::Min(minX, entry->targetCenter.x - radius);
                maxX = LKT::Max(maxX, entry->targetCenter.x + radius);
                minY = LKT::Min(minY, entry->targetCenter.y - radius);
                maxY = LKT::Max(maxY, entry->targetCenter.y + radius);
            }
            const float shadowMargin = 12.0f;
            minX = LKT::Max(0.0f, minX - shadowMargin);
            minY = LKT::Max(topLimit, minY - shadowMargin);
            maxX = LKT::Min(clientWidth, maxX + shadowMargin);
            maxY = LKT::Min(clientHeight, maxY + shadowMargin);
            m_requestedBounds = {minX, minY, LKT::Max(1.0f, maxX - minX), LKT::Max(1.0f, maxY - minY)};
            return m_requestedBounds;
        }

        void AttachToWindow(Window* window) override
        {
            Window* previous = OwningWindow();
            if (previous && previous != window)
                previous->UnregisterAnimationClient(this);
            Panel::AttachToWindow(window);
            if (window)
            {
                m_animationStart = ::GetTickCount64();
                m_progress = 0.0f;
                window->RegisterAnimationClient(this);
            }
        }

        void OnMasterAnimationTick(unsigned long long now) override
        {
            if (!OwningWindow())
                return;
            if (m_animationStart == 0)
                m_animationStart = now;
            const float elapsed = static_cast<float>(now - m_animationStart);
            m_progress = LKT::Min(1.0f, elapsed / 170.0f);
            ArrangeButtons();
            InvalidateAnimationVisual();
            if (m_progress >= 0.999f)
                OwningWindow()->UnregisterAnimationClient(this);
        }

        void OnMouseDown(MouseEventArgs& args) override
        {
            if (m_owner)
                m_owner->CloseMenu();
            args.handled = true;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override
        {
            return availableSize;
        }

        void ArrangeOverride(const Size& finalSize) override
        {
            (void)finalSize;
            ArrangeButtons();
        }

        void OnRender(RenderContext& context) override
        {
            // A compact soft shadow makes each floating action visually separate from the
            // underlying page without creating another HWND/effect surface.
            for (LKT::usize i = 0; i < m_entries.Count(); ++i)
            {
                FloatButtonFlyoutEntry* entry = static_cast<FloatButtonFlyoutEntry*>(m_entries.At(i));
                if (!entry || !entry->button)
                    continue;
                Rect b = entry->button->Bounds();
                Rect shadow{b.x + 1.0f, b.y + 4.0f, b.width, b.height};
                context.FillRoundedRectangle(
                    shadow, shadow.height * 0.5f, Color{0.0f, 0.0f, 0.0f, 0.12f * entry->button->Opacity()});
            }
            Panel::OnRender(context);
        }

    private:
        static void OnActionClick(Button&, RoutedEventArgs&, void* context)
        {
            FloatButtonFlyoutEntry* entry = static_cast<FloatButtonFlyoutEntry*>(context);
            if (!entry || !entry->owner)
                return;
            FloatButtonFlyout* flyout = entry->owner;
            FloatButton* owner = flyout->m_owner;
            if (!owner)
                return;
            if (entry->commandId != 0)
                owner->RaiseFloatingCommand(entry->commandId);
            owner->CloseMenu();
        }

        void ArrangeButtons()
        {
            const Point center{m_anchor.x + m_anchor.width * 0.5f, m_anchor.y + m_anchor.height * 0.5f};
            const float eased = 1.0f - (1.0f - m_progress) * (1.0f - m_progress) * (1.0f - m_progress);
            for (LKT::usize i = 0; i < m_entries.Count(); ++i)
            {
                FloatButtonFlyoutEntry* entry = static_cast<FloatButtonFlyoutEntry*>(m_entries.At(i));
                if (!entry || !entry->button)
                    continue;
                const bool close = entry == m_closeEntry;
                const float size = close ? LKT::Max(32.0f, LKT::Min(m_anchor.width, m_anchor.height)) : m_itemSize;
                Point current = close ? center
                                      : Point{center.x + (entry->targetCenter.x - center.x) * eased,
                                              center.y + (entry->targetCenter.y - center.y) * eased};
                entry->button->SetOpacity(close ? 1.0f : eased);
                entry->button->Arrange({current.x - size * 0.5f, current.y - size * 0.5f, size, size});
            }
        }

        FloatButton* m_owner = nullptr;
        Rect m_anchor{};
        Rect m_requestedBounds{};
        FloatButtonFloatingLayout m_layout = FloatButtonFloatingLayout::Linear;
        FloatButtonMenuPlacement m_linearDirection = FloatButtonMenuPlacement::Top;
        float m_itemSize = 48.0f;
        float m_gap = 14.0f;
        LKT::PointerArray m_entries;
        FloatButtonFlyoutEntry* m_closeEntry = nullptr;
        unsigned long long m_animationStart = 0;
        float m_progress = 0.0f;
    };

    FloatButton::FloatButton()
    {
        SetIcon(L"Plus");
        SetText(L"");
        SetType(ButtonType::Primary);
        SetShape(ButtonShape::Circle);
        SetButtonSize(ButtonSize::Large);
        SetWidth(48.0f);
        SetHeight(48.0f);
        SetToolTip(L"Floating action");
        SetFocusBorderThickness(2.0f);
    }

    FloatButton::~FloatButton()
    {
        ClearFloatingMenu();
    }

    bool FloatButton::AddFloatingMenuItem(unsigned int id,
                                          const LKT::String& icon,
                                          const LKT::String& toolTip,
                                          FloatButtonMenuPlacement direction,
                                          bool enabled)
    {
        if (!CheckAccess())
            return false;
        FloatButtonFloatingItem* item = new FloatButtonFloatingItem();
        if (!item)
            return false;
        item->id = id;
        item->icon = icon;
        item->toolTip = toolTip;
        item->direction = direction;
        item->enabled = enabled;
        if (!m_floatingItems.Add(item))
        {
            delete item;
            return false;
        }
        return true;
    }

    void FloatButton::ClearFloatingMenu()
    {
        if (!CheckAccess())
            return;
        for (LKT::usize i = 0; i < m_floatingItems.Count(); ++i)
            delete static_cast<FloatButtonFloatingItem*>(m_floatingItems.At(i));
        m_floatingItems.Clear();
    }

    const FloatButtonFloatingItem* FloatButton::FloatingItemAt(LKT::usize index) const noexcept
    {
        return static_cast<const FloatButtonFloatingItem*>(m_floatingItems.At(index));
    }

    void FloatButton::SetFloatingMenuItems(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        ClearFloatingMenu();
        const LKT::StringArray items = LKT::StringUtil::Split(value, L'|');
        unsigned int id = 1;
        for (LKT::usize i = 0; i < items.Count(); ++i)
        {
            const LKT::String token = LKT::StringUtil::Trim(items[i]);
            if (token.IsEmpty())
                continue;
            const LKT::StringArray fields = LKT::StringUtil::Split(token, L',');
            if (fields.IsEmpty())
                continue;
            const LKT::String icon = LKT::StringUtil::Trim(fields[0]);
            LKT::String tip = icon;
            FloatButtonMenuPlacement direction = m_menuPlacement;
            if (fields.Count() > 1)
                tip = LKT::StringUtil::Trim(fields[1]);
            if (fields.Count() > 2)
                direction = ParseFloatDirection(LKT::StringUtil::Trim(fields[2]), direction);
            AddFloatingMenuItem(id++, icon, tip, direction, true);
        }
    }

    void FloatButton::SetMenuItems(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_menu.Clear();
        const LKT::StringArray parts = LKT::StringUtil::Split(value, L'|');
        unsigned int id = 1;
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            const LKT::String item = LKT::StringUtil::Trim(parts[i]);
            if (item.IsEmpty())
                continue;
            if (item == L"-" || item == L"---")
                m_menu.AddSeparator();
            else
                m_menu.AddItem(id++, item, true);
        }
    }

    PopupMenuPlacement FloatButton::EffectivePopupPlacement() const noexcept
    {
        switch (m_menuPlacement)
        {
            case FloatButtonMenuPlacement::Right:
                return PopupMenuPlacement::Right;
            case FloatButtonMenuPlacement::Bottom:
                return PopupMenuPlacement::Bottom;
            case FloatButtonMenuPlacement::Left:
                return PopupMenuPlacement::Left;
            default:
                return PopupMenuPlacement::Top;
        }
    }

    bool FloatButton::IsMenuOpen() const noexcept
    {
        Window* window = OwningWindow();
        return window && window->IsPopupOpenFor(this);
    }

    bool FloatButton::OpenFloatingMenu()
    {
        Window* window = OwningWindow();
        if (!window || m_floatingItems.IsEmpty())
            return false;
        FloatButtonFlyout* flyout =
            new FloatButtonFlyout(this, Bounds(), m_floatingLayout, m_menuPlacement, m_floatingItemSize, m_floatingGap);
        if (!flyout)
            return false;
        for (LKT::usize i = 0; i < m_floatingItems.Count(); ++i)
        {
            const FloatButtonFloatingItem* item = FloatingItemAt(i);
            if (item && !flyout->AddAction(*item))
            {
                delete flyout;
                return false;
            }
        }
        if (!flyout->AddCloseButton())
        {
            delete flyout;
            return false;
        }
        const Rect popupBounds = flyout->PreparePopupBounds(*window);
        const bool opened = window->ShowPopup(flyout, popupBounds, this);
        if (opened && m_openChange)
            m_openChange(*this, true, m_openChangeContext);
        if (opened)
            InvalidateVisual();
        return opened;
    }

    bool FloatButton::OpenMenu()
    {
        if (!CheckAccess())
            return false;
        Window* window = OwningWindow();
        if (!window)
            return false;
        if (window->IsPopupOpenFor(this))
            return true;
        if (m_menuPresentation == FloatButtonMenuPresentation::Floating)
            return OpenFloatingMenu();
        if (m_menu.ItemCount() == 0)
            return false;
        const bool opened = m_menu.ShowAdjacent(
            *window, Bounds(), EffectivePopupPlacement(), &FloatButton::OnPopupCommand, this, this, 8.0f);
        if (opened && m_openChange)
            m_openChange(*this, true, m_openChangeContext);
        if (opened)
            InvalidateVisual();
        return opened;
    }

    void FloatButton::CloseMenu()
    {
        if (!CheckAccess())
            return;
        Window* window = OwningWindow();
        if (window && window->IsPopupOpenFor(this))
            window->ClosePopup();
    }

    void FloatButton::RaiseFloatingCommand(unsigned int commandId)
    {
        if (m_menuCommand)
            m_menuCommand(*this, commandId, m_menuCommandContext);
        InvalidateVisual();
    }

    void FloatButton::OnPopupCommand(unsigned int commandId, void* context)
    {
        FloatButton* self = static_cast<FloatButton*>(context);
        if (!self)
            return;
        if (self->m_menuCommand)
            self->m_menuCommand(*self, commandId, self->m_menuCommandContext);
        self->InvalidateVisual();
    }

    void FloatButton::OnOwnedPopupClosed()
    {
        if (m_openChange)
            m_openChange(*this, false, m_openChangeContext);
        InvalidateVisual();
    }

    void FloatButton::OnClick()
    {
        const bool hasMenu = m_menuPresentation == FloatButtonMenuPresentation::Floating ? !m_floatingItems.IsEmpty()
                                                                                         : m_menu.ItemCount() > 0;
        if (m_menuTrigger != FloatButtonMenuTrigger::Click || !hasMenu)
            return;
        if (IsMenuOpen())
            CloseMenu();
        else
            OpenMenu();
        InvalidateVisual();
    }

    void FloatButton::OnMouseEnter(MouseEventArgs& args)
    {
        Button::OnMouseEnter(args);
        const bool hasMenu = m_menuPresentation == FloatButtonMenuPresentation::Floating ? !m_floatingItems.IsEmpty()
                                                                                         : m_menu.ItemCount() > 0;
        if (m_menuTrigger == FloatButtonMenuTrigger::Hover && hasMenu)
            OpenMenu();
    }

    void FloatButton::OnRender(RenderContext& context)
    {
        Button::OnRender(context);

        const Rect b = Bounds();
        if (IsMenuOpen() && m_menuTrigger != FloatButtonMenuTrigger::None)
        {
            const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(22, 119, 255));
            const float r = Shape() == ButtonShape::Circle ? b.width * 0.5f : 10.0f;
            context.DrawRoundedRectangle(b, r, accent, 2.0f);
        }

        if (m_badgeCount <= 0 && !m_badgeDot)
            return;
        const float badgeSize = m_badgeDot && m_badgeCount <= 0 ? 10.0f : 19.0f;
        const Rect badge{b.x + b.width - badgeSize * 0.72f, b.y - badgeSize * 0.18f, badgeSize, badgeSize};
        const Color danger = ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(239, 68, 68));
        context.FillRoundedRectangle(badge, badgeSize * 0.5f, danger);
        if (m_badgeCount <= 0)
            return;

        wchar_t text[12]{};
        if (m_badgeCount > 99)
            wcscpy_s(text, 12, L"99+");
        else
            swprintf_s(text, 12, L"%d", m_badgeCount);
        context.DrawText(LKT::String(text),
                         badge,
                         m_badgeCount > 99 ? 8.0f : 9.5f,
                         Color::White(),
                         DWRITE_TEXT_ALIGNMENT_CENTER,
                         DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
}
