#include <LumaUI/UI/Breadcrumb.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/ListView.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>
#include "BreadcrumbEditor.h"

namespace LUI
{
    Breadcrumb::Breadcrumb()
    {
        SetFocusable(true);
        BreadcrumbEditor* editor = new BreadcrumbEditor(this);
        if (editor)
        {
            editor->SetVariant(InputVariant::Borderless);
            editor->SetAllowClear(true);
            editor->SetPlaceholder(L"Enter a path");
            editor->SetFocusable(false);
            m_editor = editor;
            AddChild(editor);
        }
    }

    void Breadcrumb::SetPath(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_path = value;
        ParsePath();
        InvalidateLayout();
        InvalidateVisual();
    }

    void Breadcrumb::BeginEdit()
    {
        if (!CheckAccess() || !m_editable || !m_editor || m_editing)
            return;
        m_editing = true;
        m_editor->SetText(m_path);
        m_editor->SetFocusable(true);
        m_editor->Arrange(Bounds());
        m_editor->Focus();
        m_editor->SelectAll();
        InvalidateVisual();
    }

    void Breadcrumb::CommitEdit()
    {
        if (!CheckAccess() || !m_editing || !m_editor)
            return;
        const LKT::String value = m_editor->Text();
        m_editing = false;
        m_editor->SetFocusable(false);
        SetPath(value);
        if (m_committed)
            m_committed(*this, m_path, m_committedContext);
    }

    void Breadcrumb::CancelEdit()
    {
        if (!CheckAccess() || !m_editing)
            return;
        m_editing = false;
        if (m_editor)
            m_editor->SetFocusable(false);
        InvalidateVisual();
    }

    void Breadcrumb::ParsePath()
    {
        m_segments.Clear();
        LKT::String current;
        const wchar_t* text = m_path.CStr();
        for (LKT::usize i = 0; i < m_path.Length(); ++i)
        {
            wchar_t ch = text[i];
            if (ch == L'/' || ch == L'\\')
            {
                if (!current.IsEmpty())
                {
                    m_segments.Add(current);
                    current.Clear();
                }
            }
            else
                current.Append(ch);
        }
        if (!current.IsEmpty())
            m_segments.Add(current);
    }

