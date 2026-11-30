#include <LumaUI/UI/CodeEditor.h>
#include <LumaUI/Core/Application.h>
#include <d2d1helper.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/UI/PopupMenu.h>
#include <wchar.h>
#include <wctype.h>
#include <math.h>
#include <string.h>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "dwrite.lib")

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
    enum BrushIndex
    {
        SelectionBrush = 14, CurrentRowBrush, GutterBrush, LineNumberBrush, GuideBrush
    };
    const unsigned int DarkSyntax[14] = {
        0xD4D4D4, 0xA0A0A0, 0x569CD6, 0x9CDCFE, 0xCE9178,
        0x6A9955, 0xCE9178, 0xC586C0, 0xC586C0, 0xD7BA7D,
        0x569CD6, 0xB5CEA8, 0x4EC9B0, 0xD4D4D4
    };
    const unsigned int LightSyntax[14] = {
        0x24292E, 0x59636E, 0x0550AE, 0x953800, 0x0A3069,
        0x317831, 0x0A3069, 0x8250DF, 0x8250DF, 0x7D4E00,
        0x8250DF, 0x0550AE, 0x116329, 0x24292E
    };
    const unsigned int DarkGuides[6] = {0xD7BA7D, 0xC586C0, 0x4EC9B0, 0x569CD6, 0xD16969, 0xB5CEA8};
    const unsigned int LightGuides[6] = {0x7D4E00, 0x8250DF, 0x116329, 0x0550AE, 0xA40E26, 0x4D6812};
    LUI::Color Rgb(unsigned int value)
    {
        return LUI::Color::FromRgb(static_cast<unsigned char>(value >> 16),
            static_cast<unsigned char>(value >> 8), static_cast<unsigned char>(value));
    }
    D2D1_COLOR_F NativeColor(const LUI::Color& value)
    {
        return {value.r, value.g, value.b, value.a};
    }
    bool EqualColor(const LUI::Color& first, const LUI::Color& second)
    {
        return first.r == second.r && first.g == second.g && first.b == second.b && first.a == second.a;
    }

}


namespace LUI
{
CodeEditor::CodeEditor()
{
    SetFocusable(true);
    SetClipToBounds(true);
    m_cornerRadius = 4.0f;
    m_foreground = Color::FromRgb(212, 212, 212);
    SetBorderEnabled(true);
    SetBorderThickness(1.0f);
    SetFocusBorderThickness(2.0f);
    m_scrollbars.SetStates(&m_horizontal, &m_vertical);
}

CodeEditor::~CodeEditor()
{
    if (OwningWindow())
    {
        OwningWindow()->DetachPopupOwner(this);
        OwningWindow()->UnregisterAnimationClient(this);
    }
    DiscardGraphics();
}

void CodeEditor::AttachToWindow(LUI::Window* window)
{
    if (!CheckAccess())
        return;
    if (OwningWindow() == window)
        return;
    if (OwningWindow())
    {
        OwningWindow()->DetachPopupOwner(this);
        OwningWindow()->UnregisterAnimationClient(this);
    }
    m_composition.Clear();
    m_composing = false;
    m_highSurrogate = 0;
    OnMouseCaptureLost();
    DiscardGraphics();
    LUI::Control::AttachToWindow(window);
    if (window)
        window->RegisterAnimationClient(this);
}

void CodeEditor::SetChangedHandler(ChangedHandler handler, void* context)
{
    if (!CheckAccess())
        return;
    m_change = handler;
    m_changeContext = context;
}

void CodeEditor::SetInputProxy(UIElement* owner)
{
    if (!CheckAccess())
        return;
    m_inputProxy = owner;
    SetFocusable(owner == nullptr && m_enabled);
    InvalidateVisual();
}

UIElement* CodeEditor::InputOwner() const noexcept
{
    return m_inputProxy ? m_inputProxy : const_cast<CodeEditor*>(this);
}

bool CodeEditor::HasEditorFocus() const noexcept
{
    return IsInputEnabled() && (m_inputProxy ? m_inputProxy->IsFocused() : IsFocused());
}

bool CodeEditor::IsInputEnabled() const noexcept
{
    return m_enabled && (!m_inputProxy || m_inputProxy->IsInputEnabled());
}

bool CodeEditor::CanModify() const noexcept
{
    return CheckAccess() && IsInputEnabled() && !m_readOnly && !m_composing;
}

void CodeEditor::ResolveAppearanceState(ControlAppearanceState& state) const noexcept
{
    Control::ResolveAppearanceState(state);
    if (m_inputProxy)
    {
        // The containing TextBox owns its Back and border. Its alpha never
        // changes syntax text, selection, line numbers or other foregrounds.
        state.backVisible = false;
        state.borderVisible = false;
    }
    else if (!HasExplicitBackColor() && !BackBrush())
    {
        state.backVisible = true;
        state.useBackBrush = false;
        state.backColor = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(30, 30, 30));
    }
}

void CodeEditor::SetLanguage(CodeLanguage value)
{
    if (!CheckAccess() || value == m_model.Language())
        return;
    m_model.SetLanguage(value);
    m_lastFormatError.Clear();
    ClearLayouts();
    if (!m_foldingEnabled)
        m_model.FoldAll(false);
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
    NotifyPropertyChanged(L"Language");
}

