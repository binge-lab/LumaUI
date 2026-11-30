#include "DesignerCodeEditor.h"
#include <LumaUI/Core/Application.h>
#include <d2d1helper.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/UI/PopupMenu.h>
#include <imm.h>
#include <wctype.h>
#include <math.h>
#include <string.h>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")
#pragma comment(lib, "imm32.lib")

namespace
{
    enum Command
    {
        Undo = 1, Redo, Cut, Copy, Paste, Delete, SelectAll, Format, FoldAll, UnfoldAll
    };
    int Min(int a, int b)
    {
        return a < b ? a : b;
    }
    int Max(int a, int b)
    {
        return a > b ? a : b;
    }
    float MaxF(float a, float b)
    {
        return a > b ? a : b;
    }
    // 0..9: syntax kinds; 10 selection, 11 current row, 12 gutter,
    // 13 line numbers; 14..19: six nesting-depth colors.
    const unsigned int Colors[20] = {
        0xD4D4D4, 0x808080, 0x569CD6, 0x9CDCFE, 0xCE9178,
        0x6A9955, 0xDCDCAA, 0xC586C0, 0xC586C0, 0xD7BA7D,
        0x264F78, 0x252526, 0x202020, 0x858585,
        0xD7BA7D, 0xC586C0, 0x4EC9B0, 0x569CD6, 0xD16969, 0xB5CEA8
    };
}


DesignerCodeEditor::DesignerCodeEditor()
{
    SetFocusable(true);
    SetClipToBounds(true);
    SetBackColor(LUI::Color::FromRgb(30, 30, 30));
    SetFocusBorderThickness(0.0f);
    SetChromeBorderEnabled(false);
    m_scrollbars.SetStates(&m_horizontal, &m_vertical);
}

DesignerCodeEditor::~DesignerCodeEditor()
{
    if (OwningWindow())
        OwningWindow()->UnregisterAnimationClient(this);
    DiscardGraphics();
}

void DesignerCodeEditor::AttachToWindow(LUI::Window* window)
{
    if (OwningWindow())
        OwningWindow()->UnregisterAnimationClient(this);
    LUI::Control::AttachToWindow(window);
    if (window)
        window->RegisterAnimationClient(this);
}

void DesignerCodeEditor::SetChangedHandler(ChangedHandler handler, void* context)
{
    m_change = handler;
    m_changeContext = context;
}

LUI::Size DesignerCodeEditor::MeasureOverride(const LUI::Size& available)
{
    return {available.width > 0.0f ? available.width : 320.0f, 160.0f};
}

void DesignerCodeEditor::ArrangeOverride(const LUI::Size&)
{
    UpdateScrollBars();
    UpdateCaret();
}

bool DesignerCodeEditor::EnsureGraphics()
{
    if (m_target && m_format)
        return true;
    LUI::Application* app = LUI::Application::Current();
    if (!m_target || !app || !app->DWriteFactory() || !app->D2DFactory())
        return false;
    if (FAILED(app->DWriteFactory()->CreateTextFormat(L"Consolas", nullptr, DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, 14.0f, L"en-us", &m_format)))
    {
        DiscardGraphics();
        return false;
    }
    m_format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    m_format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    m_format->SetIncrementalTabStop(34.0f);
    for (int i = 0; i < 20; ++i)
    {
        if (FAILED(m_target->CreateSolidColorBrush(D2D1::ColorF(Colors[i]), &m_brushes[i])))
        {
            DiscardGraphics();
            return false;
        }
    }
    D2D1_STROKE_STYLE_PROPERTIES properties{};
    properties.dashStyle = D2D1_DASH_STYLE_DOT;
    properties.dashCap = D2D1_CAP_STYLE_ROUND;
    properties.miterLimit = 10.0f;
    app->D2DFactory()->CreateStrokeStyle(properties, nullptr, 0, &m_dash);
    IDWriteTextLayout* measure = nullptr;
    if (SUCCEEDED(app->DWriteFactory()->CreateTextLayout(L"M", 1, m_format, 100.0f, m_rowHeight, &measure)))
    {
        DWRITE_TEXT_METRICS metrics{};
        measure->GetMetrics(&metrics);
        m_charWidth = metrics.widthIncludingTrailingWhitespace;
        measure->Release();
        m_format->SetIncrementalTabStop(m_charWidth * 4.0f);
    }
    return true;
}

void DesignerCodeEditor::ClearLayouts()
{
    for (LineCache& entry : m_cache)
    {
        if (entry.layout)
            entry.layout->Release();
        entry.layout = nullptr;
        entry.line = -1;
    }
}

