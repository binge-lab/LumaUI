#include "DesignerSurface.h"
#include "DesignerCatalog.h"
#include "DesignerPlacementTargets.h"
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/TabControl.h>
#include <LumaUI/UI/CollapseItem.h>
#include <LumaUI/UI/Collapse.h>
#include <LumaUI/UI/Grid.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <d2d1helper.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <wchar.h>
#include <wctype.h>
#include <math.h>

namespace
{
    float Snap(float value)
    {
        return floorf(value / 4.0f + 0.5f) * 4.0f;
    }
}

DesignerSurface::DesignerSurface()
{
    SetFocusable(true);
    SetClipToBounds(true);
    SetFocusBorderThickness(0);
    SetChromeBorderEnabled(false);
    SetBackColor(LUI::Color::FromRgb(224, 229, 236));
    m_scrollbars.SetStates(&m_horizontal, &m_vertical);
}

DesignerSurface::~DesignerSurface()
{
    Clear();
}

LKT::String DesignerSurface::PreviewName(const DesignerMarkup& model, int node)
{
    const DesignerNode* item = model.Node(node);
    if (!item)
        return LKT::String();
    LKT::String name = item->Value(L"Name");
    if (!name.IsEmpty())
        return name;
    wchar_t buffer[64]{};
    swprintf_s(buffer, 64, L"__LumaDesignerNode%d", node);
    name = buffer;
    while (model.FindName(name) >= 0)
        name.Append(L'_');
    return name;
}

