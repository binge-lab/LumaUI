#include "PopupMenuView.h"
#include "MenuText.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>

namespace LUI
{
    namespace
    {
        Rect FitInside(Rect rect, const Rect& viewport) noexcept
        {
            rect.width = LKT::Min(LKT::Max(0.0f, rect.width), viewport.width);
            rect.height = LKT::Min(LKT::Max(0.0f, rect.height), viewport.height);
            rect.x = LKT::Clamp(rect.x, viewport.x, viewport.x + viewport.width - rect.width);
            rect.y = LKT::Clamp(rect.y, viewport.y, viewport.y + viewport.height - rect.height);
            return rect;
        }

        bool Fits(float start, float length, float minimum, float maximum) noexcept
        {
            return start >= minimum && start + length <= maximum;
        }
    }

    PopupMenuView::PopupMenuView()
    {
        SetFocusable(true);
        SetClipToBounds(true);
        // No common back, border or rounded mask over the union of menu columns.
        for (int i = 0; i < MaxDepth; ++i)
        {
            m_hovered[i] = -1;
            m_parentIndex[i] = -1;
        }
    }

    PopupMenuView::~PopupMenuView()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void PopupMenuView::AttachToWindow(Window* window)
    {
        if (OwningWindow() && OwningWindow() != window)
            OwningWindow()->UnregisterAnimationClient(this);
        Control::AttachToWindow(window);
        if (window && (m_root.SubMenuOpenDelay() || m_root.SubMenuCloseDelay()))
            window->RegisterAnimationClient(this);
    }

    bool PopupMenuView::CallbacksValid() const noexcept
    {
        return !m_callbackOwner || (OwningWindow() && OwningWindow()->IsPopupOpenFor(m_callbackOwner));
    }

    void PopupMenuView::NotifyPath()
    {
        if (!m_root.PathHandler() || !CallbacksValid())
            return;
        unsigned int ids[MaxDepth]{};
        int count = 0;
        for (int level = 1; level < m_openDepth; ++level)
        {
            const PopupMenuItem* parent = m_levels[level - 1]->ItemAt(static_cast<LKT::usize>(m_parentIndex[level]));
            if (parent)
                ids[count++] = parent->id;
        }
        m_root.PathHandler()(ids, count, m_root.PathContext());
    }