void DesignerCodeEditor::DiscardGraphics()
{
    ClearLayouts();
    if (m_dash)
        m_dash->Release();
    m_dash = nullptr;
    for (ID2D1SolidColorBrush*& brush : m_brushes)
    {
        if (brush)
            brush->Release();
        brush = nullptr;
    }
    if (m_format)
        m_format->Release();
    m_format = nullptr;
    if (m_target)
        m_target->Release();
    m_target = nullptr;
}

IDWriteTextLayout* DesignerCodeEditor::Layout(int physicalLine)
{
    const DesignerCodeLine* line = m_model.Line(physicalLine);
    if (!line || !EnsureGraphics())
        return nullptr;
    for (const LineCache& entry : m_cache)
    {
        if (entry.line == physicalLine)
            return entry.layout;
    }
    LineCache& cache = m_cache[m_nextCache++ % 96u];
    if (cache.layout)
        cache.layout->Release();
    cache.layout = nullptr;
    cache.line = -1;
    const float width = MaxF(1.0f, static_cast<float>(line->length + 1) * 32.0f);
    if (FAILED(LUI::Application::Current()->DWriteFactory()->CreateTextLayout(
        m_model.Text().CStr() + line->start, static_cast<UINT32>(line->length), m_format,
        width, m_rowHeight, &cache.layout)))
        return nullptr;
    for (int i = 0; i < line->tokenCount; ++i)
    {
        const DesignerCodeToken* token = m_model.Token(line->firstToken + i);
        const DWRITE_TEXT_RANGE range{static_cast<UINT32>(token->start - line->start), static_cast<UINT32>(token->length)};
        cache.layout->SetDrawingEffect(m_brushes[static_cast<int>(token->kind)], range);
    }
    cache.line = physicalLine;
    return cache.layout;
}

void DesignerCodeEditor::EnsureCaretVisible()
{
    const int rowIndex = m_model.LineFromOffset(m_model.Caret());
    m_model.Reveal(m_model.Caret());
    const DesignerCodeLine* line = m_model.Line(rowIndex);
    if (line->visibleRow < m_topRow)
        m_topRow = line->visibleRow;
    if (line->visibleRow >= m_topRow + PageRows())
        m_topRow = line->visibleRow - PageRows() + 1;
    IDWriteTextLayout* layout = Layout(rowIndex);
    if (layout)
    {
        float x = 0, y = 0;
        DWRITE_HIT_TEST_METRICS metrics{};
        layout->HitTestTextPosition(static_cast<UINT32>(Min(line->length, m_model.Caret() - line->start)), FALSE, &x, &y, &metrics);
        
        const float viewport = MaxF(1.0f, Bounds().width - m_gutter - 12.0f);
        if (x < static_cast<float>(m_left))
            m_left = Max(0, static_cast<int>(x) - 12);
        if (x > static_cast<float>(m_left) + viewport)
            m_left = Max(0, static_cast<int>(x - viewport) + 12);
    }
    UpdateScrollBars();
    UpdateCaret();
}

bool DesignerCodeEditor::SetText(const LKT::String& text)
{
    if (text == m_model.Text())
        return true;
    if (!m_model.SetText(text))
        return false;
    ClearLayouts();
    m_topRow = m_left = 0;
    m_preferredX = -1.0f;
    UpdateScrollBars();
    UpdateCaret();
    if (OwningWindow())
        InvalidateVisual();
    return true;
}

void DesignerCodeEditor::Select(int first, int last)
{
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    m_model.Select(first, last < 0 ? static_cast<int>(m_model.Text().Length()) : last);
    m_preferredX = -1.0f;
    EnsureCaretVisible();
    InvalidateVisual();
}

void DesignerCodeEditor::SelectLine(unsigned int line, unsigned int column)
{
    const int index = Min(m_model.LineCount() - 1, Max(0, static_cast<int>(line) - 1));
    const DesignerCodeLine* row = m_model.Line(index);
    const int at = row->start + Min(row->length, Max(0, static_cast<int>(column) - 1));
    Select(at, at);
}

bool DesignerCodeEditor::Format(LKT::String& error)
{
    const LKT::String before = m_model.Text();
    if (!m_model.Format(error))
        return false;
    if (before != m_model.Text())
        Changed();
    return true;
}

void DesignerCodeEditor::FoldAll(bool collapsed)
{
    m_model.FoldAll(collapsed);
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
}