bool DesignerSurface::Load(const DesignerMarkup& sourceModel,
                          const LUI::XamlWindowLoadOptions& options, LKT::String& error)
{
    // Do not create enormous render targets from malformed width/height values.
    const wchar_t* dimensions[] = {L"Width", L"Height"};
    for (const wchar_t* dimension : dimensions)
    {
        const LKT::String value = sourceModel.Node(0)->Value(dimension);
        if (value.IsEmpty())
            continue;
        wchar_t* end = nullptr;
        const double extent = wcstod(value.CStr(), &end);
        while (end && iswspace(*end))
            ++end;
        if (end == value.CStr() || !end || *end || !(extent >= 1 && extent <= 8192) || floor(extent) != extent)
        {
            error = L"Window Width/Height must be whole DIP values from 1 through 8192 in the designer.";
            return false;
        }
    }
    bool hasCaptionContent = false;
    for (int i = 1; i < sourceModel.Count(); ++i)
        if (sourceModel.Node(i)->parent == 0 &&
            LKT::StringUtil::EqualsIgnoreCase(sourceModel.Node(i)->tag, L"Window.Caption"))
            hasCaptionContent = true;
    const LKT::String systemButtons = sourceModel.Node(0)->Value(L"SystemCaptionButtons");
    const bool hasSystemCaptionButtons = LKT::StringUtil::EqualsIgnoreCase(systemButtons, L"True") ||
        systemButtons == L"1" || LKT::StringUtil::EqualsIgnoreCase(systemButtons, L"Yes");
    if (hasCaptionContent || hasSystemCaptionButtons)
    {
        const LKT::String custom = sourceModel.Node(0)->Value(L"CustomCaption");
        if (!custom.IsEmpty() && !LKT::StringUtil::EqualsIgnoreCase(custom, L"True") &&
            custom != L"1" && !LKT::StringUtil::EqualsIgnoreCase(custom, L"Yes"))
        {
            error = L"Window.Caption and SystemCaptionButtons require CustomCaption=True.";
            return false;
        }
    }
    // Build a temporary runtime source in ONE pass. Never inject the generated
    // design names into saved XAML or reparse the whole file per element.
    LKT::String previewSource;
    LKT::usize copied = 0;
    for (int i = 0; i < sourceModel.Count(); ++i)
    {
        const DesignerNode* node = sourceModel.Node(i);
        bool resource = false;
        for (int parent = node->parent; parent >= 0; parent = sourceModel.Node(parent)->parent)
        {
            const LKT::String& tag = sourceModel.Node(parent)->tag;
            if (tag == L"Window.Resources" || tag == L"Window.Animations")
                resource = true;
        }
        const bool addName = i > 0 && !resource && DesignerCatalog::IsVisual(node->tag) && node->Value(L"Name").IsEmpty();
        const bool hidePopup = node->tag == L"FloatPanel" && node->Value(L"Mode") != L"Fixed" &&
            node->Value(L"Mode") != L"Free" && node->Value(L"Mode") != L"SnapEdges";
        if (!addName && !hidePopup && i != 0)
            continue;
        previewSource.Append(sourceModel.Source().SubString(copied, node->start - copied));
        previewSource.Append(LKT::String(L"<") + node->tag);
        for (LKT::usize j = 0; j < node->attributes.Count(); ++j)
        {
            const DesignerAttribute* attr = static_cast<DesignerAttribute*>(node->attributes.At(j));
            if ((i == 0 && (attr->name == L"CustomCaption" || attr->name == L"SystemCaptionButtons" ||
                           attr->name == L"ShowFpsOverlay" || attr->name == L"FrostedGlass")) ||
                (hidePopup && attr->name == L"IsOpen"))
                continue;
            previewSource.Append(L" ");
            previewSource.Append(sourceModel.Source().SubString(attr->start, attr->end - attr->start));
        }
        if (addName)
            previewSource.Append(LKT::String(L" Name=\"") + PreviewName(sourceModel, i) + L"\"");
        if (i == 0)
        {
            previewSource.Append(hasCaptionContent
                ? L" CustomCaption=\"True\" ShowFpsOverlay=\"False\" FrostedGlass=\"False\""
                : L" CustomCaption=\"False\" ShowFpsOverlay=\"False\" FrostedGlass=\"False\"");
            // Native buttons are outside the D2D tree; the preview retains their reserved strip.
            previewSource.Append(hasCaptionContent && hasSystemCaptionButtons
                ? L" SystemCaptionButtons=\"True\"" : L" SystemCaptionButtons=\"False\"");
        }
        if (hidePopup)
            previewSource.Append(L" IsOpen=\"False\"");
        previewSource.Append(node->selfClosing ? L" />" : L">");
        copied = node->openEnd;
    }
    previewSource.Append(sourceModel.Source().SubString(copied));
    LUI::Window* candidate = new LUI::Window();
    if (!LUI::XamlReader::LoadWindowFromText(previewSource, *candidate, options, &error))
    {
        delete candidate;
        return false;
    }
    HWND child = candidate->Handle();
    // This Window is an isolated document owner, never an interactive child.
    // The custom native-caption path already has a full-client NCCALCSIZE and
    // must retain its style to reserve all three system buttons in the preview.
    // Other previews remove the native frame to match the authoring page extent.
    if (!candidate->SystemCaptionButtons())
    {
        ::SetWindowLongPtrW(child, GWL_STYLE, WS_POPUP);
        ::SetWindowLongPtrW(child, GWL_EXSTYLE, WS_EX_TOOLWINDOW);
    }
    CancelGesture();
    delete m_window;
    m_window = candidate;
    m_model = &sourceModel;
    m_elements.Clear();
    m_elements.Add(nullptr);
    // Window root is not a UIElement.
    for (int i = 1; i < sourceModel.Count(); ++i)
        m_elements.Add(candidate->FindName(PreviewName(sourceModel, i)));
    const LKT::String width = sourceModel.Node(0)->Value(L"Width");
    const LKT::String height = sourceModel.Node(0)->Value(L"Height");
    const float w = width.IsEmpty() ? 900.0f : static_cast<float>(wcstod(width.CStr(), nullptr));
    const float h = height.IsEmpty() ? 560.0f : static_cast<float>(wcstod(height.CStr(), nullptr));
    m_viewWidth = w > 0.0f ? w : 900.0f;
    m_viewHeight = h > 0.0f ? h : 560.0f;
    ::SetWindowPos(child, nullptr, -32000, -32000,
        candidate->DipToPixelsValue(m_viewWidth), candidate->DipToPixelsValue(m_viewHeight),
        SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    m_horizontal.SetOffset(0);
    m_vertical.SetOffset(0);
    LayoutView();
    candidate->FocusElement(nullptr);
    InvalidateVisual();
    return true;
}

void DesignerSurface::Clear()
{
    CancelGesture();
    m_elements.Clear();
    m_model = nullptr;
    delete m_window;
    m_window = nullptr;
    m_selection = 0;
    m_hasPending = false;
}

LUI::UIElement* DesignerSurface::Element(int node) const
{
    return node > 0 ? static_cast<LUI::UIElement*>(m_elements.At(static_cast<LKT::usize>(node))) : nullptr;
}

void DesignerSurface::Select(int node)
{
    m_selection = m_model && m_model->Node(node) ? node : 0;
    LUI::UIElement* selected = Element(m_selection);
    // A floating panel is a Window-owned sibling, not a visual child of its
    // placement host. Reveal the host's tabs/collapses explicitly in the preview.
    for (int current = m_model ? m_selection : -1; current > 0; current = m_model->Node(current)->parent)
    {
        const DesignerNode* item = m_model->Node(current);
        if (item->tag == L"FloatPanel")
        {
            const int target = m_model->FindName(DesignerPlacementTargets::ReferenceName(*item));
            if (DesignerPlacementTargets::IsTarget(*m_model, target))
            {
                RevealAncestors(Element(target));
            }
            break;
        }
    }
    RevealAncestors(selected);
    if (m_window)
    {
        m_window->RequestLayout();
    }
    InvalidateVisual();
}

void DesignerSurface::RevealAncestors(LUI::UIElement* element)
{
    for (LUI::UIElement* p = element; p; p = p->Parent())
    {
        if (LUI::TabControl* tabs = dynamic_cast<LUI::TabControl*>(p->Parent()))
        {
            for (LKT::usize i = 0; i < tabs->ChildCount(); ++i)
            {
                if (tabs->ChildAt(i) == p)
                    tabs->SetSelectedIndex(static_cast<int>(i));
            }
        }
        if (LUI::CollapseItem* item = dynamic_cast<LUI::CollapseItem*>(p))
        {
            // Revealing an authoring selection is immediate. The document owner
            // is hidden, so it cannot drive the shell's paint loop via its HWND.
            // This changes only the instrumented view, never saved source/F5.
            if (LUI::Collapse* owner = dynamic_cast<LUI::Collapse*>(p->Parent()))
                owner->SetAnimationEnabled(false);
            item->SetExpanded(true);
        }
    }
    InvalidateVisual();
}

int DesignerSurface::Pick(POINT screen) const
{
    if (!ContainsScreenPoint(screen) || !m_model)
        return -1;
    const LUI::Point position = DocumentPoint(screen);
    for (int i = m_model->Count() - 1; i > 0; --i)
    {
        LUI::UIElement* element = Element(i);
        LUI::Rect viewport{}, clip{};
        if (element && element->WasRenderedInCurrentWindowPass() &&
            m_window->PlacementTargetViewport(element, viewport, clip) &&
            clip.Contains(position) && element->Bounds().Contains(position))
            return i;
    }
    return 0;
}

DesignerDropSite DesignerSurface::DropSite(POINT screen, const LKT::String& childTag, int moving) const
{
    DesignerDropSite site;
    if (!m_enabled || !m_model || !ContainsScreenPoint(screen))
        return site;
    int hit = Pick(screen);
    if (childTag == L"FloatPanel")
    {
        if (hit == 0 || DesignerPlacementTargets::IsTarget(*m_model, hit))
        {
            site.parent = hit; // Association, never insertion under the host.
        }
        return site;
    }
    int parent = hit;
    while (parent >= 0 && !DesignerCatalog::CanInsert(*m_model, parent, childTag, moving))
        parent = m_model->Node(parent)->parent;
    if (parent < 0)
        return site;
    site.parent = parent;
    const LUI::Point position = DocumentPoint(screen);
    const LUI::Rect bounds = Element(parent) ? Element(parent)->Bounds() : LUI::Rect{};
    site.x = Snap(position.x - bounds.x);
    site.y = Snap(position.y - bounds.y);
    if (site.x < 0)
        site.x = 0;
    if (site.y < 0)
        site.y = 0;
    if (LUI::Grid* grid = dynamic_cast<LUI::Grid*>(Element(parent)))
    {
        float x = bounds.x + grid->Padding().left;
        float y = bounds.y + grid->Padding().top;
        const int columns = grid->Columns().IsEmpty() ? 1 : static_cast<int>(grid->Columns().Count());
        const int rows = grid->Rows().IsEmpty() ? 1 : static_cast<int>(grid->Rows().Count());
        for (int i = 0; i < columns; ++i)
        {
            site.column = i;
            x += grid->ActualColumnSize(i);
            if (position.x < x)
                break;
        }
        for (int i = 0; i < rows; ++i)
        {
            site.row = i;
            y += grid->ActualRowSize(i);
            if (position.y < y)
                break;
        }
    }
    // Ordered layouts insert before the child under the upper/left half of the
    // pointer; otherwise before its next sibling. A gap appends at the end.
    if (hit > parent && m_model->Node(parent)->tag != L"Canvas" && !dynamic_cast<LUI::Grid*>(Element(parent)))
    {
        int sibling = hit;
        while (m_model->Node(sibling)->parent != parent && m_model->Node(sibling)->parent >= 0)
            sibling = m_model->Node(sibling)->parent;
        LUI::UIElement* target = Element(sibling);
        const LUI::Rect rect = target ? target->Bounds() : LUI::Rect{};
        const bool horizontal = m_model->Node(parent)->Value(L"Orientation") == L"Horizontal";
        const bool before = horizontal ? position.x < rect.x + rect.width / 2 : position.y < rect.y + rect.height / 2;
        if (before)
            site.before = sibling;
        else
        {
            for (int i = sibling + 1; i < m_model->Count(); ++i)
            {
                if (m_model->Node(i)->parent == parent)
                {
                    site.before = i;
                    break;
                }
            }
        }
    }
    return site;
}

void DesignerSurface::ShowDropSite(const DesignerDropSite& site)
{
    m_dropParent = site.parent;
    m_dropBefore = site.before;
    InvalidateVisual();
}

void DesignerSurface::ClearDropSite()
{
    m_dropParent = m_dropBefore = -1;
    InvalidateVisual();
}

void DesignerSurface::SetEditingEnabled(bool enabled)
{
    m_enabled = enabled;
    if (!enabled)
        CancelGesture();
    InvalidateVisual();
}

bool DesignerSurface::TakeGesture(DesignerGesture& gesture)
{
    if (!m_hasPending)
        return false;
    gesture = m_pending;
    m_hasPending = false;
    return true;
}

LUI::Rect DesignerSurface::SelectionBounds() const
{
    if (m_dragging)
        return m_dragBounds;
    if (LUI::UIElement* element = Element(m_selection))
        return element->Bounds();
    return {0, 0, m_viewWidth,
                  m_viewHeight};
}

LUI::Rect DesignerSurface::ViewRect() const
{
    return {Bounds().x + 16.0f - m_horizontal.Offset(), Bounds().y + 16.0f - m_vertical.Offset(),
            m_viewWidth, m_viewHeight};
}

LUI::Point DesignerSurface::DocumentPoint(LUI::Point point) const
{
    const LUI::Rect view = ViewRect();
    return {point.x - view.x, point.y - view.y};
}

LUI::Point DesignerSurface::DocumentPoint(POINT screen) const
{
    return DocumentPoint(OwningWindow() ? OwningWindow()->ScreenPixelToClientDip(screen) : LUI::Point{});
}

bool DesignerSurface::ContainsScreenPoint(POINT screen) const
{
    if (!m_window || !OwningWindow())
        return false;
    const LUI::Point point = OwningWindow()->ScreenPixelToClientDip(screen);
    return Bounds().Contains(point) && ViewRect().Contains(point);
}

LUI::Size DesignerSurface::MeasureOverride(const LUI::Size& available)
{
    return {LKT::Min(900.0f, LKT::Max(0.0f, available.width)), 300.0f};
}

void DesignerSurface::ArrangeOverride(const LUI::Size&)
{
    LayoutView();
}

void DesignerSurface::LayoutView()
{
    m_horizontal.SetMetrics(Bounds().width, m_viewWidth + 32.0f);
    m_vertical.SetMetrics(Bounds().height, m_viewHeight + 32.0f);
    m_scrollbars.SetBounds(Bounds());
}

void DesignerSurface::OnRender(LUI::RenderContext& context)
{
    if (m_window)
    {
        const LUI::Rect view = ViewRect();
        const float left = LKT::Max(Bounds().x, view.x), top = LKT::Max(Bounds().y, view.y);
        const float right = LKT::Min(Bounds().x + Bounds().width, view.x + view.width);
        const float bottom = LKT::Min(Bounds().y + Bounds().height, view.y + view.height);
        if (right > left && bottom > top)
        {
            context.PushTransform(D2D1::Matrix3x2F::Translation(view.x, view.y));
            m_window->RenderPreview(context, {left - view.x, top - view.y, right - left, bottom - top});
            DrawOverlay(context);
            context.PopTransform();
        }
    }
    m_scrollbars.Draw(context);
}

void DesignerSurface::DrawOverlay(LUI::RenderContext& context)
{
    if (!m_model)
        return;
    const LUI::Color accent = LUI::Color::FromRgb(22, 119, 255);
    const LUI::Rect rect = SelectionBounds();
    if (const DesignerNode* item = m_model->Node(m_selection))
    {
        if (item->tag == L"FloatPanel")
        {
            const int target = m_model->FindName(DesignerPlacementTargets::ReferenceName(*item));
            LUI::Rect viewport{}, clip{};
            if (DesignerPlacementTargets::IsTarget(*m_model, target) && m_window &&
                m_window->PlacementTargetViewport(Element(target), viewport, clip))
            {
                context.PushClip(clip);
                context.DrawRectangle(viewport, LUI::Color::FromRgb(0, 145, 100), 1.5f, LUI::StrokeStyle::Dash);
                context.PopClip();
            }
        }
    }
    context.DrawRectangle(rect, accent, 1.5f);
    if (m_selection > 0 && m_enabled)
        context.FillRectangle({rect.x + rect.width - 4, rect.y + rect.height - 4, 8, 8}, accent);
    if (m_dropParent >= 0)
    {
        LUI::UIElement* parent = Element(m_dropParent);
        context.DrawRectangle(parent ? parent->Bounds() : LUI::Rect
        {
            0, 0, m_viewWidth, m_viewHeight
        },
                              LUI::Color::FromRgb(0, 145, 100), 2.0f, LUI::StrokeStyle::Dash);
        if (LUI::UIElement* before = Element(m_dropBefore))
        {
            const LUI::Rect b = before->Bounds();
            context.DrawLine({b.x, b.y}, {b.x + b.width, b.y}, accent, 2);
        }
    }
    if (!m_enabled)
    {
        context.FillRectangle({8, 8, LKT::Max(0.0f, m_viewWidth - 16), 30}, LUI::Color::FromRgb(255, 244, 206));
        context.DrawText(L"源码尚未应用：Ctrl+Enter 后继续可视编辑。", {14, 8, m_viewWidth - 28, 30},
                         13, LUI::Color::FromRgb(110, 70, 0));
    }
}

void DesignerSurface::CancelGesture()
{
    m_pressed = m_dragging = m_resize = m_movable = false;
}

LUI::CursorKind DesignerSurface::QueryCursor(LUI::Point point) const noexcept
{
    if (m_scrollbars.IsDragging() || m_scrollbars.IsInteractiveAt(point))
        return LUI::CursorKind::Hand;
    const LUI::Point local = DocumentPoint(point);
    const LUI::Rect selected = SelectionBounds();
    const LUI::Rect handle{selected.x + selected.width - 7, selected.y + selected.height - 7, 14, 14};
    if (m_enabled && m_selection > 0 && (m_resize || handle.Contains(local)))
        return LUI::CursorKind::SizeNWSE;
    return m_dragging ? LUI::CursorKind::SizeAll : LUI::CursorKind::Arrow;
}

void DesignerSurface::OnMouseDown(LUI::MouseEventArgs& args)
{
    args.handled = true;
    if (m_scrollbars.OnMouseDown(args.position))
    {
        InvalidateVisual();
        return;
    }
    if (!m_enabled || !m_window || !OwningWindow())
        return;
    const LUI::Point local = DocumentPoint(args.position);
    const LUI::Rect old = SelectionBounds();
    const LUI::Rect handle{old.x + old.width - 7, old.y + old.height - 7, 14, 14};
    m_resize = m_selection > 0 && handle.Contains(local);
    if (!m_resize)
        Select(Pick(OwningWindow()->ClientDipToScreen(args.position)));
    ::PostMessageW(OwningWindow()->Handle(), SelectionMessage, static_cast<WPARAM>(m_selection), 0);
    const DesignerNode* selected = m_model ? m_model->Node(m_selection) : nullptr;
    m_movable = selected && m_model->Node(selected->parent) && m_model->Node(selected->parent)->tag == L"Canvas";
    if (m_selection > 0 && (m_movable || m_resize) && Element(m_selection))
    {
        m_start = local;
        m_startBounds = Element(m_selection)->Bounds();
        m_dragBounds = m_startBounds;
        m_startLeft = Element(m_selection)->CanvasLeft();
        m_startTop = Element(m_selection)->CanvasTop();
        m_pressed = true;
    }
}

void DesignerSurface::OnMouseMove(LUI::MouseEventArgs& args)
{
    if (m_scrollbars.IsDragging())
    {
        m_scrollbars.OnMouseMove(args.position);
        InvalidateVisual();
        return;
    }
    if (!m_pressed || !m_window)
        return;
    const LUI::Point current = DocumentPoint(args.position);
    const float dx = current.x - m_start.x, dy = current.y - m_start.y;
    if (fabsf(dx) + fabsf(dy) >= 3)
        m_dragging = true;
    if (!m_dragging)
        return;
    m_dragBounds = m_startBounds;
    if (m_resize)
    {
        m_dragBounds.width = LKT::Max(8.0f, Snap(m_startBounds.width + dx));
        m_dragBounds.height = LKT::Max(8.0f, Snap(m_startBounds.height + dy));
    }
    else
    {
        m_dragBounds.x += LKT::Max(0.0f, Snap(m_startLeft + dx)) - m_startLeft;
        m_dragBounds.y += LKT::Max(0.0f, Snap(m_startTop + dy)) - m_startTop;
    }
    args.handled = true;
    InvalidateVisual();
}

void DesignerSurface::OnMouseUp(LUI::MouseEventArgs& args)
{
    m_scrollbars.OnMouseUp();
    if (m_pressed && m_dragging)
    {
        m_pending.node = m_selection;
        m_pending.resize = m_resize;
        m_pending.move = !m_resize;
        m_pending.width = m_dragBounds.width;
        m_pending.height = m_dragBounds.height;
        m_pending.x = m_startLeft + m_dragBounds.x - m_startBounds.x;
        m_pending.y = m_startTop + m_dragBounds.y - m_startBounds.y;
        m_hasPending = true;
        // Never replace the document while Window dispatches to an old element.
        if (OwningWindow())
            ::PostMessageW(OwningWindow()->Handle(), GestureMessage, 0, 0);
    }
    CancelGesture();
    args.handled = true;
    InvalidateVisual();
}

void DesignerSurface::OnMouseCaptureLost()
{
    CancelGesture();
    m_scrollbars.OnMouseUp();
    InvalidateVisual();
}

void DesignerSurface::OnMouseWheel(LUI::MouseWheelEventArgs& args)
{
    LUI::ScrollState& scroll = (::GetKeyState(VK_SHIFT) & 0x8000) ? m_horizontal : m_vertical;
    scroll.ScrollBy(-static_cast<float>(args.delta) / 2.0f);
    args.handled = true;
    InvalidateVisual();
}

void DesignerSurface::OnKeyDown(LUI::KeyEventArgs& args)
{
    if (args.virtualKey == VK_ESCAPE)
    {
        OnMouseCaptureLost();
        args.handled = true;
    }
    else if (args.virtualKey == VK_DELETE && m_enabled && OwningWindow())
    {
        ::PostMessageW(OwningWindow()->Handle(), DeleteMessage, 0, 0);
        args.handled = true;
    }
}

void DesignerSurface::OnPointerWithinChanged(bool value)
{
    m_scrollbars.SetPointerWithin(value);
    InvalidateVisual();
}

LUI::CursorKind DesignerSurface::QueryCapturedCursor(LUI::Point point) const noexcept
{
    return m_dragging ? QueryCursor(point) : LUI::CursorKind::Auto;
}