void CodeEditor::SetTabSize(int value)
{
    if (!CheckAccess())
        return;
    const int previous = m_model.TabSize();
    m_model.SetTabSize(value);
    if (m_model.TabSize() == previous)
        return;
    DiscardGraphics();
    UpdateScrollBars();
    InvalidateVisual();
    NotifyPropertyChanged(L"TabSize");
}

void CodeEditor::SetMaxLength(int value)
{
    if (!CheckAccess())
        return;
    m_model.SetMaxLength(value);
}

void CodeEditor::SetFontSize(float value)
{
    if (!CheckAccess())
        return;
    if (!(value >= 6.0f))
        value = 6.0f;
    if (value > 96.0f)
        value = 96.0f;
    if (m_fontSize == value)
        return;
    m_fontSize = value;
    m_rowHeight = value * 1.6f;
    m_charWidth = value * 0.61f;
    DiscardGraphics();
    UpdateGutter();
    UpdateScrollBars();
    InvalidateLayout();
    InvalidateVisual();
    NotifyPropertyChanged(L"FontSize");
}

void CodeEditor::SetFontFamily(const LKT::String& value)
{
    if (!CheckAccess() || value.IsEmpty() || value == m_fontFamily)
        return;
    m_fontFamily = value;
    DiscardGraphics();
    InvalidateLayout();
    InvalidateVisual();
    NotifyPropertyChanged(L"FontFamily");
}

void CodeEditor::SetReadOnly(bool value)
{
    if (!CheckAccess() || value == m_readOnly)
        return;
    m_readOnly = value;
    if (value)
    {
        m_composing = false;
        m_composition.Clear();
        m_highSurrogate = 0;
    }
    UpdateCaret();
    InvalidateVisual();
    NotifyPropertyChanged(L"IsReadOnly");
}

void CodeEditor::SetEnabled(bool value)
{
    if (!CheckAccess() || value == m_enabled)
        return;
    m_enabled = value;
    SetFocusable(value && !m_inputProxy);
    if (!value)
    {
        m_composing = false;
        m_composition.Clear();
        m_highSurrogate = 0;
        OnMouseCaptureLost();
        if (OwningWindow())
            OwningWindow()->DetachPopupOwner(InputOwner());
    }
    UpdateCaret();
    InvalidateVisual();
    NotifyPropertyChanged(L"IsEnabled");
}

void CodeEditor::SetShowLineNumbers(bool value)
{
    if (!CheckAccess() || value == m_showLineNumbers)
        return;
    m_showLineNumbers = value;
    UpdateGutter();
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
    NotifyPropertyChanged(L"ShowLineNumbers");
}

void CodeEditor::SetFoldingEnabled(bool value)
{
    if (!CheckAccess() || value == m_foldingEnabled)
        return;
    m_foldingEnabled = value;
    if (!value)
        m_model.FoldAll(false);
    UpdateGutter();
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
    NotifyPropertyChanged(L"FoldingEnabled");
}

void CodeEditor::SetSyntaxHighlighting(bool value)
{
    if (!CheckAccess() || value == m_syntaxHighlighting)
        return;
    m_syntaxHighlighting = value;
    ClearLayouts();
    InvalidateVisual();
    NotifyPropertyChanged(L"SyntaxHighlighting");
}

void CodeEditor::SetContextMenuEnabled(bool value)
{
    if (!CheckAccess())
        return;
    m_contextMenuEnabled = value;
    if (!value && OwningWindow())
        OwningWindow()->DetachPopupOwner(InputOwner());
}

void CodeEditor::ClearUndoHistory()
{
    if (CheckAccess())
        m_model.ClearUndoHistory();
}

LUI::Size CodeEditor::MeasureOverride(const LUI::Size& available)
{
    const float width = available.width > 0.0f && available.width < 100000.0f ? available.width : 320.0f;
    return {width, 160.0f};
}

void CodeEditor::ArrangeOverride(const LUI::Size&)
{
    UpdateScrollBars();
    UpdateCaret();
}