int DesignerCodeEditor::HitLine(LUI::Point point) const
{
    const int row = m_topRow + static_cast<int>((point.y - 3.0f) / m_rowHeight);
    return m_model.PhysicalLine(Max(0, Min(row, m_model.VisibleCount() - 1)));
}

int DesignerCodeEditor::HitOffset(LUI::Point point)
{
    const int physical = HitLine(point);
    const DesignerCodeLine* line = m_model.Line(physical);
    if (!line)
        return 0;
    IDWriteTextLayout* layout = Layout(physical);
    if (!layout)
        return line->start;
    BOOL trailing = FALSE, inside = FALSE;
    DWRITE_HIT_TEST_METRICS hit{};
    layout->HitTestPoint(point.x - m_gutter + static_cast<float>(m_left), m_rowHeight * 0.5f,
        &trailing, &inside, &hit);
    return line->start + static_cast<int>(hit.textPosition + (trailing ? hit.length : 0));
}

void DesignerCodeEditor::MoveCaret(int offset, bool extend)
{
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    m_model.Select(extend ? m_model.Anchor() : offset, offset);
    EnsureCaretVisible();
    InvalidateVisual();
}

void DesignerCodeEditor::MouseSelection(LUI::Point point)
{
    m_dragPoint = point;
    MoveCaret(HitOffset(point), true);
}

bool DesignerCodeEditor::Copy(bool cut)
{
    const LKT::String text = m_model.SelectedText();
    if (text.IsEmpty() || !::OpenClipboard(HostHandle()))
        return false;
    HGLOBAL block = ::GlobalAlloc(GMEM_MOVEABLE, (text.Length() + 1) * sizeof(wchar_t));
    bool success = false;
    if (block)
    {
        void* memory = ::GlobalLock(block);
        if (memory)
        {
            memcpy(memory, text.CStr(), (text.Length() + 1) * sizeof(wchar_t));
            ::GlobalUnlock(block);
            if (::EmptyClipboard() && ::SetClipboardData(CF_UNICODETEXT, block))
            {
                success = true;
                block = nullptr;
                // system owns it now
            }
        }
        if (block)
            ::GlobalFree(block);
    }
    ::CloseClipboard();
    if (success && cut && m_model.ReplaceSelection(L""))
        Changed();
    return success;
}

bool DesignerCodeEditor::Paste()
{
    if (!::OpenClipboard(HostHandle()))
        return false;
    HANDLE handle = ::GetClipboardData(CF_UNICODETEXT);
    LKT::String text;
    bool readable = false;
    if (handle)
    {
        const SIZE_T bytes = ::GlobalSize(handle);
        const wchar_t* data = static_cast<const wchar_t*>(::GlobalLock(handle));
        if (data)
        {
            const SIZE_T capacity = bytes / sizeof(wchar_t);
            SIZE_T length = 0;
            while (length < capacity && length <= 4u * 1024u * 1024u && data[length])
                ++length;
            readable = length < capacity && length <= 4u * 1024u * 1024u;
            if (readable)
                text.Assign(data, length);
            ::GlobalUnlock(handle);
        }
    }
    ::CloseClipboard();
    if (readable && m_model.ReplaceSelection(text))
    {
        Changed();
        return true;
    }
    return false;
}

void DesignerCodeEditor::Execute(unsigned int command)
{
    switch (command)
    {
    case Command::Undo:
        if (m_model.Undo())
        {
            Changed();
        }
        break;
    case Command::Redo:
        if (m_model.Redo())
        {
            Changed();
        }
        break;
    case Command::Copy:
        Copy(false);
        break;
    case Command::Cut:
        Copy(true);
        break;
    case Command::Paste:
        Paste();
        break;
    case Command::Delete:
        if (m_model.Delete(false))
        {
            Changed();
        }
        break;
    case Command::SelectAll:
        Select(0, -1);
        break;
    case Command::Format:
        ::PostMessageW(HostHandle(), FormatMessage, 0, 0);
        break;
    case Command::FoldAll:
        FoldAll(true);
        break;
    case Command::UnfoldAll:
        FoldAll(false);
        break;
    default:
        break;
    }
}