    float Breadcrumb::SegmentWidth(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(m_segments.Count()))
            return 0.0f;
        return LKT::Max(42.0f,
                        22.0f + static_cast<float>(m_segments[static_cast<LKT::usize>(index)].Length()) * 7.7f +
                            (index == 0 && m_showRootIcon ? 22.0f : 0.0f));
    }

    int Breadcrumb::FirstVisibleIndex() const noexcept
    {
        const int count = static_cast<int>(m_segments.Count());
        if (count <= 3)
            return 0;
        float total = 0.0f;
        for (int i = 0; i < count; ++i)
            total += SegmentWidth(i) + 20.0f;
        if (total <= Bounds().width - 16.0f)
            return 0;
        return LKT::Max(1, count - 2);
    }

    LKT::String Breadcrumb::PathThrough(int index) const
    {
        LKT::String result;
        if (index < 0)
            return result;
        const int max = LKT::Min(index, static_cast<int>(m_segments.Count()) - 1);
        bool windowsPath = false;
        const wchar_t* rawPath = m_path.CStr();
        for (LKT::usize i = 0; i < m_path.Length(); ++i)
            if (rawPath[i] == L'\\')
            {
                windowsPath = true;
                break;
            }
        if (!windowsPath && !m_segments.IsEmpty())
        {
            const LKT::String& root = m_segments[0];
            windowsPath = root.Length() >= 2 && root.CStr()[1] == L':';
        }
        const wchar_t separator[2] = {windowsPath ? L'\\' : L'/', 0};
        for (int i = 0; i <= max; ++i)
        {
            if (i)
                result.Append(separator);
            result.Append(m_segments[static_cast<LKT::usize>(i)]);
        }
        if (windowsPath && !result.IsEmpty())
            result.Append(L"\\");
        return result;
    }

    Rect Breadcrumb::SegmentBodyRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(m_segments.Count()) || m_editing)
            return {};
        const int first = FirstVisibleIndex();
        float x = Bounds().x + 8.0f;
        const float y = Bounds().y + 4.0f;
        const float h = LKT::Max(0.0f, Bounds().height - 8.0f);
        if (first > 0)
        {
            if (index == 0)
                return {x, y, SegmentWidth(0), h};
            x += SegmentWidth(0) + 20.0f;
            if (index > 0 && index < first)
                return {x, y, 38.0f, h};
            x += 38.0f + 20.0f;
        }
        for (int i = first; i < static_cast<int>(m_segments.Count()); ++i)
        {
            if (i == index)
                return {x, y, SegmentWidth(i), h};
            x += SegmentWidth(i) + 20.0f;
        }
        return {};
    }

    Rect Breadcrumb::ChevronRect(int index) const noexcept
    {
        if (index < 0 || index >= static_cast<int>(m_segments.Count()) || m_editing)
            return {};
        // The chevron is an attached sub-button inside the same breadcrumb item,
        // comparable to the spin-button area on a numeric TextBox.
        const Rect body = SegmentBodyRect(index);
        if (body.width <= 0.0f)
            return {};
        return {body.x + body.width, body.y, 20.0f, body.height};
    }

    Rect Breadcrumb::SegmentItemRect(int index) const noexcept
    {
        const Rect body = SegmentBodyRect(index);
        const Rect chevron = ChevronRect(index);
        if (body.width <= 0.0f)
            return {};
        return {body.x, body.y, body.width + chevron.width, body.height};
    }

    int Breadcrumb::SegmentAt(Point point) const noexcept
    {
        if (!Bounds().Contains(point) || m_segments.IsEmpty() || m_editing)
            return -1;
        const int first = FirstVisibleIndex();
        if (first > 0)
        {
            if (SegmentBodyRect(0).Contains(point))
                return 0;
            Rect more = SegmentBodyRect(first - 1);
            if (more.Contains(point))
                return first - 1;
        }
        for (int i = first; i < static_cast<int>(m_segments.Count()); ++i)
            if (SegmentBodyRect(i).Contains(point))
                return i;
        return -1;
    }

    int Breadcrumb::ChevronAt(Point point) const noexcept
    {
        if (!Bounds().Contains(point) || m_segments.IsEmpty() || m_editing)
            return -1;
        const int first = FirstVisibleIndex();
        if (first > 0 && ChevronRect(0).Contains(point))
            return 0;
        for (int i = first; i < static_cast<int>(m_segments.Count()); ++i)
            if (ChevronRect(i).Contains(point))
                return i;
        return -1;
    }

    void Breadcrumb::CloseFolderMenu()
    {
        if (OwningWindow() && OwningWindow()->IsPopupOpenFor(this))
            OwningWindow()->ClosePopup();
        m_openChevronIndex = -1;
        InvalidateVisual();
    }

    void Breadcrumb::FolderInvoked(ListView&, int, const LKT::String& value, void* context)
    {
        Breadcrumb* owner = static_cast<Breadcrumb*>(context);
        if (!owner || owner->m_openChevronIndex < 0)
            return;
        LKT::String next = owner->PathThrough(owner->m_openChevronIndex);
        if (!next.IsEmpty())
        {
            const wchar_t* raw = next.CStr();
            const LKT::usize len = next.Length();
            if (len > 0 && raw[len - 1] != L'\\' && raw[len - 1] != L'/')
                next.Append(L"\\");
        }
        next.Append(value);
        owner->CloseFolderMenu();
        owner->SetPath(next);
        if (owner->m_committed)
            owner->m_committed(*owner, owner->m_path, owner->m_committedContext);
    }

    void Breadcrumb::OpenFolderMenu(int index)
    {
        if (!CheckAccess() || !OwningWindow() || index < 0 || index >= static_cast<int>(m_segments.Count()))
            return;
        if (m_openChevronIndex == index && OwningWindow()->IsPopupOpenFor(this))
        {
            CloseFolderMenu();
            return;
        }
        if (OwningWindow()->IsPopupOpenFor(this))
            OwningWindow()->ClosePopup();

        LKT::String base = PathThrough(index);
        if (base.IsEmpty())
            return;
        const wchar_t* raw = base.CStr();
        if (base.Length() > 0 && raw[base.Length() - 1] != L'\\' && raw[base.Length() - 1] != L'/')
            base.Append(L"\\");
        LKT::String mask = base;
        mask.Append(L"*");

        ListView* list = new ListView();
        if (!list)
            return;
        list->SetViewMode(ListViewMode::List);
        list->SetListLayout(ListViewListLayout::SingleColumn);
        list->SetPadding({4.0f, 4.0f, 4.0f, 4.0f});
        list->SetAlternatingRows(false);
        list->SetGridLinesVisible(false);
        WIN32_FIND_DATAW data{};
        HANDLE find = ::FindFirstFileW(mask.CStr(), &data);
        if (find != INVALID_HANDLE_VALUE)
        {
            do
            {
                if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
                    continue;
                if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0)
                    continue;
                list->AddItem(data.cFileName);
            } while (::FindNextFileW(find, &data));
            ::FindClose(find);
        }
        if (list->ItemCount() == 0)
        {
            delete list;
            return;
        }
        list->SetRowHeight(30.0f);
        list->SetItemInvokedHandler(&Breadcrumb::FolderInvoked, this);
        const Rect chevron = ChevronRect(index);
        const float popupWidth = LKT::Max(220.0f, SegmentWidth(index) + 80.0f);
        const float popupHeight = LKT::Min(300.0f, 8.0f + static_cast<float>(list->ItemCount()) * 30.0f);
        const Rect popupRect{chevron.x, Bounds().y + Bounds().height + 2.0f, popupWidth, popupHeight};
        if (!OwningWindow()->ShowPopup(list, popupRect, this))
            return;
        m_openChevronIndex = index;
        InvalidateVisual();
    }

    UIElement* Breadcrumb::HitTest(Point point)
    {
        if (!IsPointInsideVisualClip(point))
            return nullptr;
        if (m_editing && m_editor)
        {
            UIElement* hit = m_editor->HitTest(point);
            if (hit)
                return hit;
        }
        return this;
    }

    void Breadcrumb::CollectFocusable(LKT::PointerArray& elements)
    {
        if (m_editing && m_editor)
            m_editor->CollectFocusable(elements);
        else
            FrameworkElement::CollectFocusable(elements);
    }

    void Breadcrumb::OnMouseMove(MouseEventArgs& args)
    {
        if (m_editing)
            return;
        const int hit = SegmentAt(args.position);
        const int chevron = ChevronAt(args.position);
        if (hit != m_hoverIndex || chevron != m_hoverChevronIndex)
        {
            m_hoverIndex = hit;
            m_hoverChevronIndex = chevron;
            InvalidateVisual();
        }
    }

    void Breadcrumb::OnMouseLeave(MouseEventArgs&)
    {
        if (!m_editing && (m_hoverIndex != -1 || m_hoverChevronIndex != -1))
        {
            m_hoverIndex = -1;
            m_hoverChevronIndex = -1;
            InvalidateVisual();
        }
    }

    void Breadcrumb::OnMouseDown(MouseEventArgs& args)
    {
        if (m_editing)
            return;
        const int chevron = ChevronAt(args.position);
        if (chevron >= 0)
        {
            m_keyboardIndex = chevron;
            OpenFolderMenu(chevron);
            args.handled = true;
            return;
        }
        const int hit = SegmentAt(args.position);
        if (hit >= 0)
        {
            m_keyboardIndex = hit;
            const LKT::String path = PathThrough(hit);
            SetPath(path);
            if (m_click)
                m_click(*this, hit, path, m_context);
            args.handled = true;
            return;
        }
        if (m_editable)
        {
            BeginEdit();
            args.handled = true;
        }
    }

    void Breadcrumb::OnMouseDoubleClick(MouseEventArgs& args)
    {
        if (m_editable)
        {
            BeginEdit();
            args.handled = true;
        }
    }

    void Breadcrumb::OnKeyDown(KeyEventArgs& args)
    {
        if (m_editable && ((args.control && args.virtualKey == 'L') || args.virtualKey == VK_F4))
        {
            BeginEdit();
            args.handled = true;
            return;
        }
        const int count = static_cast<int>(m_segments.Count());
        if (count <= 0)
            return;
        if (m_keyboardIndex < 0 || m_keyboardIndex >= count)
            m_keyboardIndex = count - 1;
        if (args.virtualKey == VK_LEFT)
        {
            m_keyboardIndex = LKT::Max(0, m_keyboardIndex - 1);
            InvalidateVisual();
            args.handled = true;
        }
        else if (args.virtualKey == VK_RIGHT)
        {
            m_keyboardIndex = LKT::Min(count - 1, m_keyboardIndex + 1);
            InvalidateVisual();
            args.handled = true;
        }
        else if (args.virtualKey == VK_HOME)
        {
            m_keyboardIndex = 0;
            InvalidateVisual();
            args.handled = true;
        }
        else if (args.virtualKey == VK_END)
        {
            m_keyboardIndex = count - 1;
            InvalidateVisual();
            args.handled = true;
        }
        else if ((args.virtualKey == VK_RETURN || args.virtualKey == VK_SPACE) && m_click)
        {
            const LKT::String path = PathThrough(m_keyboardIndex);
            m_click(*this, m_keyboardIndex, path, m_context);
            args.handled = true;
        }
    }

    bool Breadcrumb::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        (void)rect;
        (void)cornerRadius;
        return false;
    }

    Size Breadcrumb::MeasureOverride(const Size& availableSize)
    {
        float width = 16.0f;
        for (int i = 0; i < static_cast<int>(m_segments.Count()); ++i)
            width += SegmentWidth(i) + 20.0f;
        return {LKT::Min(availableSize.width, LKT::Max(160.0f, width)), LKT::Min(availableSize.height, 40.0f)};
    }

    void Breadcrumb::ArrangeOverride(const Size&)
    {
        if (m_editor)
            m_editor->Arrange(Bounds());
    }

    void Breadcrumb::OnRender(RenderContext& context)
    {
        const Color bg = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color hover = ResolveThemeColor(ThemeColorRole::SurfaceHover, Color::FromRgb(30, 41, 59));
        const Color text = ResolveThemeColor(ThemeColorRole::Text, Color::White());
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        context.FillRoundedRectangle(Bounds(), 8.0f, bg);
        context.DrawRoundedRectangle(Bounds(), 8.0f, border, 1.0f);
        if (m_editing && m_editor)
        {
            m_editor->Render(context);
            return;
        }
        if (m_segments.IsEmpty())
            return;

        const int first = FirstVisibleIndex();
        const int count = static_cast<int>(m_segments.Count());
        for (int index = 0; index < count; ++index)
        {
            const bool visible = first == 0 || index == 0 || index >= first || (first > 1 && index == first - 1);
            if (!visible)
                continue;

            const Rect body = SegmentBodyRect(index);
            const Rect chevron = ChevronRect(index);
            const Rect item = SegmentItemRect(index);
            if (item.width <= 0.0f)
                continue;

            const bool bodyHot = m_hoverIndex == index || (IsFocused() && m_keyboardIndex == index);
            const bool chevronHot = m_hoverChevronIndex == index;
            const bool opened = m_openChevronIndex == index;

            // One composite breadcrumb item. The right chevron area is an attached
            // sub-button rather than a separate sibling control.
            if (bodyHot || chevronHot || opened)
            {
                Color itemFill = hover;
                if (!bodyHot && (chevronHot || opened))
                    itemFill.a *= 0.72f;
                context.FillRoundedRectangle(item, 6.0f, itemFill);
            }
            if (chevronHot || opened)
            {
                Color buttonFill = hover;
                if (opened)
                    buttonFill.a = LKT::Min(1.0f, buttonFill.a + 0.14f);
                // Keep the chevron visually attached to the segment body: only the
                // composite item owns the outer rounded shape.
                context.FillRectangle(chevron, buttonFill);
            }
            Color innerBorder = border;
            innerBorder.a *= 0.72f;
            context.DrawLine(
                {chevron.x, chevron.y + 6.0f}, {chevron.x, chevron.y + chevron.height - 6.0f}, innerBorder, 1.0f);

            if (first > 0 && index == first - 1 && index != 0)
            {
                Icon::DrawNamed(
                    context,
                    L"More",
                    {body.x + (body.width - 18.0f) * 0.5f, body.y + (body.height - 18.0f) * 0.5f, 18.0f, 18.0f},
                    muted);
            }
            else
            {
                float tx = body.x + 10.0f;
                if (index == 0 && m_showRootIcon)
                {
                    Icon::DrawNamed(
                        context, m_rootIcon, {tx, body.y + (body.height - 16.0f) * 0.5f, 16.0f, 16.0f}, muted);
                    tx += 22.0f;
                }
                const Color segmentText = index == count - 1 ? text : muted;
                context.DrawText(m_segments[static_cast<LKT::usize>(index)],
                                 {tx, body.y, LKT::Max(0.0f, body.x + body.width - tx - 6.0f), body.height},
                                 14.0f,
                                 segmentText,
                                 DWRITE_TEXT_ALIGNMENT_LEADING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }

            const float iconSize = 14.0f;
            Icon::DrawNamed(context,
                            opened ? L"Down" : m_separatorIcon,
                            {chevron.x + (chevron.width - iconSize) * 0.5f,
                             chevron.y + (chevron.height - iconSize) * 0.5f,
                             iconSize,
                             iconSize},
                            muted);
        }
    }

    CursorKind Breadcrumb::QueryCursor(Point point) const noexcept
    {
        if (m_editing)
            return CursorKind::IBeam;
        if (SegmentAt(point) >= 0 || ChevronAt(point) >= 0)
            return CursorKind::Hand;
        return m_editable ? CursorKind::IBeam : CursorKind::Arrow;
    }

}
