#include <LumaUI/UI/MenuBar.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include "MenuText.h"

namespace LUI
{
    using namespace MenuText;

    MenuBar::MenuBar()
    {
        SetFocusable(true);
        // Colors are intentionally not assigned here. MenuBar resolves its normal,
        // hover, text and disabled colors from the owning Window theme.
        SetPadding(Thickness(4.0f, 2.0f, 4.0f, 2.0f));
    }

    void MenuBar::AddItem(unsigned int id, const LKT::String& text, bool enabled)
    {
        AddItem(id, text, LKT::String(), enabled);
    }

    void MenuBar::AddItem(unsigned int id, const LKT::String& text, const LKT::String& icon, bool enabled)
    {
        if (!CheckAccess())
            return;
        MenuBarItem* stored = new MenuBarItem();
        stored->id = id;
        stored->accessKey = ParseMenuText(text, stored->text);
        stored->icon = icon;
        stored->enabled = enabled;
        if (!m_items.Add(stored))
            delete stored;
        InvalidateVisual();
    }

    MenuBar::~MenuBar()
    {
        ClearItems();
    }

    const MenuBarItem* MenuBar::ItemAt(LKT::usize index) const noexcept
    {
        return index < m_items.Count() ? static_cast<const MenuBarItem*>(m_items.At(index)) : nullptr;
    }

    void MenuBar::ClearItems()
    {
        if (!CheckAccess() && OwningWindow())
            return;
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
            delete static_cast<MenuBarItem*>(m_items.At(i));
        m_items.Clear();
        m_hovered = -1;
        m_active = -1;
        InvalidateVisual();
    }