void DesignerCodeEditor::KeyDown(WPARAM key)
{
    const bool control = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
    const bool shift = (::GetKeyState(VK_SHIFT) & 0x8000) != 0;
    if (m_composing)
        return;
    if (control)
    {
        if (key == 'A')
        {
            Execute(Command::SelectAll);
            return;
        }
        if (key == 'C' || key == VK_INSERT)
        {
            Execute(Command::Copy);
            return;
        }
        if (key == 'X')
        {
            Execute(Command::Cut);
            return;
        }
        if (key == 'V')
        {
            Execute(Command::Paste);
            return;
        }
        if (key == 'Z')
        {
            Execute(shift ? Command::Redo : Command::Undo);
            return;
        }
        if (key == 'Y')
        {
            Execute(Command::Redo);
            return;
        }
        if (key == 'F' && shift)
        {
            Execute(Command::Format);
            return;
        }
        if (key == VK_RETURN)
        {
            ::PostMessageW(HostHandle(), ApplyMessage, 0, 0);
            return;
        }
        if (key == VK_TAB)
        {
            if (OwningWindow())
                OwningWindow()->FocusNext(shift);
            return;
        }
    }
    if (shift && key == VK_INSERT)
    {
        Execute(Command::Paste);
        return;
    }
    if (shift && key == VK_DELETE)
    {
        Execute(Command::Cut);
        return;
    }
    if (key == VK_BACK || key == VK_DELETE)
    {
        if (m_model.Delete(key == VK_BACK, control))
        {
            Changed();
        }
        return;
    }
    if (key == VK_RETURN)
    {
        if (m_model.InsertNewLine())
        {
            Changed();
        }
        return;
    }
    if (key == VK_TAB)
    {
        if (m_model.Indent(shift))
        {
            Changed();
        }
        return;
    }
    const int physical = m_model.LineFromOffset(m_model.Caret());
    const DesignerCodeLine* line = m_model.Line(physical);
    if (key == VK_LEFT || key == VK_RIGHT)
    {
        const bool backwards = key == VK_LEFT;
        int offset = m_model.NextPosition(m_model.Caret(), backwards, control);
        if (!shift && m_model.Anchor() != m_model.Caret() && !control)
            offset = backwards ? m_model.SelectionStart() : m_model.SelectionEnd();
        m_preferredX = -1.0f;
        MoveCaret(offset, shift);
        return;
    }
    if (key == VK_HOME || key == VK_END)
    {
        int offset = key == VK_HOME ? line->start : line->start + line->length;
        if (control)
            offset = key == VK_HOME ? 0 : static_cast<int>(m_model.Text().Length());
        m_preferredX = -1.0f;
        MoveCaret(offset, shift);
        return;
    }
    if (key == VK_UP || key == VK_DOWN || key == VK_PRIOR || key == VK_NEXT)
    {
        IDWriteTextLayout* layout = Layout(physical);
        if (!layout)
            return;
        if (m_preferredX < 0)
        {
            float y = 0;
            DWRITE_HIT_TEST_METRICS metrics{};
            layout->HitTestTextPosition(static_cast<UINT32>(Min(line->length, m_model.Caret() - line->start)), FALSE, &m_preferredX, &y, &metrics);
        }
        const int direction = key == VK_UP || key == VK_PRIOR ? -1 : 1;
        const int step = key == VK_PRIOR || key == VK_NEXT ? PageRows() : 1;
        const int target = m_model.PhysicalLine(Max(0, Min(m_model.VisibleCount() - 1, line->visibleRow + direction * step)));
        IDWriteTextLayout* destination = Layout(target);
        if (destination)
        {
            BOOL trailing = FALSE, inside = FALSE;
            DWRITE_HIT_TEST_METRICS metrics{};
            destination->HitTestPoint(m_preferredX, m_rowHeight * 0.5f, &trailing, &inside, &metrics);
            MoveCaret(m_model.Line(target)->start + static_cast<int>(metrics.textPosition + (trailing ? metrics.length : 0)), shift);
        }
    }
}

int DesignerCodeEditor::PageRows() const
{
    return Max(1, static_cast<int>((Bounds().height - 6.0f) / m_rowHeight));
}

void DesignerCodeEditor::UpdateScrollBars()
{
    const int page = PageRows();
    m_topRow = Max(0, Min(m_topRow, m_model.VisibleCount() - page));
    m_vertical.SetMetrics(static_cast<float>(page), static_cast<float>(m_model.VisibleCount()));
    m_vertical.SetOffset(static_cast<float>(m_topRow));
    const float viewport = MaxF(1.0f, Bounds().width - m_gutter - 12.0f);
    const float extent = MaxF(viewport, static_cast<float>(m_model.LongestColumns() + 8) * m_charWidth);
    m_horizontal.SetMetrics(viewport, extent);
    m_horizontal.SetOffset(static_cast<float>(m_left));
    m_left = static_cast<int>(m_horizontal.Offset());
    m_scrollbars.SetBounds(Bounds());
}