bool CodeEditor::EnsureGraphics()
{
    if (m_target && m_format)
        return true;
    LUI::Application* app = LUI::Application::Current();
    if (!m_target || !app || !app->DWriteFactory() || !app->D2DFactory())
        return false;
    if (FAILED(app->DWriteFactory()->CreateTextFormat(m_fontFamily.CStr(), nullptr, DWRITE_FONT_WEIGHT_NORMAL,
        DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, m_fontSize, L"en-us", &m_format)))
    {
        DiscardGraphics();
        return false;
    }
    m_format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    m_format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    m_format->SetIncrementalTabStop(m_charWidth * static_cast<float>(m_model.TabSize()));
    for (int i = 0; i < 24; ++i)
    {
        if (FAILED(m_target->CreateSolidColorBrush(D2D1::ColorF(0u), &m_brushes[i])))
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
    if (SUCCEEDED(app->DWriteFactory()->CreateTextLayout(L"M", 1, m_format, 1000.0f, 1000.0f, &measure)))
    {
        DWRITE_TEXT_METRICS metrics{};
        if (SUCCEEDED(measure->GetMetrics(&metrics)))
        {
            m_charWidth = MaxF(1.0f, metrics.widthIncludingTrailingWhitespace);
            m_rowHeight = MaxF(m_fontSize * 1.6f, metrics.height + 4.0f);
        }
        measure->Release();
        m_format->SetIncrementalTabStop(m_charWidth * static_cast<float>(m_model.TabSize()));
    }
    UpdateGutter();
    RefreshPalette();
    return true;
}

void CodeEditor::RefreshPalette()
{
    if (!m_target || !m_format)
        return;
    const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(30, 30, 30));
    const bool light = surface.r * 0.2126f + surface.g * 0.7152f + surface.b * 0.0722f > 0.5f;
    const unsigned int* syntax = light ? LightSyntax : DarkSyntax;
    Color colors[24]{};
    for (int i = 0; i < 14; ++i)
        colors[i] = Rgb(syntax[i]);
    colors[0] = EffectiveForeground();
    if (const Control* proxy = dynamic_cast<const Control*>(m_inputProxy))
        colors[0] = proxy->EffectiveForeground();
    colors[13] = colors[0];
    const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Rgb(light ? 0x59636E : 0x858585));
    if (!IsInputEnabled())
    {
        for (int i = 0; i < 14; ++i)
            colors[i] = muted;
    }
    colors[SelectionBrush] = ResolveThemeColor(ThemeColorRole::Selection, Rgb(light ? 0xC9DFFD : 0x264F78));
    colors[CurrentRowBrush] = ResolveThemeColor(ThemeColorRole::SurfaceHover, Rgb(light ? 0xEFF2F5 : 0x252526));
    colors[CurrentRowBrush].a *= HasEditorFocus() ? 0.55f : 0.25f;
    colors[GutterBrush] = ResolveThemeColor(ThemeColorRole::WindowBack, Rgb(light ? 0xF5F5F5 : 0x202020));
    colors[GutterBrush].a *= 0.65f;
    colors[LineNumberBrush] = muted;
    for (int i = 0; i < 6; ++i)
    {
        colors[GuideBrush + i] = Rgb(light ? LightGuides[i] : DarkGuides[i]);
        colors[GuideBrush + i].a = 0.5f;
    }
    for (int i = 0; i < 24; ++i)
    {
        if (m_brushes[i] && (!m_paletteReady || !EqualColor(colors[i], m_palette[i])))
            m_brushes[i]->SetColor(NativeColor(colors[i]));
        m_palette[i] = colors[i];
    }
    m_paletteReady = true;
}

void CodeEditor::UpdateGutter()
{
    int digits = 1;
    for (int count = m_model.LineCount(); count >= 10; count /= 10)
        ++digits;
    const float numberWidth = m_showLineNumbers ? MaxF(3.0f, static_cast<float>(digits)) * m_charWidth + 12.0f : 0.0f;
    m_gutter = 6.0f + numberWidth + (m_foldingEnabled ? 22.0f : 0.0f);
}

void CodeEditor::ClearLayouts()
{
    for (LineCache& entry : m_cache)
    {
        if (entry.layout)
            entry.layout->Release();
        entry.layout = nullptr;
        entry.line = -1;
    }
}

void CodeEditor::DiscardGraphics()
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
    m_paletteReady = false;
}

IDWriteTextLayout* CodeEditor::Layout(int physicalLine)
{
    const CodeLine* line = m_model.Line(physicalLine);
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
    const float width = MaxF(1.0f, static_cast<float>(line->length + 1) * MaxF(32.0f, m_fontSize * 2.0f));
    if (FAILED(LUI::Application::Current()->DWriteFactory()->CreateTextLayout(
        m_model.Text().CStr() + line->start, static_cast<UINT32>(line->length), m_format,
        width, m_rowHeight, &cache.layout)))
        return nullptr;
    if (m_syntaxHighlighting)
    {
        for (int i = 0; i < line->tokenCount; ++i)
        {
            const CodeToken* token = m_model.Token(line->firstToken + i);
            if (!token)
                continue;
            const int first = Max(token->start, line->start);
            const int last = Min(token->start + token->length, line->start + line->length);
            const int kind = static_cast<int>(token->kind);
            if (last <= first || kind < 0 || kind >= 14)
                continue;
            const DWRITE_TEXT_RANGE range{static_cast<UINT32>(first - line->start), static_cast<UINT32>(last - first)};
            cache.layout->SetDrawingEffect(m_brushes[kind], range);
        }
    }
    cache.line = physicalLine;
    return cache.layout;
}