    Rect MenuBar::ItemBounds(unsigned int id) const noexcept
    {
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const MenuBarItem* item = ItemAt(i);
            if (item && item->id == id)
            {
                return {Bounds().x + m_padding.left + static_cast<float>(i) * m_itemWidth,
                        Bounds().y,
                        m_itemWidth,
                        Bounds().height};
            }
        }
        return {};
    }

    int MenuBar::HitItem(Point point) const noexcept
    {
        if (!Bounds().Contains(point))
            return -1;
        const int index = static_cast<int>((point.x - Bounds().x - m_padding.left) / m_itemWidth);
        return index >= 0 && index < static_cast<int>(m_items.Count()) ? index : -1;
    }

    void MenuBar::OnMouseMove(MouseEventArgs& args)
    {
        const int hit = HitItem(args.position);
        if (hit != m_hovered)
        {
            m_hovered = hit;
            InvalidateVisual();
        }

        // While this MenuBar owns an open popup, moving horizontally to another
        // enabled top-level item switches the popup immediately. Window routes
        // pointer movement back to the popup owner even while the popup layer is
        // active, so the active/focus visual follows the cursor without a click.
        Window* window = OwningWindow();
        if (hit >= 0 && hit != m_active && window && window->IsPopupOpenFor(this))
        {
            const MenuBarItem* item = ItemAt(static_cast<LKT::usize>(hit));
            if (item && item->enabled && m_click)
            {
                m_click(*this, item->id, m_clickContext);
                window = OwningWindow();
                m_active = window && window->IsPopupOpenFor(this) ? hit : -1;
                InvalidateVisual();
            }
        }
    }

    void MenuBar::OnMouseLeave(MouseEventArgs&)
    {
        if (m_hovered != -1)
        {
            m_hovered = -1;
            InvalidateVisual();
        }
    }

    void MenuBar::OnMouseDown(MouseEventArgs& args)
    {
        const int index = HitItem(args.position);
        const MenuBarItem* item = index >= 0 ? ItemAt(static_cast<LKT::usize>(index)) : nullptr;
        if (item && item->enabled && m_click)
        {
            m_click(*this, item->id, m_clickContext);
            Window* window = OwningWindow();
            m_active = window && window->IsPopupOpenFor(this) ? index : -1;
            InvalidateVisual();
        }
        args.handled = item != nullptr;
    }

    bool MenuBar::ProcessAccessKey(wchar_t key)
    {
        if (!WasRenderedInCurrentWindowPass())
            return false;
        if (key == 0)
        {
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
            {
                const MenuBarItem* item = ItemAt(i);
                if (item && item->enabled)
                {
                    m_hovered = static_cast<int>(i);
                    Focus();
                    InvalidateVisual();
                    return true;
                }
            }
            return false;
        }
        key = NormalizeAccessKey(key);
        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            const MenuBarItem* item = ItemAt(i);
            if (!item || !item->enabled || item->accessKey == 0 || NormalizeAccessKey(item->accessKey) != key)
                continue;
            Focus();
            m_hovered = static_cast<int>(i);
            if (m_click)
                m_click(*this, item->id, m_clickContext);
            Window* window = OwningWindow();
            m_active = window && window->IsPopupOpenFor(this) ? static_cast<int>(i) : -1;
            InvalidateVisual();
            return true;
        }
        return false;
    }

    void MenuBar::OnKeyDown(KeyEventArgs& args)
    {
        if (m_items.IsEmpty())
            return;
        if (args.virtualKey == VK_LEFT || args.virtualKey == VK_RIGHT)
        {
            const int direction = args.virtualKey == VK_RIGHT ? 1 : -1;
            int index = m_hovered >= 0 ? m_hovered : 0;
            const int count = static_cast<int>(m_items.Count());
            for (int attempt = 0; attempt < count; ++attempt)
            {
                index += direction;
                if (index < 0)
                    index = count - 1;
                if (index >= count)
                    index = 0;
                const MenuBarItem* item = ItemAt(static_cast<LKT::usize>(index));
                if (item && item->enabled)
                {
                    m_hovered = index;
                    break;
                }
            }
            InvalidateVisual();
            args.handled = true;
            return;
        }
        if (args.virtualKey == VK_DOWN || args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE)
        {
            int index = m_hovered;
            if (index < 0)
            {
                for (LKT::usize i = 0; i < m_items.Count(); ++i)
                {
                    const MenuBarItem* item = ItemAt(i);
                    if (item && item->enabled)
                    {
                        index = static_cast<int>(i);
                        break;
                    }
                }
            }
            const MenuBarItem* item = index >= 0 ? ItemAt(static_cast<LKT::usize>(index)) : nullptr;
            if (item && item->enabled && m_click)
            {
                m_hovered = index;
                m_click(*this, item->id, m_clickContext);
                Window* window = OwningWindow();
                m_active = window && window->IsPopupOpenFor(this) ? index : -1;
                InvalidateVisual();
                args.handled = true;
            }
        }
    }

    void MenuBar::OnOwnedPopupClosed()
    {
        if (m_active != -1)
        {
            m_active = -1;
            InvalidateVisual();
        }
    }

    Size MenuBar::MeasureOverride(const Size& availableSize)
    {
        const float width = LKT::Min(
            availableSize.width, m_padding.left + m_padding.right + m_itemWidth * static_cast<float>(m_items.Count()));
        return {width, LKT::Min(availableSize.height, 36.0f)};
    }

    void MenuBar::OnRender(RenderContext& context)
    {
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(17, 24, 39));
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color text = EffectiveForeground();
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));

        // MenuBar has a theme Surface by default. An explicit Back is painted by the
        // common Control stage before OnRender, so only supply the semantic default here.
        if (!BackBrush())
            context.FillRectangle(Bounds(), surface);

        for (LKT::usize i = 0; i < m_items.Count(); ++i)
        {
            Rect item{Bounds().x + m_padding.left + static_cast<float>(i) * m_itemWidth,
                      Bounds().y,
                      m_itemWidth,
                      Bounds().height};
            const MenuBarItem* menuItem = ItemAt(i);
            if (!menuItem)
                continue;
            if ((static_cast<int>(i) == m_hovered || static_cast<int>(i) == m_active) && menuItem->enabled)
                context.FillRoundedRectangle(
                    {item.x + 2.0f, item.y + 3.0f, item.width - 4.0f, item.height - 6.0f}, 5.0f, hover);
            if (!menuItem->icon.IsEmpty())
            {
                Rect iconRect{item.x + 8.0f, item.y + (item.height - 16.0f) * 0.5f, 16.0f, 16.0f};
                Icon::DrawNamed(context, menuItem->icon.CStr(), iconRect, menuItem->enabled ? text : muted);
                Rect textRect{item.x + 27.0f, item.y, item.width - 31.0f, item.height};
                DrawAccessText(context,
                               menuItem->text,
                               menuItem->accessKey,
                               textRect,
                               14.0f,
                               menuItem->enabled ? text : muted,
                               DWRITE_TEXT_ALIGNMENT_CENTER);
            }
            else
            {
                DrawAccessText(context,
                               menuItem->text,
                               menuItem->accessKey,
                               item,
                               14.0f,
                               menuItem->enabled ? text : muted,
                               DWRITE_TEXT_ALIGNMENT_CENTER);
            }
        }
    }

    CursorKind MenuBar::QueryCursor(Point point) const noexcept
    {
        const int index = HitItem(point);
        const MenuBarItem* item = index >= 0 ? ItemAt(static_cast<LKT::usize>(index)) : nullptr;
        return item && item->enabled ? CursorKind::Hand : CursorKind::Arrow;
    }

}