    void PopupMenuView::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_hoverDue || now < m_hoverDue)
            return;
        const int level = m_pendingLevel, index = m_pendingIndex;
        m_hoverDue = 0;
        m_pendingLevel = -1;
        if (!WasRenderedInCurrentWindowPass() || !CallbacksValid())
            return;
        if (level >= 0 && level < m_openDepth && m_hovered[level] == index)
            ApplyHover(level, index);
    }

    void PopupMenuView::ApplyHover(int level, int index)
    {
        const PopupMenuItem* item = index >= 0 ? m_levels[level]->ItemAt(static_cast<LKT::usize>(index)) : nullptr;
        if (item && item->enabled && item->submenu)
            OpenSubmenu(level, index, item->submenu, false);
        else
            CloseLevelsAfter(level);
    }

    bool PopupMenuView::Initialize(const PopupMenu& source, PopupMenu::CommandHandler handler, void* context)
    {
        if (!CopyMenu(m_root, source))
            return false;
        m_handler = handler;
        m_context = context;
        m_levels[0] = &m_root;
        m_openDepth = 1;
        return true;
    }

    float PopupMenuView::MenuHeight(const PopupMenu& menu) noexcept
    {
        float height = Padding * 2.0f;
        for (LKT::usize i = 0; i < menu.ItemCount(); ++i)
        {
            const PopupMenuItem* item = menu.ItemAt(i);
            height += item && item->separator ? SeparatorHeight : RowHeight;
        }
        return height;
    }

    float PopupMenuView::RowOffset(const PopupMenu& menu, int index) noexcept
    {
        float offset = Padding;
        for (int i = 0; i < index; ++i)
        {
            const PopupMenuItem* item = menu.ItemAt(static_cast<LKT::usize>(i));
            offset += item && item->separator ? SeparatorHeight : RowHeight;
        }
        return offset;
    }

    bool PopupMenuView::CopyMenu(PopupMenu& destination, const PopupMenu& source)
    {
        if (source.HasPalette())
            destination.SetPalette(source.Palette());
        destination.SetLeadingAlignment(source.LeadingAlignment());
        destination.SetSubMenuBehavior(source.SubMenuClick(), source.SubMenuOpenDelay(), source.SubMenuCloseDelay());
        destination.SetPathChangedHandler(source.PathHandler(), source.PathContext());
        destination.SetRootKeyHandler(source.RootKey(), source.RootKeyContext());
        for (LKT::usize i = 0; i < source.ItemCount(); ++i)
        {
            const PopupMenuItem* item = source.ItemAt(i);
            if (!item)
                continue;
            if (item->separator)
            {
                if (!destination.AddSeparator())
                    return false;
                destination.SetItemPresentation(destination.ItemCount() - 1, false, false, false, item->dashed);
                continue;
            }
            const LKT::String text = MenuText::RestoreMenuText(item->text, item->accessKey);
            if (item->submenu)
            {
                PopupMenu* child = destination.AddSubMenu(item->id, text, item->icon, item->enabled);
                if (!child || !CopyMenu(*child, *item->submenu))
                    return false;
            }
            else if (!destination.AddItem(item->id, text, item->icon, item->shortcutText, item->enabled))
                return false;
            destination.SetItemPresentation(
                destination.ItemCount() - 1, item->selected, item->danger, item->groupHeading, item->dashed);
        }
        return true;
    }

    void PopupMenuView::SetPointAnchor(Point point) noexcept
    {
        m_point = point;
        m_adjacent = false;
    }

    void PopupMenuView::SetAdjacentAnchor(const Rect& anchor, PopupMenuPlacement placement, float gap) noexcept
    {
        m_anchor = anchor;
        m_placement = placement;
        m_gap = LKT::Max(0.0f, gap);
        m_adjacent = true;
    }

    void PopupMenuView::PreserveEditorFocus(UIElement* editor)
    {
        m_editOwner = editor;
        SetFocusable(editor == nullptr);
    }

    Rect PopupMenuView::FitPoint(Point anchor, Size size, const Rect& viewport) noexcept
    {
        const float right = viewport.x + viewport.width, bottom = viewport.y + viewport.height;
        // Clamp an anchor that was outside the client area (or moved outside after resize).
        anchor.x = LKT::Clamp(anchor.x, viewport.x, right);
        anchor.y = LKT::Clamp(anchor.y, viewport.y, bottom);
        const float width = LKT::Min(size.width, viewport.width);
        const float height = LKT::Min(size.height, viewport.height);
        const float x = anchor.x + width <= right ? anchor.x : anchor.x - width;
        const float y = anchor.y + height <= bottom ? anchor.y : anchor.y - height;
        // Flip first, then clamp ONLY if neither side can hold the menu. For a fitting
        // up/left menu the bottom/right edge stays exactly on the original anchor.
        return FitInside({x, y, width, height}, viewport);
    }

    Rect PopupMenuView::FitAdjacent(
        const Rect& anchor, PopupMenuPlacement placement, float gap, Size size, const Rect& viewport) noexcept
    {
        const float width = LKT::Min(size.width, viewport.width);
        const float height = LKT::Min(size.height, viewport.height);
        const float right = viewport.x + viewport.width, bottom = viewport.y + viewport.height;
        float x = anchor.x + anchor.width - width, y = anchor.y;
        if (placement == PopupMenuPlacement::Top || placement == PopupMenuPlacement::Bottom)
        {
            const float below = anchor.y + anchor.height + gap;
            const float above = anchor.y - gap - height;
            const bool preferTop = placement == PopupMenuPlacement::Top;
            y = preferTop ? above : below;
            const float alternative = preferTop ? below : above;
            if (!Fits(y, height, viewport.y, bottom))
            {
                if (Fits(alternative, height, viewport.y, bottom))
                    y = alternative;
                else
                    y = anchor.y - gap - viewport.y > bottom - below ? above : below;
            }
        }
        else
        {
            y = anchor.y + (anchor.height - height) * 0.5f;
            const float after = anchor.x + anchor.width + gap, before = anchor.x - width - gap;
            const bool preferLeft = placement == PopupMenuPlacement::Left;
            x = preferLeft ? before : after;
            const float alternative = preferLeft ? after : before;
            if (!Fits(x, width, viewport.x, right))
            {
                if (Fits(alternative, width, viewport.x, right))
                    x = alternative;
                else
                    x = anchor.x - gap - viewport.x > right - after ? before : after;
            }
        }
        return FitInside({x, y, width, height}, viewport);
    }

    bool PopupMenuView::ResolvePopupBounds(const Rect& available, Rect& bounds)
    {
        m_viewport = {available.x, available.y, LKT::Max(0.0f, available.width), LKT::Max(0.0f, available.height)};
        const Size rootSize{ColumnWidth, MenuHeight(m_root)};
        m_columns[0] = m_adjacent ? FitAdjacent(m_anchor, m_placement, m_gap, rootSize, m_viewport)
                                  : FitPoint(m_point, rootSize, m_viewport);
        if (m_adjacent && m_root.LeadingAlignment())
        {
            if (m_placement == PopupMenuPlacement::Top || m_placement == PopupMenuPlacement::Bottom)
                m_columns[0].x =
                    LKT::Clamp(m_anchor.x, m_viewport.x, m_viewport.x + m_viewport.width - m_columns[0].width);
            else
                m_columns[0].y =
                    LKT::Clamp(m_anchor.y, m_viewport.y, m_viewport.y + m_viewport.height - m_columns[0].height);
        }
        m_opensLeft[0] = m_adjacent
                             ? m_placement == PopupMenuPlacement::Left
                             : m_columns[0].x < LKT::Clamp(m_point.x, m_viewport.x, m_viewport.x + m_viewport.width);
        m_union = m_columns[0];
        for (int level = 0; level < m_openDepth; ++level)
        {
            if (level > 0)
            {
                const Rect parent = m_columns[level - 1];
                const PopupMenu* menu = m_levels[level - 1];
                const float rowY = parent.y + RowOffset(*menu, m_parentIndex[level]) - m_scroll[level - 1];
                const float width = LKT::Min(ColumnWidth, m_viewport.width);
                const float height = LKT::Min(MenuHeight(*m_levels[level]), m_viewport.height);
                const float right = m_viewport.x + m_viewport.width;
                const float after = parent.x + parent.width, before = parent.x - width;
                bool left = m_opensLeft[level - 1];
                float x = left ? before : after;
                const float other = left ? after : before;
                if (!Fits(x, width, m_viewport.x, right))
                {
                    if (Fits(other, width, m_viewport.x, right))
                    {
                        left = !left;
                        x = other;
                    }
                    else
                    {
                        left = parent.x - m_viewport.x > right - after;
                        x = left ? before : after;
                    }
                }
                m_columns[level] = FitInside({x, rowY, width, height}, m_viewport);
                m_opensLeft[level] = left;
                // A tiny host may require overlap. The deepest column is painted/hit last.
                const Rect child = m_columns[level];
                const float x1 = LKT::Min(m_union.x, child.x), y1 = LKT::Min(m_union.y, child.y);
                const float x2 = LKT::Max(m_union.x + m_union.width, child.x + child.width);
                const float y2 = LKT::Max(m_union.y + m_union.height, child.y + child.height);
                m_union = {x1, y1, x2 - x1, y2 - y1};
            }
            m_scroll[level] = LKT::Clamp(
                m_scroll[level], 0.0f, LKT::Max(0.0f, MenuHeight(*m_levels[level]) - m_columns[level].height));
            // Reflow must keep the keyboard row visible when the host shrinks.
            if (level == m_keyboardLevel && m_hovered[level] >= 0)
                EnsureVisible(level, m_hovered[level]);
        }
        bounds = m_union;
        return true;
    }

    void PopupMenuView::Relayout()
    {
        // Only state transitions request layout, never an unchanged hover. This also
        // allows Window's merged pointer refresh to settle without a message loop.
        if (OwningWindow())
            OwningWindow()->RequestLayout();
        else
        {
            Rect ignored{};
            ResolvePopupBounds(m_viewport, ignored);
        }
        InvalidateVisual();
    }

    Rect PopupMenuView::ItemsRect(int level) const noexcept
    {
        const Rect r = m_columns[level];
        const float px = LKT::Min(Padding, r.width * 0.5f), py = LKT::Min(Padding, r.height * 0.5f);
        return {r.x + px, r.y + py, LKT::Max(0.0f, r.width - px * 2.0f), LKT::Max(0.0f, r.height - py * 2.0f)};
    }

    bool PopupMenuView::ContainsPopupPoint(Point point) const noexcept
    {
        for (int i = m_openDepth - 1; i >= 0; --i)
            if (m_columns[i].Contains(point))
                return true;
        return false;
    }

    UIElement* PopupMenuView::HitTest(Point point)
    {
        return IsInputEnabled() && ContainsPopupPoint(point) ? this : nullptr;
    }

    int PopupMenuView::HitIndex(Point point, int& levelOut) const noexcept
    {
        levelOut = -1;
        for (int level = m_openDepth - 1; level >= 0; --level)
        {
            if (!m_columns[level].Contains(point))
                continue;
            levelOut = level;
            if (!ItemsRect(level).Contains(point))
                return -1;
            const PopupMenu* menu = m_levels[level];
            float y = m_columns[level].y + Padding - m_scroll[level];
            for (LKT::usize i = 0; i < menu->ItemCount(); ++i)
            {
                const PopupMenuItem* item = menu->ItemAt(i);
                const float height = item && item->separator ? SeparatorHeight : RowHeight;
                if (point.y >= y && point.y < y + height)
                    return item && !item->separator ? static_cast<int>(i) : -1;
                y += height;
            }
            return -1;
        }
        return -1;
    }

    CursorKind PopupMenuView::QueryCursor(Point point) const noexcept
    {
        int level = -1;
        const int index = HitIndex(point, level);
        const PopupMenuItem* item =
            level >= 0 && index >= 0 ? m_levels[level]->ItemAt(static_cast<LKT::usize>(index)) : nullptr;
        return item && item->enabled ? CursorKind::Hand : CursorKind::Arrow;
    }

    void PopupMenuView::EnterKeyboardMode()
    {
        m_keyboardInput = true;
        POINT screen{};
        m_haveKeyboardPointer = OwningWindow() && ::GetCursorPos(&screen);
        if (m_haveKeyboardPointer)
            m_keyboardPointer = OwningWindow()->ScreenPixelToClientDip(screen);
    }

    void PopupMenuView::OnMouseMove(MouseEventArgs& args)
    {
        // A layout pass posts a pointer re-hit at the stationary cursor. It must
        // not steal keyboard navigation back when opening/reflowing a submenu.
        if (m_keyboardInput && m_haveKeyboardPointer && args.position.x == m_keyboardPointer.x &&
            args.position.y == m_keyboardPointer.y)
            return;
        m_keyboardInput = false;
        int level = -1;
        const int index = HitIndex(args.position, level);
        if (level < 0)
            return;
        if (m_hovered[level] != index)
        {
            m_hovered[level] = index;
            InvalidateVisual();
        }
        m_keyboardLevel = level;
        const PopupMenuItem* item = index >= 0 ? m_levels[level]->ItemAt(static_cast<LKT::usize>(index)) : nullptr;
        if (m_root.SubMenuClick())
            return;
        const bool opening = item && item->enabled && item->submenu;
        const bool unchanged = opening && m_openDepth > level + 1 && m_levels[level + 1] == item->submenu;
        const unsigned int delay = opening ? m_root.SubMenuOpenDelay() : m_root.SubMenuCloseDelay();
        if (unchanged)
        {
            m_hoverDue = 0;
            return;
        }
        if (delay == 0)
        {
            m_hoverDue = 0;
            ApplyHover(level, index);
        }
        else if (!m_hoverDue || m_pendingLevel != level || m_pendingIndex != index)
        {
            m_pendingLevel = level;
            m_pendingIndex = index;
            m_hoverDue = ::GetTickCount64() + delay;
        }
    }

    void PopupMenuView::OnMouseLeave(MouseEventArgs&)
    {
        m_hoverDue = 0; /* Keep open columns while crossing gaps. */
    }

    void PopupMenuView::OnMouseDown(MouseEventArgs& args)
    {
        m_hoverDue = 0;
        int level = -1;
        const int index = HitIndex(args.position, level);
        if (level >= 0 && index >= 0)
            Activate(level, index);
        args.handled = true;
    }

    void PopupMenuView::OnMouseWheel(MouseWheelEventArgs& args)
    {
        int level = -1;
        HitIndex(args.position, level);
        if (level < 0)
            return;
        args.handled = true;
        m_keyboardInput = false;
        if (m_wheelLevel != level)
        {
            m_wheelLevel = level;
            m_wheelRemainder = 0;
        }
        const long long accumulated = static_cast<long long>(m_wheelRemainder) + args.delta;
        const long long steps = accumulated / 120;
        m_wheelRemainder = static_cast<int>(accumulated % 120);
        const float offset = LKT::Clamp(m_scroll[level] - static_cast<float>(steps) * RowHeight * 3.0f,
                                        0.0f,
                                        LKT::Max(0.0f, MenuHeight(*m_levels[level]) - m_columns[level].height));
        if (offset == m_scroll[level])
            return;
        m_scroll[level] = offset;
        m_hovered[level] = -1;
        CloseLevelsAfter(level);
        InvalidateVisual();
        InvalidateCursor();
    }

    int PopupMenuView::FirstSelectable(const PopupMenu& menu) const noexcept
    {
        for (LKT::usize i = 0; i < menu.ItemCount(); ++i)
        {
            const PopupMenuItem* item = menu.ItemAt(i);
            if (item && item->enabled && !item->separator)
                return static_cast<int>(i);
        }
        return -1;
    }

    int PopupMenuView::NextSelectable(const PopupMenu& menu, int current, int direction) const noexcept
    {
        const int count = static_cast<int>(menu.ItemCount());
        if (count <= 0)
            return -1;
        int index = current;
        if (index < 0)
            index = direction > 0 ? -1 : 0;
        for (int attempt = 0; attempt < count; ++attempt)
        {
            index += direction;
            if (index < 0)
                index = count - 1;
            if (index >= count)
                index = 0;
            const PopupMenuItem* item = menu.ItemAt(static_cast<LKT::usize>(index));
            if (item && item->enabled && !item->separator)
                return index;
        }
        return -1;
    }

    void PopupMenuView::EnsureVisible(int level, int index)
    {
        if (level < 0 || level >= m_openDepth || index < 0)
            return;
        const float start = RowOffset(*m_levels[level], index) - Padding;
        const float viewport = ItemsRect(level).height;
        if (start < m_scroll[level])
            m_scroll[level] = start;
        else if (start + RowHeight > m_scroll[level] + viewport)
            m_scroll[level] = start + RowHeight - viewport;
        m_scroll[level] =
            LKT::Clamp(m_scroll[level], 0.0f, LKT::Max(0.0f, MenuHeight(*m_levels[level]) - m_columns[level].height));
    }

    void PopupMenuView::CloseLevelsAfter(int level)
    {
        if (m_openDepth <= level + 1)
            return;
        for (int i = level + 1; i < m_openDepth; ++i)
        {
            m_levels[i] = nullptr;
            m_hovered[i] = -1;
            m_parentIndex[i] = -1;
            m_scroll[i] = 0.0f;
            m_columns[i] = {};
        }
        m_openDepth = level + 1;
        if (m_keyboardLevel >= m_openDepth)
            m_keyboardLevel = m_openDepth - 1;
        Relayout();
        NotifyPath();
    }

    void PopupMenuView::OpenSubmenu(int level, int itemIndex, const PopupMenu* submenu, bool keyboard)
    {
        if (!submenu || submenu->ItemCount() == 0 || level + 1 >= MaxDepth)
            return;
        if (m_openDepth > level + 1 && m_levels[level + 1] == submenu && m_parentIndex[level + 1] == itemIndex)
        {
            if (keyboard)
            {
                m_keyboardLevel = level + 1;
                if (m_hovered[level + 1] < 0)
                    m_hovered[level + 1] = FirstSelectable(*submenu);
                EnsureVisible(level + 1, m_hovered[level + 1]);
                InvalidateVisual();
            }
            return;
        }
        for (int i = level + 1; i < MaxDepth; ++i)
        {
            m_levels[i] = nullptr;
            m_hovered[i] = -1;
            m_parentIndex[i] = -1;
            m_scroll[i] = 0.0f;
            m_columns[i] = {};
        }
        m_levels[level + 1] = submenu;
        m_parentIndex[level + 1] = itemIndex;
        m_hovered[level + 1] = keyboard ? FirstSelectable(*submenu) : -1;
        m_openDepth = level + 2;
        if (keyboard)
            m_keyboardLevel = level + 1;
        Relayout();
        NotifyPath();
    }

    void PopupMenuView::Activate(int level, int index)
    {
        if (level < 0 || level >= m_openDepth || !CallbacksValid())
            return;
        const PopupMenuItem* item = index >= 0 ? m_levels[level]->ItemAt(static_cast<LKT::usize>(index)) : nullptr;
        if (!item || item->separator || !item->enabled)
            return;
        m_hovered[level] = index;
        m_keyboardLevel = level;
        EnsureVisible(level, index);
        if (item->submenu)
        {
            OpenSubmenu(level, index, item->submenu, true);
            return;
        }
        if (m_editOwner && (!OwningWindow() || !OwningWindow()->IsPopupOpenFor(m_editOwner)))
            return;
        const PopupMenu::CommandHandler handler = m_handler;
        void* context = m_context;
        const unsigned int command = item->id;
        if (OwningWindow())
            OwningWindow()->ClosePopup();
        if (handler)
            handler(command, context); // No member access after user code.
    }

    void PopupMenuView::OnKeyDown(KeyEventArgs& args)
    {
        m_hoverDue = 0;
        EnterKeyboardMode();
        if (args.virtualKey == VK_ESCAPE || (m_editOwner && args.virtualKey == VK_TAB))
        {
            if (OwningWindow())
                OwningWindow()->ClosePopup();
            args.handled = true;
            return;
        }
        if (m_keyboardLevel < 0 || m_keyboardLevel >= m_openDepth)
            m_keyboardLevel = LKT::Max(0, m_openDepth - 1);
        const int level = m_keyboardLevel;
        const PopupMenu* menu = m_levels[level];
        if (!menu)
            return;
        if (args.virtualKey == VK_DOWN || args.virtualKey == VK_UP || args.virtualKey == VK_HOME ||
            args.virtualKey == VK_END || args.virtualKey == VK_NEXT || args.virtualKey == VK_PRIOR)
        {
            const int direction =
                args.virtualKey == VK_UP || args.virtualKey == VK_PRIOR || args.virtualKey == VK_END ? -1 : 1;
            int index = args.virtualKey == VK_HOME || args.virtualKey == VK_END ? -1 : m_hovered[level];
            const int steps = args.virtualKey == VK_NEXT || args.virtualKey == VK_PRIOR
                                  ? LKT::Max(1, static_cast<int>(ItemsRect(level).height / RowHeight))
                                  : 1;
            for (int i = 0; i < steps; ++i)
                index = NextSelectable(*menu, index, direction);
            m_hovered[level] = index;
            EnsureVisible(level, index);
            CloseLevelsAfter(level);
            InvalidateVisual();
            args.handled = true;
            return;
        }
        if (args.virtualKey == VK_RIGHT)
        {
            const int index = m_hovered[level];
            const PopupMenuItem* item = index >= 0 ? menu->ItemAt(static_cast<LKT::usize>(index)) : nullptr;
            if (item && item->enabled && item->submenu)
            {
                OpenSubmenu(level, index, item->submenu, true);
                args.handled = true;
            }
            else if (level == 0 && m_root.RootKey() && CallbacksValid())
                m_root.RootKey()(args, m_root.RootKeyContext());
            return;
        }
        if (args.virtualKey == VK_LEFT)
        {
            if (level > 0)
            {
                m_keyboardLevel = level - 1;
                CloseLevelsAfter(level - 1);
                args.handled = true;
            }
            else if (m_root.RootKey() && CallbacksValid())
                m_root.RootKey()(args, m_root.RootKeyContext());
            return;
        }
        if (args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE)
        {
            if (m_hovered[level] >= 0)
            {
                args.handled = true;
                Activate(level, m_hovered[level]);
            }
            return;
        }
        if (!args.control && !args.alt &&
            ((args.virtualKey >= L'A' && args.virtualKey <= L'Z') ||
             (args.virtualKey >= L'0' && args.virtualKey <= L'9')))
            args.handled = ProcessAccessKey(static_cast<wchar_t>(args.virtualKey));
    }

    bool PopupMenuView::ProcessAccessKey(wchar_t key)
    {
        EnterKeyboardMode();
        if (m_keyboardLevel < 0 || m_keyboardLevel >= m_openDepth)
            return false;
        const PopupMenu* menu = m_levels[m_keyboardLevel];
        key = MenuText::NormalizeAccessKey(key);
        for (LKT::usize i = 0; i < menu->ItemCount(); ++i)
        {
            const PopupMenuItem* item = menu->ItemAt(i);
            if (item && item->enabled && !item->separator && item->accessKey &&
                MenuText::NormalizeAccessKey(item->accessKey) == key)
            {
                Activate(m_keyboardLevel, static_cast<int>(i));
                return true;
            }
        }
        return false;
    }

    Size PopupMenuView::MeasureOverride(const Size& available)
    {
        return {LKT::Min(available.width, m_union.width), LKT::Min(available.height, m_union.height)};
    }

    void PopupMenuView::OnRender(RenderContext& context)
    {
        for (int level = 0; level < m_openDepth; ++level)
        {
            const PopupMenu* menu = m_levels[level];
            const Rect column = m_columns[level];
            if (!menu || column.width <= 0.0f || column.height <= 0.0f)
                continue;
            const ThemePalette& palette = menu->Palette();
            const Color surface = menu->HasPalette()
                                      ? palette.surface
                                      : ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
            const Color hover = menu->HasPalette()
                                    ? palette.surfaceHover
                                    : ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(51, 65, 85));
            const Color text = menu->HasPalette() ? palette.text : EffectiveForeground();
            const Color muted = menu->HasPalette()
                                    ? palette.mutedText
                                    : ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(100, 116, 139));
            const Color accent = menu->HasPalette()
                                     ? palette.accent
                                     : ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
            const Color border = menu->HasPalette()
                                     ? palette.border
                                     : ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(51, 65, 85));
            const Color danger = menu->HasPalette()
                                     ? palette.danger
                                     : ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(239, 68, 68));
            const Color selection =
                menu->HasPalette() ? palette.selection
                                   : ResolveThemeColor(ThemeColorRole::Selection, Color::FromArgb(80, 124, 58, 237));
            context.PushClip(column);
            context.FillRoundedRectangle(column, 7.0f, surface);
            // Inset the centered stroke so the outer menu edge really fits the viewport.
            if (column.width >= 1.0f && column.height >= 1.0f)
                context.DrawRoundedRectangle(
                    {column.x + 0.5f, column.y + 0.5f, column.width - 1.0f, column.height - 1.0f}, 6.5f, border, 1.0f);
            const Rect items = ItemsRect(level);
            context.PushClip(items);
            float y = column.y + Padding - m_scroll[level];
            for (LKT::usize i = 0; i < menu->ItemCount(); ++i)
            {
                const PopupMenuItem* item = menu->ItemAt(i);
                if (!item)
                    continue;
                const float height = item->separator ? SeparatorHeight : RowHeight;
                if (y >= items.y + items.height)
                    break;
                if (y + height <= items.y)
                {
                    y += height;
                    continue;
                }
                if (item->separator)
                {
                    if (column.width > 20.0f)
                        context.DrawLine({column.x + 10.0f, y + 4.0f},
                                         {column.x + column.width - 10.0f, y + 4.0f},
                                         border,
                                         1.0f,
                                         item->dashed ? StrokeStyle::Dash : StrokeStyle::Solid);
                    y += height;
                    continue;
                }
                const Rect row{items.x, y, items.width, RowHeight};
                const bool hot = static_cast<int>(i) == m_hovered[level];
                if (item->selected)
                    context.FillRoundedRectangle(row, 5.0f, selection);
                if (hot && item->enabled)
                    context.FillRoundedRectangle(row, 5.0f, hover);
                const Color itemText =
                    !item->enabled ? muted : (item->danger ? danger : (item->selected ? accent : text));
                if (!item->icon.IsEmpty())
                    Icon::DrawNamed(context,
                                    item->icon.CStr(),
                                    {row.x + 8.0f, y + 8.0f, 16.0f, 16.0f},
                                    item->enabled ? (item->danger ? danger : (hot || item->selected ? accent : text))
                                                  : muted);
                const float iconSpace = item->groupHeading ? 10.0f : 28.0f;
                const float rightSpace = (item->submenu ? 26.0f : 6.0f) + (item->shortcutText.IsEmpty() ? 0.0f : 82.0f);
                const Rect label{row.x + iconSpace, y, LKT::Max(0.0f, row.width - iconSpace - rightSpace), RowHeight};
                if (label.width > 0.0f)
                    MenuText::DrawAccessText(context,
                                             item->text,
                                             item->accessKey,
                                             label,
                                             item->groupHeading ? 12.0f : 14.0f,
                                             itemText,
                                             DWRITE_TEXT_ALIGNMENT_LEADING);
                if (!item->shortcutText.IsEmpty() && row.width > 110.0f)
                    context.DrawText(item->shortcutText,
                                     {row.x + row.width - rightSpace, y, 80.0f, RowHeight},
                                     12.0f,
                                     muted,
                                     DWRITE_TEXT_ALIGNMENT_TRAILING,
                                     DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                if (item->submenu)
                {
                    const bool left = m_openDepth > level + 1 && m_parentIndex[level + 1] == static_cast<int>(i)
                                          ? m_opensLeft[level + 1]
                                          : m_opensLeft[level];
                    Icon::DrawNamed(context,
                                    left ? L"Left" : L"Right",
                                    {row.x + row.width - 25.0f, y + 9.0f, 14.0f, 14.0f},
                                    item->enabled ? (hot ? accent : muted) : muted);
                }
                y += height;
            }
            context.PopClip();
            // Small non-interactive overflow hints in the existing padding strip.
            if (column.width >= 12.0f && column.height >= 8.0f)
            {
                if (m_scroll[level] > 0.0f)
                    Icon::DrawNamed(
                        context, L"Up", {column.x + column.width * 0.5f - 4.0f, column.y, 8.0f, 4.0f}, muted);
                if (m_scroll[level] < MenuHeight(*menu) - column.height)
                    Icon::DrawNamed(
                        context,
                        L"Down",
                        {column.x + column.width * 0.5f - 4.0f, column.y + column.height - 4.0f, 8.0f, 4.0f},
                        muted);
            }
            context.PopClip();
        }
    }
}