void DesignerCodeEditor::SyncScrollOffsets()
{
    m_topRow = static_cast<int>(m_vertical.Offset());
    m_left = static_cast<int>(m_horizontal.Offset());
    UpdateCaret();
    InvalidateVisual();
}

void DesignerCodeEditor::UpdateCaret()
{
    if (!IsFocused())
    {
        m_caretShown = false;
        return;
    }
    const int physical = m_model.LineFromOffset(m_model.Caret());
    const DesignerCodeLine* line = m_model.Line(physical);
    IDWriteTextLayout* layout = Layout(physical);
    if (!line || !layout)
        return;
    FLOAT x = 0, y = 0;
    DWRITE_HIT_TEST_METRICS metrics{};
    layout->HitTestTextPosition(static_cast<UINT32>(Min(line->length, m_model.Caret() - line->start)),
                               FALSE, &x, &y, &metrics);
    m_caretX = m_gutter + x - static_cast<float>(m_left);
    m_caretY = 3.0f + static_cast<float>(line->visibleRow - m_topRow) * m_rowHeight;
    m_caretShown = line->visibleRow >= m_topRow && line->visibleRow < m_topRow + PageRows() &&
                   m_caretX >= m_gutter && m_caretX < Bounds().width && !m_composing;
}

bool DesignerCodeEditor::GetTextInputCaretRect(LUI::Rect& rect) const
{
    if (!IsFocused())
        return false;
    rect = {Bounds().x + m_caretX, Bounds().y + m_caretY, 1.0f, m_rowHeight};
    return true;
}

void DesignerCodeEditor::Changed()
{
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    ClearLayouts();
    m_preferredX = -1;
    EnsureCaretVisible();
    InvalidateVisual();
    // Observer only publishes pending state. Tree replacement is always posted.
    if (m_change)
        m_change(*this, m_changeContext);
}

void DesignerCodeEditor::UndoEdit(bool redo)
{
    Execute(redo ? Command::Redo : Command::Undo);
}

void DesignerCodeEditor::DeleteSelection()
{
    Execute(Command::Delete);
}