void CodeEditor::EnsureCaretVisible()
{
    const int rowIndex = m_model.LineFromOffset(m_model.Caret());
    m_model.Reveal(m_model.Caret());
    const CodeLine* line = m_model.Line(rowIndex);
    if (!line)
        return;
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

bool CodeEditor::SetText(const LKT::String& text)
{
    if (!CheckAccess())
        return false;
    if (text == m_model.Text())
        return true;
    if (!m_model.SetText(text))
        return false;
    m_composition.Clear();
    m_composing = false;
    m_highSurrogate = 0;
    m_lastFormatError.Clear();
    ClearLayouts();
    m_topRow = m_left = 0;
    m_preferredX = -1.0f;
    UpdateGutter();
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
    // Assignment is deliberately silent; TextBox publishes its own Text notification.
    return true;
}

void CodeEditor::Select(int first, int last)
{
    if (!CheckAccess())
        return;
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    m_model.Select(first, last < 0 ? static_cast<int>(m_model.Text().Length()) : last);
    m_preferredX = -1.0f;
    EnsureCaretVisible();
    InvalidateVisual();
}

void CodeEditor::SelectLine(unsigned int line, unsigned int column)
{
    const int index = Min(m_model.LineCount() - 1, Max(0, static_cast<int>(line) - 1));
    const CodeLine* row = m_model.Line(index);
    const int at = row->start + Min(row->length, Max(0, static_cast<int>(column) - 1));
    Select(at, at);
}

bool CodeEditor::Format(LKT::String& error)
{
    error.Clear();
    if (!CheckAccess())
    {
        error = L"Code editing must run on the owning UI thread.";
        return false;
    }
    if (!CanModify())
    {
        error = L"The editor is read-only, disabled or composing text.";
        m_lastFormatError = error;
        InputOwner()->NotifyPropertyChanged(L"CodeFormatError");
        return false;
    }
    const LKT::String before = m_model.Text();
    const bool success = m_model.Format(error);
    m_lastFormatError = error;
    if (!success)
    {
        InputOwner()->NotifyPropertyChanged(L"CodeFormatError");
        return false;
    }
    if (before != m_model.Text())
        Changed();
    else
        InputOwner()->NotifyPropertyChanged(L"CodeFormatError");
    return true;
}

void CodeEditor::FoldAll(bool collapsed)
{
    if (!CheckAccess() || !IsInputEnabled() || (collapsed && !m_foldingEnabled))
        return;
    m_model.FoldAll(collapsed);
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
}

bool CodeEditor::ToggleFold(int line)
{
    if (!CheckAccess() || !IsInputEnabled() || !m_foldingEnabled || !m_model.ToggleFold(line))
        return false;
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
    return true;
}

bool CodeEditor::InsertText(const LKT::String& text)
{
    if (!CanModify() || !m_model.ReplaceSelection(text))
        return false;
    Changed();
    return true;
}

bool CodeEditor::Undo()
{
    if (!CanModify() || !m_model.Undo())
        return false;
    Changed();
    return true;
}

bool CodeEditor::Redo()
{
    if (!CanModify() || !m_model.Redo())
        return false;
    Changed();
    return true;
}

int CodeEditor::HitLine(LUI::Point point) const
{
    const int row = m_topRow + static_cast<int>((point.y - 3.0f) / m_rowHeight);
    return m_model.PhysicalLine(Max(0, Min(row, m_model.VisibleCount() - 1)));
}

int CodeEditor::HitOffset(LUI::Point point)
{
    const int physical = HitLine(point);
    const CodeLine* line = m_model.Line(physical);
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

void CodeEditor::MoveCaret(int offset, bool extend)
{
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    m_model.Select(extend ? m_model.Anchor() : offset, offset);
    EnsureCaretVisible();
    InvalidateVisual();
}

void CodeEditor::MouseSelection(LUI::Point point)
{
    m_dragPoint = point;
    MoveCaret(HitOffset(point), true);
}

bool CodeEditor::Copy(bool cut)
{
    if (!CheckAccess() || !IsInputEnabled() || m_composing || (cut && !CanModify()))
        return false;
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

bool CodeEditor::Paste()
{
    if (!CanModify())
        return false;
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

void CodeEditor::Execute(unsigned int command)
{
    if (!CheckAccess() || !IsInputEnabled())
        return;
    switch (command)
    {
    case Command::Undo:
        Undo();
        break;
    case Command::Redo:
        Redo();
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
        DeleteSelection();
        break;
    case Command::SelectAll:
        Select(0, -1);
        break;
    case Command::Format:
        {
            LKT::String error;
            Format(error);
        }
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

void CodeEditor::KeyDown(unsigned int key, bool control, bool shift)
{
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
            return;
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
        if (CanModify() && m_model.Delete(key == VK_BACK, control))
        {
            Changed();
        }
        return;
    }
    if (key == VK_RETURN)
    {
        if (CanModify() && m_model.InsertNewLine())
        {
            Changed();
        }
        return;
    }
    if (key == VK_TAB)
    {
        if (m_readOnly)
        {
            if (OwningWindow())
                OwningWindow()->FocusNext(shift);
            return;
        }
        if (CanModify() && m_model.Indent(shift))
        {
            Changed();
        }
        return;
    }
    const int physical = m_model.LineFromOffset(m_model.Caret());
    const CodeLine* line = m_model.Line(physical);
    if (!line)
        return;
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

int CodeEditor::PageRows() const
{
    return Max(1, static_cast<int>((Bounds().height - 6.0f) / m_rowHeight));
}

void CodeEditor::UpdateScrollBars()
{
    const int page = PageRows();
    m_topRow = Max(0, Min(m_topRow, m_model.VisibleCount() - page));
    m_vertical.SetMetrics(static_cast<float>(page), static_cast<float>(m_model.VisibleCount()));
    m_vertical.SetOffset(static_cast<float>(m_topRow));
    const float viewport = MaxF(1.0f, Bounds().width - m_gutter - 12.0f);
    // Fallback glyphs (for example CJK) can be wider than the Latin monospace cell.
    const float extent = MaxF(viewport, static_cast<float>(m_model.LongestColumns() + 8) * MaxF(m_charWidth, m_fontSize));
    m_horizontal.SetMetrics(viewport, extent);
    m_horizontal.SetOffset(static_cast<float>(m_left));
    m_left = static_cast<int>(m_horizontal.Offset());
    m_scrollbars.SetBounds(Bounds());
}

void CodeEditor::SyncScrollOffsets()
{
    m_topRow = static_cast<int>(m_vertical.Offset());
    m_left = static_cast<int>(m_horizontal.Offset());
    UpdateCaret();
    InvalidateVisual();
}

void CodeEditor::UpdateCaret()
{
    if (!HasEditorFocus())
    {
        m_caretShown = false;
        return;
    }
    const int physical = m_model.LineFromOffset(m_model.Caret());
    const CodeLine* line = m_model.Line(physical);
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

bool CodeEditor::GetTextInputCaretRect(LUI::Rect& rect) const
{
    if (!HasEditorFocus())
        return false;
    rect = {Bounds().x + m_caretX, Bounds().y + m_caretY, 1.0f, m_rowHeight};
    return true;
}

void CodeEditor::Changed()
{
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    m_lastFormatError.Clear();
    ClearLayouts();
    m_preferredX = -1.0f;
    UpdateGutter();
    if (!m_foldingEnabled)
        m_model.FoldAll(false);
    EnsureCaretVisible();
    InvalidateVisual();
    NotifyPropertyChanged(L"Text");
    if (m_change)
        m_change(*this, m_changeContext);
}



bool CodeEditor::DeleteSelection()
{
    if (!CanModify() || SelectionLength() == 0 || !m_model.ReplaceSelection(L""))
        return false;
    Changed();
    return true;
}

void CodeEditor::OnRender(LUI::RenderContext& context)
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
    RefreshPalette();
    m_dpi = OwningWindow() ? OwningWindow()->Dpi() : 96u;
    if (!m_dpi)
        m_dpi = 96u;
    UpdateScrollBars();
    UpdateCaret();
    const float width = Bounds().width, height = Bounds().height;
    context.PushTransform(D2D1::Matrix3x2F::Translation(Bounds().x, Bounds().y));
    if (m_showLineNumbers || m_foldingEnabled)
        m_target->FillRectangle(D2D1::RectF(0, 0, m_gutter - 4.0f, height), m_brushes[GutterBrush]);
    const int caretLine = m_model.LineFromOffset(m_model.Caret());
    const float originX = m_gutter - static_cast<float>(m_left);
    const int last = Min(m_model.VisibleCount(), m_topRow + PageRows() + 2);
    for (int visible = m_topRow; visible < last; ++visible)
    {
        const int physical = m_model.PhysicalLine(visible);
        const CodeLine* line = m_model.Line(physical);
        if (!line)
            continue;
        const float y = 3.0f + static_cast<float>(visible - m_topRow) * m_rowHeight;
        if (physical == caretLine)
            m_target->FillRectangle(D2D1::RectF(m_gutter, y, width, y + m_rowHeight), m_brushes[CurrentRowBrush]);
        if (m_showLineNumbers)
        {
            wchar_t number[24]{};
            swprintf(number, 24, L"%d", physical + 1);
            m_target->DrawTextW(number, static_cast<UINT32>(wcslen(number)), m_format,
                D2D1::RectF(6.0f, y, m_gutter - (m_foldingEnabled ? 22.0f : 6.0f), y + m_rowHeight), m_brushes[LineNumberBrush]);
        }
        const CodeScope* folded = m_foldingEnabled ? m_model.Scope(line->fold) : nullptr;
        if (folded)
        {
            const float x = m_gutter - 14.0f;
            const float mid = y + m_rowHeight * 0.5f;
            if (folded->collapsed)
            {
                m_target->DrawLine(D2D1::Point2F(x - 2, mid - 4), D2D1::Point2F(x + 2, mid), m_brushes[3], 1.4f);
                m_target->DrawLine(D2D1::Point2F(x + 2, mid), D2D1::Point2F(x - 2, mid + 4), m_brushes[3], 1.4f);
            }
            else
            {
                m_target->DrawLine(D2D1::Point2F(x - 4, mid - 2), D2D1::Point2F(x, mid + 2), m_brushes[LineNumberBrush], 1.4f);
                m_target->DrawLine(D2D1::Point2F(x, mid + 2), D2D1::Point2F(x + 4, mid - 2), m_brushes[LineNumberBrush], 1.4f);
            }
        }
        IDWriteTextLayout* layout = Layout(physical);
        if (!layout)
            continue;
        m_target->PushAxisAlignedClip(D2D1::RectF(m_gutter, 0, width, height), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        int scopeIndex = line->scope;
        int guideCount = 0;
        while (scopeIndex >= 0 && guideCount++ < m_model.ScopeCount())
        {
            const CodeScope* scope = m_model.Scope(scopeIndex);
            if (!scope)
                break;
            int level = 0;
            for (int ancestor = scope->parent; ancestor >= 0 && level < m_model.ScopeCount(); ++level)
            {
                const CodeScope* parent = m_model.Scope(ancestor);
                if (!parent)
                    break;
                ancestor = parent->parent;
            }
            const float x = originX + static_cast<float>(scope->column) * m_charWidth + 0.5f;
            if (m_dash)
                m_target->DrawLine(D2D1::Point2F(x, y), D2D1::Point2F(x, y + m_rowHeight), m_brushes[GuideBrush + level % 6], 1.0f, m_dash);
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
                        m_target->FillRectangle(D2D1::RectF(boxes[i].left, y, boxes[i].left + boxes[i].width, y + m_rowHeight), m_brushes[SelectionBrush]);
                }
                delete[] boxes;
            }
        }
        // Include a visible end-of-line cell when the selection crosses a newline.
        if (m_model.SelectionStart() <= line->start + line->length && m_model.SelectionEnd() > line->start + line->length)
        {
            DWRITE_TEXT_METRICS metrics{};
            if (SUCCEEDED(layout->GetMetrics(&metrics)))
            {
                const float x = originX + metrics.widthIncludingTrailingWhitespace;
                m_target->FillRectangle(D2D1::RectF(x, y, x + m_charWidth, y + m_rowHeight), m_brushes[SelectionBrush]);
            }
        }
        m_target->DrawTextLayout(D2D1::Point2F(originX, y), layout, m_brushes[0]);
        if (folded && folded->collapsed)
        {
            DWRITE_TEXT_METRICS metrics{};
            layout->GetMetrics(&metrics);
            wchar_t note[48]{};
            swprintf(note, 48, L"  ... [%d lines]", folded->hideEndLine - folded->startLine);
            const float x = originX + metrics.widthIncludingTrailingWhitespace;
            if (m_model.SelectionEnd() > line->start + line->length && m_model.SelectionStart() < folded->end)
            {
                const float noteWidth = static_cast<float>(wcslen(note)) * m_charWidth;
                m_target->FillRectangle(D2D1::RectF(x, y, x + noteWidth, y + m_rowHeight), m_brushes[SelectionBrush]);
            }
            m_target->DrawTextW(note, static_cast<UINT32>(wcslen(note)), m_format,
                D2D1::RectF(x, y, width, y + m_rowHeight), m_brushes[3]);
        }
        if (physical == caretLine && !m_composition.IsEmpty() && HasEditorFocus())
        {
            float x = 0, py = 0;
            DWRITE_HIT_TEST_METRICS hit{};
            layout->HitTestTextPosition(static_cast<UINT32>(Min(line->length, m_model.Caret() - line->start)), FALSE, &x, &py, &hit);
            float compositionWidth = static_cast<float>(m_composition.Length()) * m_charWidth * 2.0f;
            IDWriteTextLayout* compositionLayout = nullptr;
            if (SUCCEEDED(Application::Current()->DWriteFactory()->CreateTextLayout(m_composition.CStr(),
                static_cast<UINT32>(m_composition.Length()), m_format, MaxF(width * 4.0f, compositionWidth), m_rowHeight, &compositionLayout)))
            {
                DWRITE_TEXT_METRICS metrics{};
                if (SUCCEEDED(compositionLayout->GetMetrics(&metrics)))
                    compositionWidth = metrics.widthIncludingTrailingWhitespace;
            }
            const float end = originX + x + compositionWidth;
            m_target->FillRectangle(D2D1::RectF(originX + x, y, end, y + m_rowHeight), m_brushes[CurrentRowBrush]);
            if (compositionLayout)
            {
                m_target->DrawTextLayout(D2D1::Point2F(originX + x, y), compositionLayout, m_brushes[3]);
                compositionLayout->Release();
            }
            else
                m_target->DrawTextW(m_composition.CStr(), static_cast<UINT32>(m_composition.Length()), m_format,
                    D2D1::RectF(originX + x, y, width, y + m_rowHeight), m_brushes[3]);
            m_target->DrawLine(D2D1::Point2F(originX + x, y + m_rowHeight - 2), D2D1::Point2F(end, y + m_rowHeight - 2), m_brushes[3], 1.0f);
        }
        m_target->PopAxisAlignedClip();
    }
    // Keep the current-row outline above selection/IME backgrounds. Its horizontal
    // bounds belong to the viewport, not the horizontally scrolled document.
    const CodeLine* currentLine = m_model.Line(caretLine);
    if (IsInputEnabled() && currentLine && currentLine->visibleRow >= m_topRow)
    {
        const float right = width - 12.0f; // Matches the text viewport in UpdateScrollBars.
        const float bottom = height - (m_horizontal.MaxOffset() > 0.0f ? m_scrollbars.Thickness() + 4.0f : 3.0f);
        const float top = 3.0f + static_cast<float>(currentLine->visibleRow - m_topRow) * m_rowHeight;
        if (right > m_gutter + 1.0f && bottom > 3.0f && top < bottom && m_rowHeight > 1.0f)
        {
            Color outline = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(100, 100, 100));
            outline.a *= HasEditorFocus() ? 0.95f : 0.5f;
            m_target->PushAxisAlignedClip(D2D1::RectF(m_gutter, 3.0f, right, bottom), D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            context.DrawRectangle({m_gutter + 0.5f, top + 0.5f, right - m_gutter - 1.0f, m_rowHeight - 1.0f},
                                  outline, 1.0f, StrokeStyle::Dash);
            m_target->PopAxisAlignedClip();
        }
    }
    if (m_caretCreated && m_caretShown && m_caretOn && !m_composing && HasEditorFocus())
    {
        const float x = floorf(m_caretX * static_cast<float>(m_dpi) / 96.0f) * 96.0f / static_cast<float>(m_dpi);
        m_target->FillRectangle(D2D1::RectF(x, m_caretY + 1.0f, x + 96.0f / static_cast<float>(m_dpi), m_caretY + m_rowHeight - 2.0f), m_brushes[0]);
    }
    context.PopTransform();
    Color track = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(90, 90, 90));
    Color thumb = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(160, 160, 160));
    track.a *= 0.28f;
    thumb.a *= 0.78f;
    m_scrollbars.Draw(context, track, thumb);
}

void CodeEditor::OnPointerWithinChanged(bool value)
{
    m_scrollbars.SetPointerWithin(value);
    InvalidateVisual();
}

LUI::CursorKind CodeEditor::QueryCursor(LUI::Point point) const noexcept
{
    if (!IsInputEnabled())
        return LUI::CursorKind::Arrow;
    if (m_scrollbars.IsInteractiveAt(point) || m_scrollbars.IsDragging())
        return LUI::CursorKind::Hand;
    return point.x < Bounds().x + m_gutter ? LUI::CursorKind::Arrow : LUI::CursorKind::IBeam;
}

void CodeEditor::OnMouseDown(LUI::MouseEventArgs& args)
{
    if (args.handled || !CheckAccess())
        return;
    if (!IsInputEnabled())
    {
        args.handled = true;
        return;
    }
    if (m_scrollbars.OnMouseDown(args.position))
    {
        SyncScrollOffsets();
        args.handled = true;
        return;
    }
    const LUI::Point point = Local(args.position);
    const int row = HitLine(point);
    if (m_foldingEnabled && point.x >= m_gutter - 26.0f && point.x < m_gutter - 4.0f)
        ToggleFold(row);
    else if (m_showLineNumbers && point.x < m_gutter)
    {
        const CodeLine* line = m_model.Line(row);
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

void CodeEditor::OnMouseMove(LUI::MouseEventArgs& args)
{
    if (!CheckAccess() || !IsInputEnabled())
        return;
    if (m_scrollbars.IsDragging())
    {
        m_scrollbars.OnMouseMove(args.position);
        SyncScrollOffsets();
    }
    else if (m_dragging && args.leftButtonDown)
        MouseSelection(Local(args.position));
    args.handled = true;
}

void CodeEditor::OnMouseUp(LUI::MouseEventArgs& args)
{
    if (!CheckAccess())
        return;
    if (IsInputEnabled() && m_dragging)
        MouseSelection(Local(args.position));
    m_dragging = false;
    m_scrollbars.OnMouseUp();
    args.handled = true;
}

void CodeEditor::OnMouseCaptureLost()
{
    m_dragging = false;
    m_scrollbars.OnMouseUp();
}

void CodeEditor::OnMouseDoubleClick(LUI::MouseEventArgs& args)
{
    if (args.handled || !CheckAccess() || !IsInputEnabled())
        return;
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

void CodeEditor::OnMouseWheel(LUI::MouseWheelEventArgs& args)
{
    if (args.handled || !CheckAccess() || !IsInputEnabled())
        return;
    if (::GetKeyState(VK_SHIFT) & 0x8000)
        m_left -= args.delta / 2;
    else
        m_topRow -= args.delta * 3 / WHEEL_DELTA;
    UpdateScrollBars();
    UpdateCaret();
    InvalidateVisual();
    args.handled = true;
}

void CodeEditor::OnPreviewKeyDown(LUI::KeyEventArgs& args)
{
    if (args.handled || !CheckAccess() || !IsInputEnabled())
        return;
    // A live popup receives keyboard input before the source editor.
    if (OwningWindow() && OwningWindow()->HasPopup())
        return;
    const unsigned int key = args.virtualKey;
    if (!args.alt && !args.control && (key == VK_APPS || (key == VK_F10 && args.shift)))
    {
        ContextMenuEventArgs menu{};
        menu.source = InputOwner();
        menu.keyboard = true;
        OnContextMenu(menu);
        args.handled = menu.handled;
        return;
    }
    const bool editing = key == VK_TAB || key == VK_RETURN || key == VK_BACK || key == VK_DELETE ||
                         key == VK_LEFT || key == VK_RIGHT || key == VK_UP || key == VK_DOWN ||
                         key == VK_HOME || key == VK_END || key == VK_PRIOR || key == VK_NEXT ||
                         (args.control && (key == 'A' || key == 'C' || key == 'X' || key == 'V' ||
                                           key == 'Z' || key == 'Y' || key == VK_INSERT ||
                                           (args.shift && key == 'F'))) || (args.shift && key == VK_INSERT);
    if (editing && !args.alt)
    {
        KeyDown(key, args.control, args.shift);
        args.handled = true;
    }
}

void CodeEditor::OnKeyDown(LUI::KeyEventArgs& args)
{
    if (args.handled || !CheckAccess() || !IsInputEnabled())
        return;
    OnPreviewKeyDown(args);
    if (args.handled)
        return;
    if (args.virtualKey == VK_ESCAPE && m_dragging)
    {
        OnMouseCaptureLost();
        args.handled = true;
    }
}

void CodeEditor::OnTextInput(LUI::TextInputEventArgs& args)
{
    if (args.handled || !CheckAccess())
        return;
    if (!CanModify())
    {
        args.handled = true;
        return;
    }
    // AltGr uses Ctrl+Alt; printable text from that chord must remain typable.
    const bool control = (::GetKeyState(VK_CONTROL) & 0x8000) != 0;
    const bool alt = (::GetKeyState(VK_MENU) & 0x8000) != 0;
    if ((control && !alt) || args.character < 32 || args.character == 127)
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
            args.handled = true;
            if (m_model.ReplaceSelection(text))
                Changed();
            return;
        }
    }
    args.handled = true;
}

void CodeEditor::OnImeComposition(LUI::ImeCompositionEventArgs& args)
{
    if (args.handled || !CheckAccess())
        return;
    args.handled = true;
    if (!IsInputEnabled() || m_readOnly)
    {
        m_composing = false;
        m_composition.Clear();
        m_highSurrogate = 0;
        UpdateCaret();
        InvalidateVisual();
        return;
    }
    if (args.committed)
    {
        m_composition.Clear();
        m_composing = false;
        m_highSurrogate = 0;
        if (!args.text.IsEmpty() && m_model.ReplaceSelection(args.text))
        {
            Changed();
            return;
        }
    }
    else
    {
        m_highSurrogate = 0;
        m_composition = args.text;
        m_composing = !args.text.IsEmpty();
        EnsureCaretVisible();
    }
    UpdateCaret();
    InvalidateVisual();
}

void CodeEditor::OnGotFocus(LUI::FocusEventArgs&)
{
    m_caretCreated = true;
    m_caretOn = true;
    m_nextBlink = ::GetTickCount64() + 500;
    EnsureCaretVisible();
    InvalidateVisual();
}

void CodeEditor::OnLostFocus(LUI::FocusEventArgs&)
{
    m_caretCreated = m_caretShown = false;
    m_dragging = false;
    m_highSurrogate = 0;
    m_composing = false;
    m_composition.Clear();
    InvalidateVisual();
}

void CodeEditor::OnMasterAnimationTick(unsigned long long now)
{
    Tick(static_cast<ULONGLONG>(now));
}

void CodeEditor::Tick(ULONGLONG now)
{
    if (!WasRenderedInCurrentWindowPass())
        return;
    if (HasEditorFocus() && m_caretShown && !m_composing && now >= m_nextBlink)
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

void CodeEditor::MenuCommand(unsigned int id, void* context)
{
    static_cast<CodeEditor*>(context)->Execute(id);
}

void CodeEditor::OnContextMenu(LUI::ContextMenuEventArgs& args)
{
    if (args.handled || !CheckAccess() || !IsInputEnabled() || !m_contextMenuEnabled || !OwningWindow())
        return;
    const bool selection = SelectionLength() > 0;
    const bool writable = CanModify();
    LUI::PopupMenu menu;
    menu.AddItem(Command::Undo, L"Undo", L"Left", L"Ctrl+Z", CanUndo());
    menu.AddItem(Command::Redo, L"Redo", L"Right", L"Ctrl+Y", CanRedo());
    menu.AddSeparator();
    menu.AddItem(Command::Cut, L"Cut", L"", L"Ctrl+X", writable && selection);
    menu.AddItem(Command::Copy, L"Copy", L"Copy", L"Ctrl+C", selection && !m_composing);
    menu.AddItem(Command::Paste, L"Paste", L"", L"Ctrl+V", writable && ::IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE);
    menu.AddItem(Command::Delete, L"Delete", L"", L"Delete", writable && selection);
    menu.AddItem(Command::SelectAll, L"Select all", L"Check", L"Ctrl+A", !m_composing);
    menu.AddSeparator();
    menu.AddItem(Command::Format, L"Format code", L"ControlTextBox", L"Ctrl+Shift+F", writable);
    menu.AddItem(Command::FoldAll, L"Fold all", L"Up", L"", m_foldingEnabled);
    menu.AddItem(Command::UnfoldAll, L"Unfold all", L"Down", L"", m_foldingEnabled);
    const LUI::Point origin = args.keyboard ? LUI::Point{Bounds().x + m_caretX, Bounds().y + m_caretY + m_rowHeight} : args.position;
    args.handled = menu.Show(*OwningWindow(), origin, MenuCommand, this, InputOwner(), true);
}

}
