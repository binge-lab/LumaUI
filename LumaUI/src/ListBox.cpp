#include <LumaUI/UI/ListBox.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Core/Utility.h>
#include <Windows.h>

namespace LUI
{
    ListBox::ListBox()
    {
        SetCornerRadius(8.0f);
        SetClipToBounds(true);
        SetPadding(Thickness(0.0f));
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
        m_overlay.SetStates(nullptr, &m_scroll);
    }

    float ListBox::ProviderItemExtent(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(m_items.Count())) return m_itemHeight;
        if (!m_itemHeightProvider) return m_itemHeight;
        float value = m_itemHeightProvider(*const_cast<ListBox*>(this), index, m_items[static_cast<LKT::usize>(index)], m_itemHeightContext);
        return value < 12.0f ? 12.0f : value;
    }

    float ListBox::ItemExtent(int index) const noexcept
    {
        return ProviderItemExtent(index);
    }

    void ListBox::InvalidateVirtualLayout() noexcept
    {
        m_virtualLayoutDirty = true;
        m_selectionIndicatorValid = false;
    }

    void ListBox::EnsureVirtualLayoutCache() const
    {
        const bool advanced = m_itemHeightProvider != nullptr || m_groupKeyProvider != nullptr;
        const bool metadataChanged = m_cachedItemCount != m_items.Count() ||
            m_cachedBaseItemHeight != m_itemHeight ||
            m_cachedGroupHeaderHeight != m_groupHeaderHeight ||
            m_cachedHeightProvider != m_itemHeightProvider ||
            m_cachedGroupProvider != m_groupKeyProvider;
        if (!advanced)
        {
            if (m_virtualLayoutDirty || metadataChanged || !m_itemStarts.IsEmpty() || !m_rowStarts.IsEmpty())
            {
                m_itemStarts.Clear();
                m_rowStarts.Clear();
                m_groupStartFlags.Clear();
                m_groupKeys.Clear();
                m_groupFirstIndices.Clear();
                m_cachedItemCount = m_items.Count();
                m_cachedBaseItemHeight = m_itemHeight;
                m_cachedGroupHeaderHeight = m_groupHeaderHeight;
                m_cachedHeightProvider = m_itemHeightProvider;
                m_cachedGroupProvider = m_groupKeyProvider;
                m_virtualLayoutDirty = false;
                ++m_layoutGeneration;
            }
            return;
        }
        if (!m_virtualLayoutDirty && !metadataChanged && m_itemStarts.Count() == m_items.Count() + 1)
            return;

        const LKT::usize count = m_items.Count();
        m_itemStarts.Resize(count + 1);
        m_rowStarts.Resize(count);
        m_groupStartFlags.Resize(count);
        m_groupKeys.Clear();
        m_groupFirstIndices.Clear();
        float y = 0.0f;
        LKT::String previousGroup;
        for (LKT::usize i = 0; i < count; ++i)
        {
            m_itemStarts[i] = y;
            bool startsGroup = false;
            LKT::String currentGroup;
            if (m_groupKeyProvider)
            {
                GroupKeyAt(static_cast<int>(i), currentGroup);
                startsGroup = !currentGroup.IsEmpty() && (i == 0 || currentGroup != previousGroup);
                previousGroup = currentGroup;
            }
            m_groupStartFlags[i] = startsGroup ? 1.0f : 0.0f;
            if (startsGroup)
            {
                m_groupKeys.Add(currentGroup);
                m_groupFirstIndices.Add(static_cast<float>(i));
                y += m_groupHeaderHeight;
            }
            m_rowStarts[i] = y;
            y += ProviderItemExtent(static_cast<int>(i));
        }
        m_itemStarts[count] = y;
        m_cachedItemCount = count;
        m_cachedBaseItemHeight = m_itemHeight;
        m_cachedGroupHeaderHeight = m_groupHeaderHeight;
        m_cachedHeightProvider = m_itemHeightProvider;
        m_cachedGroupProvider = m_groupKeyProvider;
        m_virtualLayoutDirty = false;
        ++m_layoutGeneration;
    }

    void ListBox::GroupKeyAt(int index, LKT::String& key) const
    {
        key.Clear();
        if (!m_groupKeyProvider || index < 0 || index >= static_cast<int>(m_items.Count())) return;
        m_groupKeyProvider(*const_cast<ListBox*>(this), index, m_items[static_cast<LKT::usize>(index)], key, m_groupKeyContext);
    }

    bool ListBox::StartsGroup(int index, LKT::String* key) const
    {
        if (!m_groupKeyProvider || index < 0 || index >= static_cast<int>(m_items.Count())) return false;
        EnsureVirtualLayoutCache();
        if (key) GroupKeyAt(index, *key);
        return static_cast<LKT::usize>(index) < m_groupStartFlags.Count() && m_groupStartFlags[static_cast<LKT::usize>(index)] > 0.5f;
    }

    float ListBox::ItemTop(int index) const noexcept
    {
        if (index <= 0) return 0.0f;
        if (!m_itemHeightProvider && !m_groupKeyProvider)
            return static_cast<float>(index) * m_itemHeight;
        EnsureVirtualLayoutCache();
        if (index >= static_cast<int>(m_items.Count()))
            return m_itemStarts.IsEmpty() ? 0.0f : m_itemStarts[m_itemStarts.Count() - 1];
        return m_itemStarts[static_cast<LKT::usize>(index)];
    }

    float ListBox::RowTopInContent(int index) const noexcept
    {
        if (index < 0) return 0.0f;
        if (!m_itemHeightProvider && !m_groupKeyProvider)
            return static_cast<float>(index) * m_itemHeight;
        EnsureVirtualLayoutCache();
        return static_cast<LKT::usize>(index) < m_rowStarts.Count() ? m_rowStarts[static_cast<LKT::usize>(index)] : 0.0f;
    }

    float ListBox::TotalExtent() const noexcept
    {
        if (!m_itemHeightProvider && !m_groupKeyProvider)
            return static_cast<float>(m_items.Count()) * m_itemHeight;
        EnsureVirtualLayoutCache();
        return m_itemStarts.IsEmpty() ? 0.0f : m_itemStarts[m_itemStarts.Count() - 1];
    }

    int ListBox::IndexAtContentOffset(float offset) const noexcept
    {
        if (m_items.IsEmpty()) return -1;
        offset = LKT::Max(0.0f, offset);
        if (!m_itemHeightProvider && !m_groupKeyProvider)
        {
            int index = static_cast<int>(offset / m_itemHeight);
            return LKT::Clamp(index, 0, static_cast<int>(m_items.Count()) - 1);
        }
        EnsureVirtualLayoutCache();
        const int count = static_cast<int>(m_items.Count());
        int low = 0;
        int high = count;
        while (low + 1 < high)
        {
            const int middle = low + (high - low) / 2;
            if (m_itemStarts[static_cast<LKT::usize>(middle)] <= offset) low = middle;
            else high = middle;
        }
        return LKT::Clamp(low, 0, count - 1);
    }

    int ListBox::RealizedItemEstimate() const noexcept
    {
        if (m_items.IsEmpty()) return 0;
        const float viewport = LKT::Max(0.0f, Bounds().height - m_padding.top - m_padding.bottom);
        const int first = IndexAtContentOffset(m_scroll.Offset());
        const int last = IndexAtContentOffset(m_scroll.Offset() + viewport);
        return first < 0 || last < first ? 0 : last - first + 1;
    }

    bool ListBox::SetSelectedIndex(int index)
    {
        const int oldIndex = m_selectedIndex;
        if (!Selector::SetSelectedIndex(index)) return false;
        if (oldIndex == m_selectedIndex) return true;
        EnsureSelectionVisible();
        if (m_selectedIndex < 0 || !m_selectionVisualEnabled)
        {
            m_selectionIndicatorValid = false;
            InvalidateVisual();
            return true;
        }
        const float target = RowTopInContent(m_selectedIndex);
        if (!m_selectionIndicatorValid || oldIndex < 0 || !OwningWindow())
        {
            m_selectionIndicatorY = target;
            m_selectionIndicatorValid = true;
            m_selectionLayoutGeneration = m_layoutGeneration;
            InvalidateVisual();
            return true;
        }
        m_selectionLayoutGeneration = m_layoutGeneration;
        OwningWindow()->Animations().Begin(this, L"SelectionIndicatorY", m_selectionIndicatorY, target, 180, EasingMode::EaseOut, false);
        return true;
    }

    void ListBox::UpdateScrollMetrics()
    {
        const float viewport = LKT::Max(0.0f, Bounds().height - m_padding.top - m_padding.bottom);
        m_scroll.SetMetrics(viewport, TotalExtent());
    }

    void ListBox::EnsureSelectionVisible()
    {
        if (m_selectedIndex < 0) return;
        UpdateScrollMetrics();
        const float top = RowTopInContent(m_selectedIndex);
        const float bottom = top + ItemExtent(m_selectedIndex);
        if (top < m_scroll.Offset()) m_scroll.SetOffset(top);
        else if (bottom > m_scroll.Offset() + m_scroll.Viewport()) m_scroll.SetOffset(bottom - m_scroll.Viewport());
    }

    void ListBox::ScrollToOffset(float offset)
    {
        if (!CheckAccess()) return;
        UpdateScrollMetrics();
        if (m_scroll.SetOffset(offset)) { CheckLoadMore(); InvalidateVisual(); }
    }

    void ListBox::ScrollToIndex(int index, ListScrollAlignment alignment)
    {
        if (!CheckAccess() || index < 0 || index >= static_cast<int>(m_items.Count())) return;
        UpdateScrollMetrics();
        const float top = RowTopInContent(index);
        const float height = ItemExtent(index);
        float target = m_scroll.Offset();
        if (alignment == ListScrollAlignment::Start) target = top;
        else if (alignment == ListScrollAlignment::Center) target = top - (m_scroll.Viewport() - height) * 0.5f;
        else if (alignment == ListScrollAlignment::End) target = top - m_scroll.Viewport() + height;
        else
        {
            if (top < m_scroll.Offset()) target = top;
            else if (top + height > m_scroll.Offset() + m_scroll.Viewport()) target = top + height - m_scroll.Viewport();
            else return;
        }
        ScrollToOffset(target);
    }

    void ListBox::ScrollToGroup(const LKT::String& groupKey, ListScrollAlignment alignment)
    {
        if (!CheckAccess() || !m_groupKeyProvider) return;
        EnsureVirtualLayoutCache();
        for (LKT::usize i = 0; i < m_groupKeys.Count() && i < m_groupFirstIndices.Count(); ++i)
        {
            if (m_groupKeys[i] == groupKey)
            {
                ScrollToIndex(static_cast<int>(m_groupFirstIndices[i]), alignment);
                return;
            }
        }
    }

    void ListBox::CheckLoadMore()
    {
        if (!m_hasMoreItems || !m_loadMoreRequested || m_loadMoreLatched) return;
        UpdateScrollMetrics();
        const float remaining = LKT::Max(0.0f, m_scroll.Extent() - (m_scroll.Offset() + m_scroll.Viewport()));
        if (remaining <= m_loadMoreThreshold)
        {
            m_loadMoreLatched = true;
            m_loadMoreRequested(*this, m_loadMoreContext);
        }
    }

    void ListBox::SyncOverlay() noexcept { m_overlay.SetBounds(Bounds()); }

    void ListBox::OnPointerWithinChanged(bool value)
    {
        m_overlay.SetPointerWithin(value || m_overlay.IsDragging());
        if (!value) m_hoverIndex = -1;
        InvalidateVisual();
    }

    void ListBox::OnMouseMove(MouseEventArgs& args)
    {
        if (m_overlay.OnMouseMove(args.position)) { InvalidateVisual(); args.handled = true; return; }
        const float local = args.position.y - Bounds().y - m_padding.top + m_scroll.Offset();
        const int next = Bounds().Contains(args.position) ? IndexAtContentOffset(local) : -1;
        if (next != m_hoverIndex) { m_hoverIndex = next; InvalidateVisual(); }
        if (m_dragSortEnabled && m_pressedIndex >= 0)
        {
            const float dy = args.position.y - m_dragStart.y;
            if (m_dragIndex < 0 && (dy > 4.0f || dy < -4.0f)) m_dragIndex = m_pressedIndex;
            if (m_dragIndex >= 0)
            {
                m_dragTargetIndex = next >= 0 ? next : m_dragTargetIndex;
                InvalidateVisual();
                args.handled = true;
            }
        }
    }

    bool ListBox::ReorderItem(int oldIndex, int newIndex)
    {
        if (oldIndex < 0 || newIndex < 0 || oldIndex >= static_cast<int>(m_items.Count()) || newIndex >= static_cast<int>(m_items.Count()) || oldIndex == newIndex) return false;
        LKT::String moved = m_items[static_cast<LKT::usize>(oldIndex)];
        LKT::StringArray remaining;
        for (int i = 0; i < static_cast<int>(m_items.Count()); ++i)
            if (i != oldIndex) remaining.Add(m_items[static_cast<LKT::usize>(i)]);
        LKT::StringArray next;
        int source = 0;
        for (int pos = 0; pos < static_cast<int>(m_items.Count()); ++pos)
        {
            if (pos == newIndex) next.Add(moved);
            else next.Add(remaining[static_cast<LKT::usize>(source++)]);
        }
        m_items.Swap(next);
        InvalidateVirtualLayout();
        if (m_selectedIndex == oldIndex) m_selectedIndex = newIndex;
        else if (oldIndex < newIndex && m_selectedIndex > oldIndex && m_selectedIndex <= newIndex) --m_selectedIndex;
        else if (newIndex < oldIndex && m_selectedIndex >= newIndex && m_selectedIndex < oldIndex) ++m_selectedIndex;
        m_selectionIndicatorValid = false;
        InvalidateLayout();
        InvalidateVisual();
        if (m_reordered) m_reordered(*this, oldIndex, newIndex, m_reorderedContext);
        return true;
    }

    void ListBox::OnMouseUp(MouseEventArgs& args)
    {
        if (m_overlay.OnMouseUp())
        {
            m_pressedIndex = m_dragIndex = m_dragTargetIndex = -1;
            args.handled = true; InvalidateVisual(); return;
        }
        const float local = args.position.y - Bounds().y - m_padding.top + m_scroll.Offset();
        const int index = Bounds().Contains(args.position) ? IndexAtContentOffset(local) : -1;
        if (m_dragIndex >= 0)
        {
            if (m_dragTargetIndex >= 0) ReorderItem(m_dragIndex, m_dragTargetIndex);
        }
        else if (m_pressedIndex >= 0 && index == m_pressedIndex && index >= 0 && index < static_cast<int>(m_items.Count()))
        {
            if (m_itemInvoked) m_itemInvoked(*this, index, m_items[static_cast<LKT::usize>(index)], m_itemInvokedContext);
        }
        m_pressedIndex = m_dragIndex = m_dragTargetIndex = -1;
        args.handled = true;
        InvalidateVisual();
    }

    void ListBox::OnMouseDown(MouseEventArgs& args)
    {
        Focus();
        UpdateScrollMetrics();
        SyncOverlay();
        if (m_overlay.OnMouseDown(args.position)) { args.handled = true; InvalidateVisual(); return; }
        const float local = args.position.y - Bounds().y - m_padding.top + m_scroll.Offset();
        const int index = Bounds().Contains(args.position) ? IndexAtContentOffset(local) : -1;
        m_pressedIndex = -1;
        if (index >= 0 && index < static_cast<int>(m_items.Count()))
        {
            SetSelectedIndex(index);
            m_pressedIndex = index;
            m_dragStart = args.position;
            m_dragTargetIndex = index;
        }
        args.handled = true;
    }

    void ListBox::OnMouseWheel(MouseWheelEventArgs& args)
    {
        UpdateScrollMetrics();
        const float wheel = static_cast<float>(args.delta) / 120.0f;
        if (m_scroll.ScrollBy(-wheel * m_itemHeight * 3.0f)) { CheckLoadMore(); InvalidateVisual(); }
        args.handled = true;
    }

    void ListBox::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_UP)
        {
            SetSelectedIndex(m_selectedIndex <= 0 ? 0 : m_selectedIndex - 1); EnsureSelectionVisible(); args.handled = true;
        }
        else if (args.virtualKey == VK_DOWN)
        {
            const int last = static_cast<int>(m_items.Count()) - 1;
            if (last >= 0) { SetSelectedIndex(m_selectedIndex < 0 ? 0 : LKT::Min(last, m_selectedIndex + 1)); EnsureSelectionVisible(); }
            args.handled = true;
        }
        else if (args.virtualKey == VK_HOME && !m_items.IsEmpty()) { SetSelectedIndex(0); ScrollToIndex(0, ListScrollAlignment::Start); args.handled = true; }
        else if (args.virtualKey == VK_END && !m_items.IsEmpty()) { SetSelectedIndex(static_cast<int>(m_items.Count()) - 1); ScrollToIndex(m_selectedIndex, ListScrollAlignment::End); args.handled = true; }
    }

    Size ListBox::MeasureOverride(const Size& availableSize)
    {
        const float desiredHeight = LKT::Min(240.0f, LKT::Max(38.0f, TotalExtent() + m_padding.top + m_padding.bottom));
        return { LKT::Min(availableSize.width, 220.0f), LKT::Min(availableSize.height, desiredHeight) };
    }

    void ListBox::OnRender(RenderContext& context)
    {
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color hoverColor = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color selectionColor = ResolveThemeColor(ThemeColorRole::Selection, Color::FromArgb(118, 79, 70, 229));
        const Color accentColor = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        const Color mutedColor = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148,163,184));
        const Color borderColor = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71,85,105));
        Color markedColor = selectionColor; if (markedColor.a < 0.58f) markedColor.a = 0.58f;
        const Color textColor = EffectiveForeground();

        // Ant Listy-style group headers use an opaque, slightly accent-tinted surface.
        // Keeping alpha at 1 is important: virtualized rows continue scrolling under a
        // sticky header, and a translucent header would let their text bleed through.
        Color groupSurface{};
        const float groupMix = 0.12f;
        groupSurface.r = surface.r * (1.0f - groupMix) + accentColor.r * groupMix;
        groupSurface.g = surface.g * (1.0f - groupMix) + accentColor.g * groupMix;
        groupSurface.b = surface.b * (1.0f - groupMix) + accentColor.b * groupMix;
        groupSurface.a = 1.0f;
        Color separator = borderColor; separator.a *= 0.38f;

        UpdateScrollMetrics();
        CheckLoadMore();
        if (m_selectionIndicatorValid && m_selectionLayoutGeneration != m_layoutGeneration)
            m_selectionIndicatorValid = false;


        if (m_selectionVisualEnabled && m_selectedIndex >= 0 && !m_selectionIndicatorValid)
        {
            m_selectionIndicatorY = RowTopInContent(m_selectedIndex);
            m_selectionIndicatorValid = true;
            m_selectionLayoutGeneration = m_layoutGeneration;
        }
        if (m_selectionVisualEnabled && m_selectionIndicatorValid && m_selectedIndex >= 0)
        {
            Rect indicator{ Bounds().x + m_padding.left, Bounds().y + m_padding.top + m_selectionIndicatorY - m_scroll.Offset(),
                LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right), ItemExtent(m_selectedIndex) };
            context.FillRoundedRectangle(indicator, 5.0f, selectionColor);
        }

        const float contentTop = m_scroll.Offset();
        const float viewportHeight = LKT::Max(0.0f, Bounds().height - m_padding.top - m_padding.bottom);
        const float contentBottom = contentTop + viewportHeight;
        int first = IndexAtContentOffset(contentTop);
        if (first < 0) first = 0;

        for (int index = first; index < static_cast<int>(m_items.Count()); ++index)
        {
            const float groupTop = ItemTop(index);
            LKT::String groupKey;
            const bool groupStart = StartsGroup(index, &groupKey);
            if (groupStart)
            {
                Rect gr{ Bounds().x + m_padding.left, Bounds().y + m_padding.top + groupTop - m_scroll.Offset(),
                    LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right), m_groupHeaderHeight };
                if (gr.y + gr.height >= Bounds().y && gr.y <= Bounds().y + Bounds().height)
                {
                    context.FillRectangle(gr, groupSurface);
                    Rect gt = gr; gt.x += 16.0f; gt.width = LKT::Max(0.0f, gt.width - 28.0f);
                    context.DrawText(groupKey, gt, LKT::Max(12.0f, m_fontSize), accentColor,
                        DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                }
            }

            const float rowTop = RowTopInContent(index);
            const float rowHeight = ItemExtent(index);
            if (rowTop > contentBottom + rowHeight) break;
            if (rowTop + rowHeight < contentTop) continue;
            Rect item{ Bounds().x + m_padding.left, Bounds().y + m_padding.top + rowTop - m_scroll.Offset(),
                LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right), rowHeight };
            if (index == m_hoverIndex && (!m_selectionVisualEnabled || index != m_selectedIndex))
                context.FillRectangle(item, hoverColor);
            const LKT::String& value = m_items[static_cast<LKT::usize>(index)];
            const bool marked = m_itemMarked && m_itemMarked(*this, index, value, m_itemMarkedContext);
            if (marked)
            {
                context.FillRectangle(item, markedColor);
                context.DrawRoundedRectangle(item, 5.0f, accentColor, 1.0f);
            }
            if (m_itemRender) m_itemRender(*this, context, index, value, item, m_itemRenderContext);
            else
            {
                Rect text = item;
                if (marked)
                {
                    const float iconSize = LKT::Min(16.0f, LKT::Max(10.0f, rowHeight - 14.0f));
                    Icon::DrawNamed(context, L"Check", { item.x + 12.0f, item.y + (item.height-iconSize)*0.5f, iconSize, iconSize }, accentColor);
                    text.x += iconSize + 20.0f; text.width = LKT::Max(0.0f, text.width - iconSize - 30.0f);
                }
                else { text.x += 16.0f; text.width = LKT::Max(0.0f, text.width - 28.0f); }
                context.DrawText(value, text, m_fontSize, textColor,
                    DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
            context.DrawLine({ item.x, item.y + item.height }, { item.x + item.width, item.y + item.height }, separator, 1.0f);
        }

        // Sticky group title: only synthesize the overlay after its natural header has
        // scrolled above the viewport. The next group pushes the current sticky header
        // away, matching Ant Listy's CSS-sticky transition rather than drawing two headers.
        if (m_stickyGroupHeaders && m_groupKeyProvider && !m_items.IsEmpty())
        {
            EnsureVirtualLayoutCache();
            const int current = IndexAtContentOffset(contentTop);
            if (current >= 0 && !m_groupFirstIndices.IsEmpty())
            {
                int low = 0;
                int high = static_cast<int>(m_groupFirstIndices.Count());
                while (low + 1 < high)
                {
                    const int middle = low + (high - low) / 2;
                    if (static_cast<int>(m_groupFirstIndices[static_cast<LKT::usize>(middle)]) <= current) low = middle;
                    else high = middle;
                }
                int ordinal = low;
                if (static_cast<int>(m_groupFirstIndices[0]) > current) ordinal = -1;
                if (ordinal >= 0 && static_cast<LKT::usize>(ordinal) < m_groupKeys.Count())
                {
                    const int groupStart = static_cast<int>(m_groupFirstIndices[static_cast<LKT::usize>(ordinal)]);
                    const float stickyTop = Bounds().y + m_padding.top;
                    const float naturalY = stickyTop + ItemTop(groupStart) - m_scroll.Offset();
                    if (naturalY < stickyTop)
                    {
                        float stickyY = stickyTop;
                        if (ordinal + 1 < static_cast<int>(m_groupFirstIndices.Count()))
                        {
                            const int nextStart = static_cast<int>(m_groupFirstIndices[static_cast<LKT::usize>(ordinal + 1)]);
                            const float nextY = stickyTop + ItemTop(nextStart) - m_scroll.Offset();
                            if (nextY < stickyTop + m_groupHeaderHeight)
                                stickyY = nextY - m_groupHeaderHeight;
                        }
                        Rect sticky{ Bounds().x + m_padding.left, stickyY,
                            LKT::Max(0.0f, Bounds().width - m_padding.left - m_padding.right), m_groupHeaderHeight };
                        context.FillRectangle(sticky, groupSurface);
                        Rect st = sticky; st.x += 16.0f; st.width = LKT::Max(0.0f, st.width - 28.0f);
                        context.DrawText(m_groupKeys[static_cast<LKT::usize>(ordinal)], st,
                            LKT::Max(12.0f, m_fontSize), accentColor,
                            DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                    }
                }
            }
        }

        if (m_dragIndex >= 0 && m_dragTargetIndex >= 0)
        {
            const float y = Bounds().y + m_padding.top + RowTopInContent(m_dragTargetIndex) - m_scroll.Offset();
            context.DrawLine({Bounds().x+m_padding.left,y},{Bounds().x+Bounds().width-m_padding.right,y},accentColor,2.0f);
        }
        SyncOverlay();
        Color scrollTrack = borderColor;
        Color scrollThumb = mutedColor; scrollTrack.a *= 0.28f; scrollThumb.a *= 0.78f;
        m_overlay.Draw(context, scrollTrack, scrollThumb);

    }
}