void DesignerCodeEditor::OnRender(LUI::RenderContext& context)
{
    if (m_target != context.NativeTarget())
    {
        DiscardGraphics();
        m_target = context.NativeTarget();
        if (m_target)
            m_target->AddRef();
    }
    if (!EnsureGraphics())
        return;
    m_dpi = OwningWindow() ? OwningWindow()->Dpi() : 96u;
    UpdateCaret();
    const float width = Bounds().width, height = Bounds().height;
    context.PushTransform(D2D1::Matrix3x2F::Translation(Bounds().x, Bounds().y));
    m_target->FillRectangle(D2D1::RectF(0, 0, m_gutter - 4, height), m_brushes[12]);
    const int caretLine = m_model.LineFromOffset(m_model.Caret());
    const float originX = m_gutter - static_cast<float>(m_left);
    const int last = Min(m_model.VisibleCount(), m_topRow + PageRows() + 2);
    for (int visible = m_topRow; visible < last; ++visible)
    {
        const int physical = m_model.PhysicalLine(visible);
        const DesignerCodeLine* line = m_model.Line(physical);
        const float y = 3.0f + static_cast<float>(visible - m_topRow) * m_rowHeight;
        if (physical == caretLine)
            m_target->FillRectangle(D2D1::RectF(m_gutter, y, width, y + m_rowHeight), m_brushes[11]);
        wchar_t number[24]{};
        swprintf_s(number, 24, L"%d", physical + 1);
        m_target->DrawTextW(number, static_cast<UINT32>(wcslen(number)), m_format,
            D2D1::RectF(6.0f, y, m_gutter - 22.0f, y + m_rowHeight), m_brushes[13]);
        const DesignerCodeScope* folded = m_model.Scope(line->fold);
        if (folded)
        {
            const float x = m_gutter - 16.0f;
            const float mid = y + 9.0f;
            if (folded->collapsed)
            {
                m_target->DrawLine(D2D1::Point2F(x - 2, mid - 4), D2D1::Point2F(x + 2, mid), m_brushes[3], 1.4f);
                m_target->DrawLine(D2D1::Point2F(x + 2, mid), D2D1::Point2F(x - 2, mid + 4), m_brushes[3], 1.4f);
            }
            else
            {
                m_target->DrawLine(D2D1::Point2F(x - 4, mid - 2), D2D1::Point2F(x, mid + 2), m_brushes[13], 1.4f);
                m_target->DrawLine(D2D1::Point2F(x, mid + 2), D2D1::Point2F(x + 4, mid - 2), m_brushes[13], 1.4f);
            }
        }
        IDWriteTextLayout* layout = Layout(physical);
        if (!layout)
            continue;
        m_target->PushAxisAlignedClip(D2D1::RectF(m_gutter, 0, width, height), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        int scopeIndex = line->scope;
        while (scopeIndex >= 0)
        {
            const DesignerCodeScope* scope = m_model.Scope(scopeIndex);
            int level = 0;
            for (int ancestor = scope->parent; ancestor >= 0; ancestor = m_model.Scope(ancestor)->parent)
                ++level;
            const float x = originX + static_cast<float>(scope->column) * m_charWidth + 0.5f;
            m_target->DrawLine(D2D1::Point2F(x, y), D2D1::Point2F(x, y + m_rowHeight), m_brushes[14 + level % 6], 1.0f, m_dash);
            scopeIndex = scope->parent;
        }
        const int selectedStart = Max(m_model.SelectionStart(), line->start);
        const int selectedEnd = Min(m_model.SelectionEnd(), line->start + line->length);
        if (selectedEnd > selectedStart)
        {
            UINT32 count = 0;
            layout->HitTestTextRange(static_cast<UINT32>(selectedStart - line->start),
                static_cast<UINT32>(selectedEnd - selectedStart), originX, y, nullptr, 0, &count);
            if (count)
            {
                DWRITE_HIT_TEST_METRICS* boxes = new DWRITE_HIT_TEST_METRICS[count];
                if (SUCCEEDED(layout->HitTestTextRange(static_cast<UINT32>(selectedStart - line->start),
                    static_cast<UINT32>(selectedEnd - selectedStart), originX, y, boxes, count, &count)))
                {
                    for (UINT32 i = 0; i < count; ++i)
                        m_target->FillRectangle(D2D1::RectF(boxes[i].left, y, boxes[i].left + boxes[i].width, y + m_rowHeight), m_brushes[10]);
                }
                delete[] boxes;
            }
        }
        m_target->DrawTextLayout(D2D1::Point2F(originX, y), layout, m_brushes[0]);
        if (folded && folded->collapsed)
        {
            DWRITE_TEXT_METRICS metrics{};
            layout->GetMetrics(&metrics);
            wchar_t note[48]{};
            swprintf_s(note, 48, L"  ... [%d lines]", folded->hideEndLine - folded->startLine);
            m_target->DrawTextW(note, static_cast<UINT32>(wcslen(note)), m_format,
                D2D1::RectF(originX + metrics.widthIncludingTrailingWhitespace, y, width, y + m_rowHeight), m_brushes[3]);
        }
        if (physical == caretLine && !m_composition.IsEmpty())
        {
            float x = 0, py = 0;
            DWRITE_HIT_TEST_METRICS hit{};
            layout->HitTestTextPosition(static_cast<UINT32>(Min(line->length, m_model.Caret() - line->start)), FALSE, &x, &py, &hit);
            const float end = originX + x + static_cast<float>(m_composition.Length()) * m_charWidth * 2.0f;
            m_target->FillRectangle(D2D1::RectF(originX + x, y, end, y + m_rowHeight), m_brushes[11]);
            m_target->DrawTextW(m_composition.CStr(), static_cast<UINT32>(m_composition.Length()), m_format,
                D2D1::RectF(originX + x, y, width, y + m_rowHeight), m_brushes[3]);
            m_target->DrawLine(D2D1::Point2F(originX + x, y + m_rowHeight - 2), D2D1::Point2F(end, y + m_rowHeight - 2), m_brushes[3], 1.0f);
        }
        m_target->PopAxisAlignedClip();
    }
    if (m_caretCreated && m_caretShown && m_caretOn && !m_composing && IsFocused())
    {
        const float x = floorf(m_caretX * static_cast<float>(m_dpi) / 96.0f) * 96.0f / static_cast<float>(m_dpi);
        m_target->FillRectangle(D2D1::RectF(x, m_caretY + 1.0f, x + 96.0f / static_cast<float>(m_dpi), m_caretY + m_rowHeight - 2.0f), m_brushes[0]);
    }
    context.PopTransform();
    m_scrollbars.Draw(context, LUI::Color::FromArgb(90, 90, 90, 90), LUI::Color::FromArgb(200, 160, 160, 160));
}

void DesignerCodeEditor::OnPointerWithinChanged(bool value)
{
    m_scrollbars.SetPointerWithin(value);
    InvalidateVisual();
}

LUI::CursorKind DesignerCodeEditor::QueryCursor(LUI::Point point) const noexcept
{
    if (m_scrollbars.IsInteractiveAt(point) || m_scrollbars.IsDragging())
        return LUI::CursorKind::Hand;
    return point.x < Bounds().x + m_gutter ? LUI::CursorKind::Arrow : LUI::CursorKind::IBeam;
}

void DesignerCodeEditor::OnMouseDown(LUI::MouseEventArgs& args)
{
    if (m_scrollbars.OnMouseDown(args.position))
    {
        SyncScrollOffsets();
        args.handled = true;
        return;
    }
    const LUI::Point point = Local(args.position);
    const int row = HitLine(point);
    if (point.x >= m_gutter - 26.0f && point.x < m_gutter - 4.0f)
    {
        if (m_model.ToggleFold(row))
        {
            UpdateScrollBars();
            UpdateCaret();
            InvalidateVisual();
        }
    }
    else if (point.x < m_gutter - 26.0f)
    {
        const DesignerCodeLine* line = m_model.Line(row);
        if (line)
            Select(line->start, line->start + line->length);
    }
    else
    {
        m_preferredX = -1.0f;
        MoveCaret(HitOffset(point), (::GetKeyState(VK_SHIFT) & 0x8000) != 0);
        m_dragging = true;
        m_dragPoint = point;
    }
    args.handled = true;
}

void DesignerCodeEditor::OnMouseMove(LUI::MouseEventArgs& args)
{
    if (m_scrollbars.IsDragging())
    {
        m_scrollbars.OnMouseMove(args.position);
        SyncScrollOffsets();
    }
    else if (m_dragging && args.leftButtonDown)
        MouseSelection(Local(args.position));
    args.handled = true;
}

void DesignerCodeEditor::OnMouseUp(LUI::MouseEventArgs& args)
{
    if (m_dragging)
        MouseSelection(Local(args.position));
    m_dragging = false;
    m_scrollbars.OnMouseUp();
    args.handled = true;
}

void DesignerCodeEditor::OnMouseCaptureLost()
{
    m_dragging = false;
    m_scrollbars.OnMouseUp();
}

void DesignerCodeEditor::OnMouseDoubleClick(LUI::MouseEventArgs& args)
{
    const LUI::Point point = Local(args.position);
    if (point.x < m_gutter || m_scrollbars.IsInteractiveAt(args.position))
        return;
    const int at = HitOffset(point), length = static_cast<int>(m_model.Text().Length());
    int first = at, last = at;
    while (first > 0 && (iswalnum(m_model.Text().CStr()[first - 1]) || m_model.Text().CStr()[first - 1] == L'_'))
        --first;
    while (last < length && (iswalnum(m_model.Text().CStr()[last]) || m_model.Text().CStr()[last] == L'_'))
        ++last;
    Select(first, last);
    m_dragging = false;
    args.handled = true;
}

void DesignerCodeEditor::OnMouseWheel(LUI::MouseWheelEventArgs& args)
{
    if (::GetKeyState(VK_SHIFT) & 0x8000)
        m_left -= args.delta / 2;
    else
        m_topRow -= args.delta * 3 / WHEEL_DELTA;
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
    args.handled = true;
}

void DesignerCodeEditor::OnPreviewKeyDown(LUI::KeyEventArgs& args)
{
    if (OwningWindow() && OwningWindow()->HasPopup())
        return;
        // menu navigation wins; it must not move the editor caret
    const unsigned int key = args.virtualKey;
    const bool editing = key == VK_TAB || key == VK_RETURN || key == VK_BACK || key == VK_DELETE ||
                         key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN ||
                         key == VK_HOME || key == VK_END || key == VK_PRIOR || key == VK_NEXT ||
                         (args.control && (key == 'A' || key == 'C' || key == 'X' || key == 'V' ||
                                           key == 'Z' || key == 'Y' || key == VK_INSERT ||
                                           (args.shift && key == 'F'))) || (args.shift && key == VK_INSERT);
    if (editing && !args.alt)
    {
        KeyDown(key);
        args.handled = true;
    }
}

void DesignerCodeEditor::OnKeyDown(LUI::KeyEventArgs& args)
{
    if (args.virtualKey == VK_ESCAPE && m_dragging)
    {
        OnMouseCaptureLost();
        args.handled = true;
    }
}

void DesignerCodeEditor::OnTextInput(LUI::TextInputEventArgs& args)
{
    if ((::GetKeyState(VK_CONTROL) & 0x8000) || args.character < 32 || args.character == 127 || m_composing)
        return;
    const wchar_t ch = args.character;
    if (ch >= 0xD800 && ch <= 0xDBFF)
        m_highSurrogate = ch;
    else
    {
        LKT::String text;
        if (m_highSurrogate && ch >= 0xDC00 && ch <= 0xDFFF)
            text.Append(m_highSurrogate);
        m_highSurrogate = 0;
        if (!(ch >= 0xDC00 && ch <= 0xDFFF) || !text.IsEmpty())
        {
            text.Append(ch);
            if (m_model.ReplaceSelection(text))
                Changed();
        }
    }
    args.handled = true;
}

void DesignerCodeEditor::OnImeComposition(LUI::ImeCompositionEventArgs& args)
{
    if (args.committed)
    {
        m_composition.Clear();
        m_composing = false;
        if (!args.text.IsEmpty() && m_model.ReplaceSelection(args.text))
            Changed();
    }
    else
    {
        m_composition = args.text;
        m_composing = !args.text.IsEmpty();
    }
    UpdateCaret();
    InvalidateVisual();
    args.handled = true;
}

void DesignerCodeEditor::OnGotFocus(LUI::FocusEventArgs&)
{
    m_caretCreated = true;
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    EnsureCaretVisible();
    InvalidateVisual();
}

void DesignerCodeEditor::OnLostFocus(LUI::FocusEventArgs&)
{
    m_caretCreated = m_caretShown = false;
    m_dragging = false;
    m_highSurrogate = 0;
    m_composing = false;
    m_composition.Clear();
    InvalidateVisual();
}

void DesignerCodeEditor::OnMasterAnimationTick(unsigned long long now)
{
    Tick(static_cast<ULONGLONG>(now));
}

void DesignerCodeEditor::Tick(ULONGLONG now)
{
    if (!WasRenderedInCurrentWindowPass())
        return;
    if (IsFocused() && m_caretShown && !m_composing && now >= m_nextBlink)
    {
        m_caretOn = !m_caretOn;
        m_nextBlink = now + 500;
        InvalidateAnimationVisual();
    }
    if (!m_dragging || now - m_lastDragTick < 40)
        return;
    m_lastDragTick = now;
    if (m_dragPoint.y < 0 || m_dragPoint.y >= Bounds().height)
    {
        m_topRow += m_dragPoint.y < 0 ? -1 : 1;
        UpdateScrollBars();
        MouseSelection(m_dragPoint);
    }
}

void DesignerCodeEditor::MenuCommand(unsigned int id, void* context)
{
    static_cast<DesignerCodeEditor*>(context)->Execute(id);
}

void DesignerCodeEditor::OnContextMenu(LUI::ContextMenuEventArgs& args)
{
    if (!OwningWindow())
        return;
    const bool selection = m_model.Anchor() != m_model.Caret();
    LUI::PopupMenu menu;
    menu.AddItem(Command::Undo, L"撤销", L"Left", L"Ctrl+Z", m_model.CanUndo());
    menu.AddItem(Command::Redo, L"重做", L"Right", L"Ctrl+Y", m_model.CanRedo());
    menu.AddSeparator();
    menu.AddItem(Command::Cut, L"剪切", L"", L"Ctrl+X", selection);
    menu.AddItem(Command::Copy, L"复制", L"Copy", L"Ctrl+C", selection);
    menu.AddItem(Command::Paste, L"粘贴", L"", L"Ctrl+V", ::IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE);
    menu.AddItem(Command::SelectAll, L"全选", L"Check", L"Ctrl+A");
    menu.AddSeparator();
    menu.AddItem(Command::Format, L"格式化 XAML", L"ControlTextBox", L"Ctrl+Shift+F");
    menu.AddItem(Command::FoldAll, L"全部折叠", L"Up");
    menu.AddItem(Command::UnfoldAll, L"全部展开", L"Down");
    LUI::Point origin = args.keyboard ? LUI::Point{Bounds().x + m_caretX, Bounds().y + m_caretY + m_rowHeight} : args.position;
    args.handled = menu.Show(*OwningWindow(), origin, MenuCommand, this, this, true);
}
