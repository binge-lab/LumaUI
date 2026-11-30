#include "DesignerApp.h"
#include "DesignerPlacementTargets.h"
#include "DesignerDocument.h"
#include "DesignerIcons.h"
#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/PopupMenu.h>
#include <LumaKit/IO/Path.h>
#include <LumaKit/Core/Utility.h>
#include <commdlg.h>
#include <windowsx.h>
#include <wchar.h>
#include <math.h>

#pragma comment(lib, "Comdlg32.lib")
#pragma comment(lib, "Comctl32.lib") // SetWindowSubclass only; no native common-control widgets.

namespace
{
    const wchar_t* EmptyDocument =
        L"<Window Title=\"新窗口\" Width=\"900\" Height=\"600\" Theme=\"Light\">\r\n"
        L"  <Canvas Name=\"rootCanvas\" Back=\"#FFF8FAFD\">\r\n"
        L"    <TextBlock Name=\"title\" Text=\"从左侧拖入控件，在右侧修改属性\" Canvas.Left=\"24\" Canvas.Top=\"24\" Width=\"600\" FontSize=\"24\" />\r\n"
        L"  </Canvas>\r\n</Window>\r\n";
    LKT::String Number(float value)
    {
        wchar_t buffer[64]{};
        swprintf_s(buffer, 64, L"%.1f", static_cast<double>(value));
        return buffer;
    }

    bool Change(DesignerMarkup& model, int index, const wchar_t* key, const LKT::String& value, bool remove = false)
    {
        LKT::String output, error;
        return model.SetAttribute(index, key, value, output, remove) && model.Parse(output, error);
    }

    LKT::String PositionedFragment(const LKT::String& xml, const LKT::String& parentTag, const DesignerDropSite& site)
    {
        DesignerMarkup temporary;
        LKT::String error;
        if (!temporary.Parse(LKT::String(L"<Window>") + xml + L"</Window>", error))
            return xml;
        if (parentTag == L"Canvas")
        {
            Change(temporary, 1, L"Canvas.Left", Number(site.x));
            Change(temporary, 1, L"Canvas.Top", Number(site.y));
            Change(temporary, 1, L"Grid.Row", L"", true);
            Change(temporary, 1, L"Grid.Column", L"", true);
        }
        else
        {
            Change(temporary, 1, L"Canvas.Left", L"", true);
            Change(temporary, 1, L"Canvas.Top", L"", true);
            if (parentTag == L"Grid" || parentTag == L"SplitterPanel")
            {
                wchar_t row[32]{}, column[32]{};
                swprintf_s(row, 32, L"%d", site.row);
                swprintf_s(column, 32, L"%d", site.column);
                Change(temporary, 1, L"Grid.Row", row);
                Change(temporary, 1, L"Grid.Column", column);
            }
            else
            {
                Change(temporary, 1, L"Grid.Row", L"", true);
                Change(temporary, 1, L"Grid.Column", L"", true);
            }
        }
        return temporary.Fragment(1);
    }
}


void DesignerApp::LoadInitialDocument()
{
    const LKT::String sample = LKT::Path::Combine(DesignerDocument::ExecutableDirectory(), L"DesignerSample.xaml");
    LKT::String source, error;
    if (DesignerDocument::Read(sample, source, error))
        m_currentPath = sample;
    else
        source = EmptyDocument;
    m_savedText = source;
    SetEditorText(source);
    ApplySource(true);
}

bool DesignerApp::GetEditorText(LKT::String& text) const
{
    text = m_codeEditor->Text();
    return true;
}

void DesignerApp::SetEditorText(const LKT::String& text)
{
    m_loading = true;
    m_codeEditor->SetText(text);
    m_loading = false;
    m_sourcePending = false;
    m_dirty = text != m_savedText;
    UpdateTitle();
    UpdateEnabled();
}

bool DesignerApp::Commit(const LKT::String& source, int selection, bool recordHistory, LKT::String& error)
{
    // Candidate is built before touching the document, history or source editor.
    // A bad property/parser/resource error retains the previous live design tree.
    LUI::XamlDiagnostic diagnostic;
    if (!LUI::XamlReader::ValidateWindowText(source, &diagnostic))
    {
        error = diagnostic.message;
        return false;
    }
    DesignerMarkup* candidate = new DesignerMarkup();
    if (!candidate->Parse(source, error))
    {
        delete candidate;
        return false;
    }
    if (!m_surface->Load(*candidate, LoadOptions(&diagnostic), error))
    {
        delete candidate;
        return false;
    }
    ++m_revision;
    CancelToolDrag();
    delete m_model;
    m_model = candidate;
    m_selection = candidate->Node(selection) ? selection : 0;
    if (recordHistory)
        m_history.Record(source, m_selection);
    SetEditorText(source);
    RebuildOutline();
    SelectNode(m_selection);
    return true;
}

bool DesignerApp::ApplySource(bool resetHistory)
{
    LKT::String text, error;
    if (!GetEditorText(text))
        return false;
    LUI::XamlDiagnostic diagnostic;
    if (!LUI::XamlReader::ValidateWindowText(text, &diagnostic))
    {
        m_sourcePending = true;
        UpdateEnabled();
        SetStatus(LKT::String(L"XML 错误：") + diagnostic.message + L"；旧设计画面保留。");
        SelectError(diagnostic.line, diagnostic.column);
        return false;
    }
    if (!Commit(text, resetHistory ? 0 : m_selection, !resetHistory, error))
    {
        m_sourcePending = true;
        UpdateEnabled();
        UpdateTitle();
        SetStatus(LKT::String(L"未应用：") + error + L"；旧设计画面保留。");
        return false;
    }
    if (resetHistory)
        m_history.Reset(text, m_selection);
    UpdateEnabled();
    SetStatus(L"布局已应用。拖入控件；双击属性值修改；F5 在独立窗口运行。");
    return true;
}

bool DesignerApp::ApplyProperty(void* context, int node, const LKT::String& name,
                               const LKT::String& value, bool remove, LKT::String& error)
{
    return static_cast<DesignerApp*>(context)->EditAttribute(node, name, value, remove, error);
}

bool DesignerApp::ApplyPlacementTarget(void* context, int node, int target, LKT::String& error)
{
    return static_cast<DesignerApp*>(context)->AttachFloatPanel(node, target, error);
}

bool DesignerApp::AttachFloatPanel(int node, int target, LKT::String& error)
{
    if (m_sourcePending || !m_model)
    {
        error = L"请先应用源码，再指定依附控件。";
        return false;
    }
    const DesignerNode* panel = m_model->Node(node);
    if (panel && DesignerPlacementTargets::ReferenceName(*panel).StartsWith(L"{") &&
        ::MessageBoxW(m_hwnd, L"依附目标使用表达式。是否替换为选中的控件？", L"修改依附", MB_YESNO | MB_ICONQUESTION) != IDYES)
    {
        error = L"已保留依附表达式。";
        return false;
    }
    LKT::String source;
    if (!DesignerPlacementTargets::Assign(*m_model, node, target, source, error))
    {
        return false;
    }
    if (source == m_model->Source())
    {
        return true;
    }
    if (!Commit(source, node, true, error))
    {
        return false;
    }
    SetStatus(L"依附范围已更新；FloatPanel 仍归 Window.FloatPanels，源码与画布同步，可撤销。F5 验证运行时拖动。尚未保存。");
    return true;
}

bool DesignerApp::EditAttribute(int node, const LKT::String& name, const LKT::String& value,
                                bool remove, LKT::String& error)
{
    if (m_sourcePending || !m_model || !m_model->Node(node))
    {
        error = L"请先应用源码，再修改设计属性。";
        return false;
    }
    if (m_model->Node(node)->tag == L"FloatPanel" && (name == L"PlacementTarget" || name == L"TargetName") &&
        (remove || !value.StartsWith(L"{")))
    {
        const int target = remove || value.IsEmpty() ? -1 : m_model->FindName(value);
        if (!remove && !value.IsEmpty() && target < 0)
        {
            error = L"未找到此 Name；请在 PlacementTarget 下拉框中选择实际控件。";
            return false;
        }
        return AttachFloatPanel(node, target, error);
    }
    const DesignerAttribute* old = m_model->Node(node)->Attribute(name.CStr());
    if (old && old->value.StartsWith(L"{") && old->value != value &&
        ::MessageBoxW(m_hwnd, L"该属性使用绑定或资源引用。是否替换此表达式？", L"修改属性", MB_YESNO | MB_ICONQUESTION) != IDYES)
    {
        error = L"已保留原来的表达式。";
        return false;
    }
    LKT::String changed;
    if (name == L"Name" && !remove)
    {
        if (!m_model->Rename(node, value, changed))
        {
            error = L"Name 必须是以字母或下划线开始的唯一标识。";
            return false;
        }
    }
    else if (!m_model->SetAttribute(node, name.CStr(), value, changed, remove))
    {
        error = L"无法更新此属性。";
        return false;
    }
    if (!Commit(changed, node, true, error))
        return false;
    SetStatus(LKT::String(L"已更新 ") + name + L"，源码和画布已同步。Ctrl+Z 可撤销。");
    return true;
}

void DesignerApp::AddControl(int paletteIndex, const DesignerDropSite& requestedSite)
{
    if (!m_model || m_sourcePending)
    {
        SetStatus(L"请先应用源码，再拖入控件。");
        return;
    }
    const DesignerControlInfo* control = DesignerCatalog::At(paletteIndex);
    if (!control)
        return;
    const LKT::String name = m_model->UniqueName(control->tag);
    LKT::String xml = DesignerCatalog::Instantiate(paletteIndex, name);
    DesignerDropSite site = requestedSite;
    LKT::String next, error;
    if (LKT::String(control->tag) == L"FloatPanel")
    {
        int selection = -1;
        if (!DesignerPlacementTargets::Insert(*m_model, site.parent, xml, next, selection, error) ||
            !Commit(next, selection, true, error))
        {
            SetStatus(LKT::String(L"未添加浮层：") + error);
            return;
        }
        SetStatus(site.parent > 0 ? L"已创建依附目标的 FloatPanel。未命名目标已分配 Name；原父子关系不变。" :
                                  L"已创建全窗口 FloatPanel；双击 PlacementTarget 可改为局部依附。");
        return;
    }
    else
    {
        if (site.parent < 0 || !DesignerCatalog::CanInsert(*m_model, site.parent, control->tag))
        {
            SetStatus(L"目标不接受该控件；请拖到合适的容器（例如 TabItem 只能放入 TabControl）。");
            return;
        }
        xml = PositionedFragment(xml, m_model->Node(site.parent)->tag, site);
        if (!m_model->InsertChild(site.parent, xml, next, site.before))
            return;
    }
    DesignerMarkup parsed;
    if (!parsed.Parse(next, error) || !Commit(next, parsed.FindName(name), true, error))
    {
        SetStatus(LKT::String(L"未添加：") + error);
        return;
    }
    SetStatus(LKT::String(L"已添加 ") + control->tag + L"；选择蓝框右下角可调尺寸。");
}

void DesignerApp::AddAtSelection(int paletteIndex)
{
    if (!m_model || m_sourcePending)
        return;
    const DesignerControlInfo* control = DesignerCatalog::At(paletteIndex);
    if (!control)
        return;
    DesignerDropSite site;
    int parent = m_selection;
    if (LKT::String(control->tag) == L"FloatPanel")
    {
        while (parent > 0 && !DesignerPlacementTargets::IsTarget(*m_model, parent))
        {
            parent = m_model->Node(parent)->parent;
        }
        site.parent = parent > 0 ? parent : 0;
        AddControl(paletteIndex, site);
        return;
    }
    while (parent >= 0 && !DesignerCatalog::CanInsert(*m_model, parent, control->tag))
        parent = m_model->Node(parent)->parent;
    site.parent = parent;
    site.x = 24.0f + static_cast<float>((m_model->Count() % 8) * 12);
    site.y = 64.0f + static_cast<float>((m_model->Count() % 10) * 12);
    AddControl(paletteIndex, site);
}

void DesignerApp::ApplyGesture()
{
    DesignerGesture gesture;
    if (!m_surface->TakeGesture(gesture) || !m_model || m_sourcePending || !m_model->Node(gesture.node))
        return;
    const wchar_t* first = gesture.resize ? L"Width" : L"Canvas.Left";
    const wchar_t* second = gesture.resize ? L"Height" : L"Canvas.Top";
    const DesignerNode* node = m_model->Node(gesture.node);
    if ((node->Value(first).StartsWith(L"{") || node->Value(second).StartsWith(L"{")) &&
        ::MessageBoxW(m_hwnd, L"拖动将替换此控件尺寸/位置的绑定表达式。是否继续？", L"布局修改", MB_YESNO | MB_ICONQUESTION) != IDYES)
    {
        m_surface->Select(m_selection);
        return;
    }
    DesignerMarkup modified;
    LKT::String error;
    if (!modified.Parse(m_model->Source(), error))
        return;
    Change(modified, gesture.node, first, Number(gesture.resize ? gesture.width : gesture.x));
    Change(modified, gesture.node, second, Number(gesture.resize ? gesture.height : gesture.y));
    if (!Commit(modified.Source(), gesture.node, true, error))
        SetStatus(LKT::String(L"未修改布局：") + error);
    else
        SetStatus(L"布局已写回 XAML（4 DIP 网格吸附）；一次拖动对应一次撤销。");
}

void DesignerApp::MoveNode(int node, const DesignerDropSite& site)
{
    if (m_model && !m_sourcePending && m_model->Node(node) &&
        m_model->Node(node)->tag == L"FloatPanel" && site.parent >= 0 &&
        m_model->Node(site.parent)->tag != L"Window.FloatPanels")
    {
        LKT::String error;
        if (!AttachFloatPanel(node, site.parent, error))
        {
            SetStatus(LKT::String(L"依附未改变：") + error);
        }
        return;
    }
    if (!m_model || m_sourcePending || node <= 0 || site.parent < 0 ||
        !DesignerCatalog::CanInsert(*m_model, site.parent, m_model->Node(node)->tag, node))
        return;
    DesignerMarkup changed;
    LKT::String error, source;
    if (!changed.Parse(m_model->Source(), error))
        return;
    LKT::String name = changed.Node(node)->Value(L"Name");
    if (name.IsEmpty())
    {
        name = changed.UniqueName(changed.Node(node)->tag.CStr());
        Change(changed, node, L"Name", name);
    }
    const LKT::String parentTag = changed.Node(site.parent)->tag;
    if (!changed.MoveNode(node, site.parent, site.before, source) || !changed.Parse(source, error))
    {
        SetStatus(L"不能移到自己、子孙或原位置。请使用上移/下移调整顺序。");
        return;
    }
    const int moved = changed.FindName(name);
    const LKT::String xml = PositionedFragment(changed.Fragment(moved), parentTag, site);
    const DesignerNode* item = changed.Node(moved);
    source = DesignerMarkup::Replace(changed.Source(), item->start, item->end, xml);
    if (!Commit(source, moved, true, error))
        SetStatus(LKT::String(L"未移动：") + error);
    else
        SetStatus(L"控件已移动；结构树、布局属性和 XAML 同步。");
}

void DesignerApp::DeleteSelection()
{
    if (!m_model || m_sourcePending || m_selection <= 0)
        return;
    const DesignerNode* item = m_model->Node(m_selection);
    const int parent = item->parent;
    if (parent == 0 && DesignerCatalog::IsVisual(item->tag))
    {
        SetStatus(L"根内容布局不能删除；可编辑源码替换根布局。");
        return;
    }
    LKT::String source, error;
    if (m_model->RemoveNode(m_selection, source) && Commit(source, parent, true, error))
        SetStatus(L"已删除选中节点及其内容。Ctrl+Z 可撤销。");
    else
        SetStatus(LKT::String(L"未删除：") + error);
}

void DesignerApp::ReorderSelection(bool down)
{
    if (!m_model || m_sourcePending || m_selection <= 0)
        return;
    const int parent = m_model->Node(m_selection)->parent;
    int previous = -1, next = -1, afterNext = -1;
    for (int i = 1; i < m_model->Count(); ++i)
    {
        if (m_model->Node(i)->parent != parent)
            continue;
        if (i < m_selection)
            previous = i;
        else if (i > m_selection)
        {
            if (next < 0)
                next = i;
            else
            {
                afterNext = i;
                break;
            }
        }
    }
    if ((!down && previous < 0) || (down && next < 0))
        return;
    DesignerDropSite site;
    site.parent = parent;
    site.before = down ? afterNext : previous;
    LUI::UIElement* element = m_surface->Element(m_selection);
    if (element)
    {
        site.x = element->CanvasLeft();
        site.y = element->CanvasTop();
        site.row = element->GridRow();
        site.column = element->GridColumn();
    }
    MoveNode(m_selection, site);
}

void DesignerApp::Undo(bool redo)
{
    if (m_sourcePending)
    {
        SetStatus(L"源码未应用：先应用源码，或在源码框使用 Ctrl+Z 撤销输入。");
        return;
    }
    const DesignerSnapshot* snapshot = redo ? m_history.RedoCandidate() : m_history.UndoCandidate();
    if (!snapshot)
        return;
    const LKT::String source = snapshot->text;
    const int selection = snapshot->selection;
    LKT::String error;
    m_restoringHistory = true;
    const bool restored = Commit(source, selection, false, error);
    m_restoringHistory = false;
    if (!restored)
    {
        SetStatus(LKT::String(L"不能恢复快照：") + error);
        return;
    }
    if (redo)
        m_history.AcceptRedo();
    else
        m_history.AcceptUndo();
    m_history.SetSelection(selection);
    UpdateEnabled();
    SetStatus(redo ? L"已重做。" : L"已撤销。源文件尚未保存。");
}

bool DesignerApp::ConfirmDiscard()
{
    if (!m_dirty)
        return true;
    const int answer = ::MessageBoxW(m_hwnd, L"是否保存当前文档？", L"未保存的修改", MB_YESNOCANCEL | MB_ICONQUESTION);
    if (answer == IDCANCEL)
        return false;
    return answer != IDYES || SaveDocument(false);
}

bool DesignerApp::ChoosePath(bool save, bool zip, LKT::String& path)
{
    wchar_t fileName[32768]{};
    if (save && m_currentPath.Length() < 32768)
        ::lstrcpynW(fileName, m_currentPath.CStr(), 32768);
    OPENFILENAMEW options{};
    options.lStructSize = sizeof(options);
    options.hwndOwner = m_hwnd;
    options.lpstrFilter = zip ? L"ZIP resources (*.zip)\0*.zip\0\0" : L"XAML files (*.xaml)\0*.xaml\0All files (*.*)\0*.*\0\0";
    options.lpstrFile = fileName;
    options.nMaxFile = 32768;
    options.lpstrDefExt = zip ? L"zip" : L"xaml";
    options.Flags = OFN_NOCHANGEDIR | OFN_PATHMUSTEXIST | OFN_EXPLORER | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? ::GetSaveFileNameW(&options) : ::GetOpenFileNameW(&options)))
        return false;
    path = fileName;
    return true;
}

void DesignerApp::NewDocument()
{
    if (!ConfirmDiscard())
        return;
    ClosePreview();
    m_currentPath.Clear();
    m_assetsPath.Clear();
    m_password->SetText(L"");
    m_savedText.Clear();
    SetEditorText(EmptyDocument);
    ApplySource(true);
}

void DesignerApp::OpenDocument()
{
    if (!ConfirmDiscard())
        return;
    LKT::String path, source, error;
    if (!ChoosePath(false, false, path))
        return;
    if (!DesignerDocument::Read(path, source, error))
    {
        SetStatus(error);
        return;
    }
    ClosePreview();
    m_currentPath = path;
    m_assetsPath.Clear();
    m_password->SetText(L"");
    m_savedText = source;
    SetEditorText(source);
    ApplySource(true);
}

bool DesignerApp::SaveDocument(bool saveAs)
{
    LKT::String path = m_currentPath;
    if ((saveAs || path.IsEmpty()) && !ChoosePath(true, false, path))
        return false;
    LKT::String text, error;
    if (!GetEditorText(text) || !DesignerDocument::WriteAtomic(path, text, error))
    {
        SetStatus(error.IsEmpty() ? LKT::String(L"不能读取编辑器内容。") : error);
        return false;
    }
    m_currentPath = path;
    m_savedText = text;
    m_dirty = false;
    UpdateTitle();
    SetStatus(m_sourcePending ? L"已保存源文本；源码尚未应用到画布。" : L"已保存 UTF-8 XAML，重新打开即可还原布局。");
    return true;
}

void DesignerApp::SelectAssets()
{
    LKT::String path;
    if (!ChoosePath(false, true, path))
        return;
    m_assetsPath = path;
    SetStatus(LKT::String(L"已选择资源包：") + path + L"。输入密码后点击“应用源码”。");
}

void DesignerApp::Preview()
{
    if (m_sourcePending && !ApplySource())
        return;
    if (!m_model)
        return;
    LUI::Window* candidate = new LUI::Window();
    LUI::XamlDiagnostic diagnostic;
    LKT::String error;
    if (!LUI::XamlReader::LoadWindowFromText(m_model->Source(), *candidate, LoadOptions(&diagnostic), &error))
    {
        delete candidate;
        SetStatus(LKT::String(L"运行预览失败：") + error);
        return;
    }
    RECT position{};
    ::GetWindowRect(m_hwnd, &position);
    if (m_preview && ::IsWindow(m_preview->Handle()))
        ::GetWindowRect(m_preview->Handle(), &position);
    else
    {
        position.left += Scale(40);
        position.top += Scale(60);
    }
    ClosePreview();
    m_preview = candidate;
    ::SetWindowPos(candidate->Handle(), nullptr, position.left, position.top, 0, 0,
        SWP_NOZORDER | SWP_NOSIZE | SWP_NOACTIVATE);
    candidate->Show();
    SetStatus(L"独立运行预览已打开；真实输入、Tab 和弹出行为可操作。业务 C++ 回调不由设计器生成。");
}

void DesignerApp::ClosePreview()
{
    delete m_preview;
    m_preview = nullptr;
}

void DesignerApp::SelectError(unsigned int line, unsigned int column)
{
    if (!line)
        return;
    m_codeEditor->SelectLine(line, column);
    m_shell->SetSourceVisible(true);
    m_codeEditor->Focus();
}

DesignerDropSite DesignerApp::CurrentDrop(POINT screen) const
{
    if (m_dragPalette >= 0)
    {
        const DesignerControlInfo* control = DesignerCatalog::At(m_dragPalette);
        if (control)
            return m_surface->DropSite(screen, control->tag);
    }
    if (m_dragNode >= 0 && m_model && m_model->Node(m_dragNode))
        return m_surface->DropSite(screen, m_model->Node(m_dragNode)->tag, m_dragNode);
    return DesignerDropSite();
}

void DesignerApp::FormatSource()
{
    LUI::XamlDiagnostic diagnostic;
    if (!LUI::XamlReader::ValidateWindowText(m_codeEditor->Text(), &diagnostic))
    {
        SetStatus(LKT::String(L"不能格式化无效 XML：") + diagnostic.message);
        SelectError(diagnostic.line, diagnostic.column);
        return;
    }
    LKT::String error;
    if (!m_codeEditor->Format(error))
    {
        SetStatus(error);
        return;
    }
    SetStatus(L"XAML 已格式化（四空格缩进）；属性值/绑定/混合文本保留。Ctrl+Z 撤销，Ctrl+Enter 应用。");
}

void DesignerApp::CommitTreeDrop(int node, const DesignerTreeDropTarget& target)
{
    if (!m_model || m_sourcePending)
        return;
    LKT::String source, error;
    if (target.placementTarget)
    {
        const DesignerTreeDropTarget checked = DesignerTreeDrop::Resolve(*m_model, node, target.hit, target.mode);
        if (!checked.placementTarget || checked.parent != target.parent ||
            !AttachFloatPanel(node, target.parent, error))
        {
            SetStatus(LKT::String(L"依附未改变：") + (error.IsEmpty() ? checked.error : error));
            return;
        }
        const DesignerNode* panel = m_model->Node(node);
        if (panel)
        {
            m_codeEditor->Select(static_cast<int>(panel->start), static_cast<int>(panel->end));
        }
        return;
    }
    int selection = -1;
    if (!DesignerTreeDrop::Move(*m_model, node, target, source, selection, error) ||
        !Commit(source, selection, true, error))
    {
        SetStatus(LKT::String(L"未移动，旧文档保留：") + error);
        return;
    }
    const DesignerNode* moved = m_model->Node(selection);
    if (moved)
        m_codeEditor->Select(static_cast<int>(moved->start), static_cast<int>(moved->end));
    SetStatus(target.placementTarget ? L"依附目标已更新；浮层仍位于 Window.FloatPanels。目标页面已显示，可撤销。" :
        L"父子关系已更新；树、画布和 XAML 同步。目标 TabItem 已显示，可撤销。Ctrl+Shift+F 格式化。");
}

DesignerApp::~DesignerApp()
{
    m_loading = true;
    ClosePreview();
    if (m_hwnd && ::IsWindow(m_hwnd))
        ::RemoveWindowSubclass(m_hwnd, SubclassProc, 1);
    if (m_surface)
        m_surface->Clear();
    m_window.FocusElement(nullptr);
    m_window.SetContent(nullptr);
    // destroy all shell controls BEFORE their callback context/model
    m_shell = nullptr;
    m_surface = nullptr;
    m_codeEditor = nullptr;
    m_properties = nullptr;
    delete m_model;
    delete[] m_treeItems;
    delete[] m_toolIds;
}

bool DesignerApp::Create(HINSTANCE, int showCommand)
{
    LUI::WindowOptions options;
    options.title = L"LumaDesigner v1.20.25 · LumaUI 可视化设计器";
    options.width = 1540;
    options.height = 940;
    options.theme = LUI::ThemeKind::Light;
    options.hasAccentColor = true;
    options.accentColor = LUI::Color::FromRgb(22, 119, 255);
    if (!m_window.Create(options))
        return false;
    m_hwnd = m_window.Handle();
    if (!::SetWindowSubclass(m_hwnd, SubclassProc, 1, reinterpret_cast<DWORD_PTR>(this)))
        return false;
    if (!CreateControls())
        return false;
    m_window.Show(showCommand);
    m_shell->RequestNormalize();
    return true;
}

int DesignerApp::Scale(int value) const
{
    return ::MulDiv(value, static_cast<int>(m_window.Dpi()), 96);
}

bool DesignerApp::CreateControls()
{
    m_toolbox = new DesignerTreeView();
    m_outline = new DesignerTreeView();
    m_surface = new DesignerSurface();
    m_codeEditor = new DesignerCodeEditor();
    m_properties = new DesignerPropertyList();
    m_toolbox->SetName(L"toolboxTree");
    m_outline->SetName(L"pageStructureTree");
    m_surface->SetName(L"designSurface");
    m_codeEditor->SetName(L"xamlEditor");
    m_properties->SetName(L"propertyInspector");
    m_toolbox->SetDragHandler(TreeDrag, this);
    m_toolbox->SetActivateHandler(ToolActivated, this);
    m_outline->SetDragHandler(TreeDrag, this);
    m_outline->SetSelectionChangedHandler(TreeSelected, this);
    m_codeEditor->SetChangedHandler(SourceChanged, this);
    m_properties->Initialize(ApplyProperty, this, ApplyPlacementTarget);
    m_shell = new DesignerShell(m_toolbox, m_surface, m_codeEditor, m_outline, m_properties);
    m_window.SetContent(m_shell);
    BuildMenus();
    RebuildToolbox();

    // Resource configuration is a real LumaUI floating dialog, not a native EDIT
    // toolbar that occupies a sixth workspace region.
    m_assetDialog = new LUI::FloatPanel();
    m_assetDialog->SetMode(LUI::FloatPanelMode::Dialog);
    m_assetDialog->SetTitle(L"资源 ZIP 密码");
    m_assetDialog->SetWidth(450);
    m_assetDialog->SetHeight(190);
    m_assetDialog->SetPadding({16, 12, 16, 12});
    m_assetDialog->SetOpen(false);
    LUI::StackPanel* form = new LUI::StackPanel();
    form->SetSpacing(10);
    LUI::TextBlock* hint = new LUI::TextBlock();
    hint->SetText(L"密码仅供本次预览使用，不写入 XAML。");
    hint->SetHeight(28);
    form->AddChild(hint);
    m_password = new LUI::TextBox();
    m_password->SetPassword(true);
    m_password->SetHeight(36);
    m_password->SetMaxLength(1024);
    form->AddChild(m_password);
    LUI::StackPanel* actions = new LUI::StackPanel();
    actions->SetOrientation(LUI::Orientation::Horizontal);
    actions->SetSpacing(10);
    actions->SetHeight(36);
    LUI::Button* apply = new LUI::Button();
    apply->SetName(L"applyResources");
    apply->SetText(L"应用资源并预览");
    apply->SetType(LUI::ButtonType::Primary);
    apply->SetClickHandler(ResourceButton, this);
    actions->AddChild(apply);
    LUI::Button* cancel = new LUI::Button();
    cancel->SetText(L"关闭");
    cancel->SetClickHandler(ResourceButton, this);
    actions->AddChild(cancel);
    form->AddChild(actions);
    m_assetDialog->AddChild(form);
    if (!m_window.AddFloatPanel(m_assetDialog))
    {
        delete m_assetDialog;
        m_assetDialog = nullptr;
        return false;
    }
    return true;
}

void DesignerApp::BuildMenus()
{
    LUI::MenuBar* bar = m_shell->Menu();
    bar->AddItem(1, L"文件(&F)", L"Folder");
    bar->AddItem(2, L"编辑(&E)", L"Edit");
    bar->AddItem(3, L"视图(&V)", L"Eye");
    bar->AddItem(4, L"布局(&L)", L"ControlGrid");
    bar->AddItem(5, L"运行(&R)", L"Right");
    bar->AddItem(6, L"资源(&A)", L"ControlTheme");
    bar->AddItem(7, L"帮助(&H)", L"Question");
    bar->SetMenuClickHandler(OnMenu, this);
    struct Shortcut
    {
        unsigned int id, key;
        bool control, alt, shift;
    };
    const Shortcut shortcuts[] = {
        {DesignerCommand::New, 'N', true, false, false},
        {DesignerCommand::Open, 'O', true, false, false},
        {DesignerCommand::Save, 'S', true, false, false},
        {DesignerCommand::SaveAs, 'S', true, false, true},
        {DesignerCommand::ApplySource, VK_RETURN, true, false, false},
        {DesignerCommand::Preview, VK_F5, false, false, false},
        {DesignerCommand::ToggleSource, VK_F8, false, false, false},
        {DesignerCommand::FormatSource, 'F', true, false, true},
        {DesignerCommand::Undo, 'Z', true, false, false},
        {DesignerCommand::Redo, 'Y', true, false, false},
        {DesignerCommand::Redo, 'Z', true, false, true},
        {DesignerCommand::Copy, 'C', true, false, false},
        {DesignerCommand::Cut, 'X', true, false, false},
        {DesignerCommand::Paste, 'V', true, false, false},
        {DesignerCommand::SelectAll, 'A', true, false, false},
        {DesignerCommand::Delete, VK_DELETE, false, false, false},
        {DesignerCommand::MoveUp, VK_UP, false, true, false},
        {DesignerCommand::MoveDown, VK_DOWN, false, true, false}
    };
    for (const Shortcut& shortcut : shortcuts)
        m_window.AddAccelerator(shortcut.id, shortcut.key, shortcut.control, shortcut.alt,
                                shortcut.shift, Accelerator, this);
}

void DesignerApp::OnMenu(LUI::MenuBar& bar, unsigned int id, void* context)
{
    static_cast<DesignerApp*>(context)->ShowMenu(bar, id);
}

void DesignerApp::ShowMenu(LUI::MenuBar& bar, unsigned int id)
{
    const bool visual = m_model && !m_sourcePending;
    const bool edit = EditTarget() != nullptr;
    LUI::PopupMenu menu;
    switch (id)
    {
    case 1:
        menu.AddItem(DesignerCommand::New, L"新建(&N)", L"Plus", L"Ctrl+N");
        menu.AddItem(DesignerCommand::Open, L"打开(&O)...", L"Folder", L"Ctrl+O");
        menu.AddItem(DesignerCommand::Save, L"保存(&S)", L"Check", L"Ctrl+S");
        menu.AddItem(DesignerCommand::SaveAs, L"另存为...", L"File", L"Ctrl+Shift+S");
        menu.AddSeparator();
        menu.AddItem(DesignerCommand::Exit, L"退出(&X)", L"Close", L"Alt+F4");
        break;
    case 2:
        menu.AddItem(DesignerCommand::Undo, L"撤销(&U)", L"Left", L"Ctrl+Z", edit || (!m_sourcePending && m_history.UndoCandidate()));
        menu.AddItem(DesignerCommand::Redo, L"重做(&R)", L"Right", L"Ctrl+Y", edit || (!m_sourcePending && m_history.RedoCandidate()));
        menu.AddSeparator();
        menu.AddItem(DesignerCommand::Cut, L"剪切", L"", L"Ctrl+X", edit);
        menu.AddItem(DesignerCommand::Copy, L"复制", L"Copy", L"Ctrl+C", edit);
        menu.AddItem(DesignerCommand::Paste, L"粘贴", L"", L"Ctrl+V", edit);
        menu.AddItem(DesignerCommand::SelectAll, L"全选", L"Check", L"Ctrl+A", edit);
        menu.AddSeparator();
        menu.AddItem(DesignerCommand::Delete, L"删除选中节点", L"Delete", L"Del", visual && m_selection > 0);
        break;
    case 3:
        menu.AddItem(DesignerCommand::ToggleSource, L"XAML 编辑区", m_shell->SourceVisible() ? L"Check" : L"", L"F8");
        menu.AddItem(DesignerCommand::ResetLayout, L"恢复默认分区大小", L"Refresh");
        menu.AddSeparator();
        menu.AddItem(DesignerCommand::FoldSource, L"XAML 全部折叠", L"Up");
        menu.AddItem(DesignerCommand::UnfoldSource, L"XAML 全部展开", L"Down");
        break;
    case 4:
        menu.AddItem(DesignerCommand::ApplySource, L"应用 XAML 到画布", L"Check", L"Ctrl+Enter");
        menu.AddItem(DesignerCommand::FormatSource, L"格式化 XAML", L"ControlTextBox", L"Ctrl+Shift+F");
        menu.AddSeparator();
        menu.AddItem(DesignerCommand::MoveUp, L"节点上移", L"Up", L"Alt+Up", visual && m_selection > 0);
        menu.AddItem(DesignerCommand::MoveDown, L"节点下移", L"Down", L"Alt+Down", visual && m_selection > 0);
        break;
    case 5:
        menu.AddItem(DesignerCommand::Preview, L"运行预览(&R)", L"Right", L"F5");
        menu.AddItem(DesignerCommand::ClosePreview, L"关闭预览", L"Close", L"", m_preview != nullptr);
        break;
    case 6:
        menu.AddItem(DesignerCommand::Assets, L"选择资源 ZIP...", L"Folder");
        menu.AddItem(DesignerCommand::EditPassword, L"资源包密码...", L"ControlTextBox");
        menu.AddItem(DesignerCommand::ClearAssets, L"清除资源包", L"Delete", L"", !m_assetsPath.IsEmpty());
        break;
    case 7:
        menu.AddItem(DesignerCommand::About, L"关于 LumaDesigner", L"Info");
        break;
    }
    const LUI::Rect item = bar.ItemBounds(id);
    menu.Show(m_window, {item.x, item.y + item.height}, MenuCommand, this, &bar);
}

void DesignerApp::MenuCommand(unsigned int command, void* context)
{
    DesignerApp* self = static_cast<DesignerApp*>(context);
    // PopupMenu invokes before its delayed close. Execute after dismissal.
    ::PostMessageW(self->m_hwnd, CommandMessage, command, 1);
}

void DesignerApp::Accelerator(LUI::Window&, unsigned int command, void* context)
{
    DesignerApp* self = static_cast<DesignerApp*>(context);
    // A resource password dialog must not permit background document commands.
    if (self->m_assetDialog && self->m_assetDialog->IsOpen())
        return;
    self->m_menuFocus = self->m_window.FocusedElement();
    ::PostMessageW(self->m_hwnd, CommandMessage, command, 0);
}

void DesignerApp::ResourceButton(LUI::Button& sender, LUI::RoutedEventArgs&, void* context)
{
    DesignerApp* self = static_cast<DesignerApp*>(context);
    ::PostMessageW(self->m_hwnd, CommandMessage,
                   sender.Name() == L"applyResources" ? DesignerCommand::AssetsApply : DesignerCommand::AssetsCancel, 0);
}

LUI::UIElement* DesignerApp::EditTarget() const
{
    LUI::UIElement* focused = m_menuFocus ? m_menuFocus : m_window.FocusedElement();
    if (focused == m_codeEditor || focused == m_password || (m_properties && m_properties->IsEditing(focused)))
        return focused;
    return nullptr;
}

bool DesignerApp::EditingText() const
{
    return EditTarget() != nullptr;
}

void DesignerApp::SaveMenuFocus()
{
    LUI::UIElement* focused = m_window.FocusedElement();
    if (focused != m_shell->Menu() && !m_window.HasPopup())
        m_menuFocus = focused;
}

void DesignerApp::Execute(unsigned int command)
{
    LUI::UIElement* target = EditTarget();
    const bool code = target && target == m_codeEditor;
    LUI::TextBox* input = dynamic_cast<LUI::TextBox*>(target);
    switch (command)
    {
    case DesignerCommand::New:
        NewDocument();
    break;
    case DesignerCommand::Open:
        OpenDocument();
    break;
    case DesignerCommand::Save:
        SaveDocument(false);
    break;
    case DesignerCommand::SaveAs:
        SaveDocument(true);
    break;
    case DesignerCommand::Preview:
        Preview();
    break;
    case DesignerCommand::ClosePreview:
        ClosePreview();
    break;
    case DesignerCommand::ApplySource:
        ApplySource();
    break;
    case DesignerCommand::FormatSource:
        FormatSource();
    break;
    case DesignerCommand::FoldSource:
        m_codeEditor->FoldAll(true);
    break;
    case DesignerCommand::UnfoldSource:
        m_codeEditor->FoldAll(false);
    break;
    case DesignerCommand::ToggleSource:
        m_shell->SetSourceVisible(!m_shell->SourceVisible());
        break;
    case DesignerCommand::ResetLayout:
        m_shell->ResetSizes();
    break;
    case DesignerCommand::Assets:
        SelectAssets();
        if (!m_assetsPath.IsEmpty())
            m_assetDialog->Open();
        break;
    case DesignerCommand::EditPassword:
        m_assetDialog->Open();
    break;
    case DesignerCommand::AssetsApply:
        m_assetDialog->Close();
    ApplySource();
    break;
    case DesignerCommand::AssetsCancel:
        m_assetDialog->Close();
    break;
    case DesignerCommand::ClearAssets:
        m_assetsPath.Clear();
        m_password->SetText(L"");
        SetStatus(L"资源包已清除；使用布局菜单应用源码。");
        break;
    case DesignerCommand::Undo:
    case DesignerCommand::Redo:
        if (code)
            m_codeEditor->UndoEdit(command == DesignerCommand::Redo);
        else if (input)
            input->ExecuteEditCommand(command == DesignerCommand::Redo ? LUI::TextEditCommand::Redo : LUI::TextEditCommand::Undo);
        else
            Undo(command == DesignerCommand::Redo);
        break;
    case DesignerCommand::Copy:
        if (code)
            m_codeEditor->Copy();
        else if (input)
            input->Copy();
        break;
    case DesignerCommand::Cut:
        if (code)
            m_codeEditor->Copy(true);
        else if (input)
            input->Cut();
        break;
    case DesignerCommand::Paste:
        if (code)
            m_codeEditor->Paste();
        else if (input)
            input->Paste();
        break;
    case DesignerCommand::SelectAll:
        if (code)
            m_codeEditor->Select(0, -1);
        else if (input)
            input->SelectAll();
        break;
    case DesignerCommand::Delete:
        DeleteSelection();
    break;
    case DesignerCommand::MoveUp:
        ReorderSelection(false);
    break;
    case DesignerCommand::MoveDown:
        ReorderSelection(true);
    break;
    case DesignerCommand::Exit:
        m_window.Close();
    break;
    case DesignerCommand::About:
        ::MessageBoxW(m_hwnd, L"LumaDesigner v1.20.25\nLumaUI MenuBar / Splitter / TreeView / ListView / TextBox\n自绘 XAML 编辑器与设计画布，共用 LumaUI 渲染和输入。",
                      L"关于 LumaDesigner", MB_OK | MB_ICONINFORMATION);
        break;
    default:
        break;
    }
    const bool editingCommand = command == DesignerCommand::Copy || command == DesignerCommand::Cut ||
        command == DesignerCommand::Paste || command == DesignerCommand::SelectAll ||
        command == DesignerCommand::Undo || command == DesignerCommand::Redo;
    if (target && editingCommand && target->OwningWindow() == &m_window)
        target->Focus();
    m_menuFocus = nullptr;
}

void DesignerApp::SetStatus(const LKT::String& text)
{
    if (m_shell)
        m_shell->SetStatus(text);
}

void DesignerApp::UpdateTitle()
{
    LKT::String title(L"LumaDesigner v1.20.25 · ");
    title.Append(m_currentPath.IsEmpty() ? LKT::String(L"未命名.xaml") : LKT::Path::FileName(m_currentPath));
    if (m_dirty)
        title.Append(L" *");
    if (m_sourcePending)
        title.Append(L" [源码待应用]");
    m_window.SetTitle(title);
}

void DesignerApp::UpdateEnabled()
{
    const bool editing = m_model && !m_sourcePending;
    m_surface->SetEditingEnabled(editing);
    m_properties->SetEditingEnabled(editing);
    m_toolbox->SetDragAllowed(editing);
    m_outline->SetDragAllowed(editing);
}

LUI::XamlWindowLoadOptions DesignerApp::LoadOptions(LUI::XamlDiagnostic* diagnostic) const
{
    LUI::XamlWindowLoadOptions options;
    options.quitOnClose = false;
    options.strictAttributes = true;
    options.diagnostic = diagnostic;
    options.assetBaseDirectory = m_currentPath.IsEmpty() ? DesignerDocument::ExecutableDirectory() : LKT::Path::Parent(m_currentPath);
    options.assetZipPath = m_assetsPath;
    options.zipPassword = m_password->Text();
    return options;
}

void DesignerApp::SourceChanged(DesignerCodeEditor& editor, void* context)
{
    DesignerApp* self = static_cast<DesignerApp*>(context);
    if (self->m_loading)
        return;
    const LKT::String& source = editor.Text();
    self->m_dirty = source != self->m_savedText;
    self->m_sourcePending = !self->m_model || source != self->m_model->Source();
    self->UpdateTitle();
    self->UpdateEnabled();
    self->SetStatus(L"源码已修改：Ctrl+Enter 应用；错误时保留旧画面。");
}

void DesignerApp::RebuildToolbox()
{
    m_toolbox->ClearNodes();
    delete[] m_toolIds;
    m_toolCount = DesignerCatalog::Count() * 2 + 8;
    m_toolIds = new int[m_toolCount];
    for (int i = 0; i < m_toolCount; ++i)
        m_toolIds[i] = -1;
    int category = -1;
    LKT::String previous;
    for (int i = 0; i < DesignerCatalog::Count(); ++i)
    {
        const DesignerControlInfo* control = DesignerCatalog::At(i);
        if (previous != control->category)
        {
            previous = control->category;
            category = m_toolbox->AddNode(previous);
            m_toolbox->SetNodeIcon(category, DesignerIcons::ForCategory(previous));
            m_toolbox->SetNodeSelectable(category, false);
            m_toolbox->SetNodeExpanded(category, true);
        }
        const int row = m_toolbox->AddNode(control->label, category);
        if (row >= 0 && row < m_toolCount)
            m_toolIds[row] = i;
        m_toolbox->SetNodeIcon(row, DesignerIcons::ForTag(control->tag));
        m_toolbox->SetNodeLeaf(row, true);
    }
}

void DesignerApp::RebuildOutline()
{
    m_selecting = true;
    m_outline->ClearNodes();
    delete[] m_treeItems;
    m_treeCount = m_model ? m_model->Count() : 0;
    m_treeItems = m_treeCount ? new int[m_treeCount] : nullptr;
    for (int i = 0; i < m_treeCount; ++i)
    {
        const DesignerNode* node = m_model->Node(i);
        LKT::String label = node->tag;
        if (!node->Value(L"Name").IsEmpty())
            label.Append(LKT::String(L"  #") + node->Value(L"Name"));
        else if (!node->Value(L"Header").IsEmpty())
            label.Append(LKT::String(L"  ") + node->Value(L"Header"));
        if (node->tag == L"FloatPanel")
        {
            const LKT::String target = DesignerPlacementTargets::ReferenceName(*node);
            if (!target.IsEmpty())
            {
                label.Append(LKT::String(L"  → ") + target);
            }
        }
        const int row = m_outline->AddNode(label, node->parent >= 0 ? m_treeItems[node->parent] : -1);
        m_treeItems[i] = row;
        m_outline->SetNodeIcon(row, DesignerIcons::ForTag(node->tag));
        m_outline->SetNodeExpanded(row, node->parent <= 1);
    }
    m_selecting = false;
}

void DesignerApp::TreeSelected(LUI::TreeView&, int, int row, void* context)
{
    DesignerApp* self = static_cast<DesignerApp*>(context);
    if (self->m_selecting)
        return;
    for (int i = 0; i < self->m_treeCount; ++i)
    {
        if (self->m_treeItems[i] == row)
        {
            self->SelectNode(i, false);
            break;
        }
    }
}

void DesignerApp::ToolActivated(DesignerTreeView&, int row, void* context)
{
    DesignerApp* self = static_cast<DesignerApp*>(context);
    if (row >= 0 && row < self->m_toolCount && self->m_toolIds[row] >= 0)
        ::PostMessageW(self->m_hwnd, AddMessage, self->m_toolIds[row], self->m_revision);
}

void DesignerApp::SelectNode(int index, bool syncTree)
{
    if (!m_model || !m_model->Node(index))
        return;
    m_selection = index;
    if (!m_restoringHistory)
        m_history.SetSelection(index);
    m_surface->Select(index);
    if (syncTree && index < m_treeCount)
    {
        m_selecting = true;
        int parent = m_model->Node(index)->parent;
        while (parent >= 0)
        {
            m_outline->SetNodeExpanded(m_treeItems[parent], true);
            parent = m_model->Node(parent)->parent;
        }
        m_outline->SetSelectedIndex(m_treeItems[index]);
        m_outline->ScrollToNode(m_treeItems[index]);
        m_selecting = false;
    }
    UpdateInspector();
    UpdateEnabled();
}

void DesignerApp::UpdateInspector()
{
    LKT::String bounds;
    if (LUI::UIElement* element = m_surface->Element(m_selection))
    {
        const LUI::Rect rect = element->Bounds();
        wchar_t buffer[128]{};
        swprintf_s(buffer, 128, L"%.1f, %.1f / %.1f × %.1f DIP", rect.x, rect.y, rect.width, rect.height);
        bounds = buffer;
    }
    else
        bounds = L"窗口或非可视节点";
    m_properties->Show(m_model, m_selection, bounds);
}

void DesignerApp::CancelToolDrag()
{
    m_dragPalette = m_dragNode = -1;
    m_dropAccepted = false;
    if (m_surface)
        m_surface->ClearDropSite();
    ClearTreeDrop();
}

DesignerTreeDropTarget DesignerApp::TreeDropAt(POINT screen) const
{
    DesignerTreeDropTarget invalid;
    if (!m_model || m_sourcePending || m_dragNode <= 0)
        return invalid;
    const LUI::Point point = m_window.ScreenPixelToClientDip(screen);
    const int row = m_outline->HitTestNode(point);
    int node = -1;
    for (int i = 0; i < m_treeCount; ++i)
    {
        if (m_treeItems[i] == row)
        {
            node = i;
            break;
        }
    }
    if (node < 0)
        return invalid;
    const LUI::Rect bounds = m_outline->NodeBounds(row);
    DesignerTreeDropMode mode = DesignerTreeDropMode::Child;
    if (point.y < bounds.y + bounds.height * 0.25f)
        mode = DesignerTreeDropMode::Before;
    else if (point.y >= bounds.y + bounds.height * 0.75f)
        mode = DesignerTreeDropMode::After;
    return DesignerTreeDrop::Resolve(*m_model, m_dragNode, node, mode);
}

void DesignerApp::ShowTreeDrop(POINT screen)
{
    const DesignerTreeDropTarget target = TreeDropAt(screen);
    const int row = target.hit >= 0 && target.hit < m_treeCount ? m_treeItems[target.hit] : -1;
    if (row != m_treeHover)
    {
        m_treeHover = row;
        m_treeHoverSince = ::GetTickCount64();
    }
    const int edge = target.mode == DesignerTreeDropMode::Child ? 0 : (target.mode == DesignerTreeDropMode::Before ? -1 : 1);
    m_outline->SetDropMark(row, edge, target.parent >= 0);
    m_dropAccepted = target.parent >= 0;
    if (m_dropAccepted)
        SetStatus(target.placementTarget ? L"松开：设置为浮层依附范围，不改变 XAML 父子关系。拖到 Window 可解除依附。" :
            (edge ? L"松开：插入为相邻同级节点。" : L"松开：作为该节点的最后一个子控件。"));
    else if (!target.error.IsEmpty())
        SetStatus(target.error);
}

void DesignerApp::ClearTreeDrop()
{
    if (m_outline)
        m_outline->SetDropMark(-1, 0, false);
    m_treeHover = -1;
    m_treeHoverSince = 0;
}

bool DesignerApp::TreeDrag(DesignerTreeView& tree, DesignerTreeView::DragPhase phase, int node,
                          LUI::Point point, void* context)
{
    return static_cast<DesignerApp*>(context)->HandleTreeDrag(tree, phase, node, point);
}

void DesignerApp::UpdateDrag(POINT screen)
{
    const LUI::Point point = m_window.ScreenPixelToClientDip(screen);
    if (m_dragNode >= 0 && m_outline->Bounds().Contains(point))
    {
        m_surface->ClearDropSite();
        ShowTreeDrop(screen);
    }
    else
    {
        ClearTreeDrop();
        const DesignerDropSite site = CurrentDrop(screen);
        m_surface->ShowDropSite(site);
        m_dropAccepted = site.parent >= 0;
    }
}

bool DesignerApp::HandleTreeDrag(DesignerTreeView& tree, DesignerTreeView::DragPhase phase, int row, LUI::Point point)
{
    const POINT screen = m_window.ClientDipToScreen(point);
    if (phase == DesignerTreeView::DragPhase::Begin)
    {
        CancelToolDrag();
        if (m_sourcePending || !m_model)
            return false;
        if (&tree == m_toolbox)
        {
            if (row < 0 || row >= m_toolCount || m_toolIds[row] < 0)
                return false;
            m_dragPalette = m_toolIds[row];
        }
        else
        {
            for (int i = 1; i < m_treeCount; ++i)
                if (m_treeItems[i] == row)
                {
                    m_dragNode = i;
                    break;
                }
            if (m_dragNode < 0)
                return false;
        }
        m_dragRevision = m_revision;
        return true;
    }
    if (phase == DesignerTreeView::DragPhase::Cancel || m_dragRevision != m_revision)
    {
        CancelToolDrag();
        return false;
    }
    if (phase == DesignerTreeView::DragPhase::Tick)
    {
        const ULONGLONG now = ::GetTickCount64();
        if (m_treeHover >= 0 && m_treeHoverSince && now - m_treeHoverSince >= 600)
        {
            m_outline->SetNodeExpanded(m_treeHover, true);
            m_treeHoverSince = 0;
        }
        if (m_dragNode >= 0 && now - m_lastTreeScroll >= 80 && m_outline->Bounds().Contains(point))
        {
            m_lastTreeScroll = now;
            const LUI::Rect bounds = m_outline->Bounds();
            if (point.y < bounds.y + 20)
                m_outline->SetVerticalOffset(m_outline->VerticalOffset() - 28);
            else if (point.y > bounds.y + bounds.height - 20)
                m_outline->SetVerticalOffset(m_outline->VerticalOffset() + 28);
            UpdateDrag(screen);
            tree.SetDropAccepted(m_dropAccepted);
        }
        return m_dropAccepted;
    }
    UpdateDrag(screen);
    if (phase == DesignerTreeView::DragPhase::End)
    {
        m_pendingPalette = m_dragPalette;
        m_pendingNode = m_dragNode;
        m_pendingSite = CurrentDrop(screen);
        m_pendingTree = TreeDropAt(screen);
        m_pendingInTree = m_dragNode >= 0 && m_outline->Bounds().Contains(point);
        m_pendingRevision = m_revision;
        m_hasDrop = m_dropAccepted;
        CancelToolDrag();
        if (m_hasDrop)
            ::PostMessageW(m_hwnd, DropMessage, 0, 0);
    }
    return m_dropAccepted;
}

void DesignerApp::CompleteDrop()
{
    if (!m_hasDrop || m_pendingRevision != m_revision)
        return;
    m_hasDrop = false;
    if (m_pendingInTree)
        CommitTreeDrop(m_pendingNode, m_pendingTree);
    else if (m_pendingPalette >= 0)
        AddControl(m_pendingPalette, m_pendingSite);
    else if (m_pendingNode > 0)
        MoveNode(m_pendingNode, m_pendingSite);
}

LRESULT CALLBACK DesignerApp::SubclassProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam,
                                           UINT_PTR, DWORD_PTR context)
{
    return reinterpret_cast<DesignerApp*>(context)->WndProc(hwnd, message, wParam, lParam);
}

LRESULT DesignerApp::WndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case CommandMessage:
        // Let the popup's own deferred dismissal complete before replacing any
        // source/preview tree or showing a system file dialog.
        if (lParam && m_window.HasPopup())
        {
            m_window.ClosePopup();
            ::PostMessageW(hwnd, CommandMessage, wParam, 0);
        }
        else
            Execute(static_cast<unsigned int>(wParam));
        return 0;
    case DropMessage:
        CompleteDrop();
        return 0;
    case AddMessage:
        if (static_cast<unsigned int>(lParam) == m_revision)
            AddAtSelection(static_cast<int>(wParam));
        return 0;
    case DesignerCodeEditor::ApplyMessage:
        ApplySource();
    return 0;
    case DesignerCodeEditor::FormatMessage:
        FormatSource();
    return 0;
    case DesignerSurface::SelectionMessage:
        SelectNode(static_cast<int>(wParam));
    return 0;
    case DesignerSurface::GestureMessage:
        ApplyGesture();
    return 0;
    case DesignerSurface::DeleteMessage:
        DeleteSelection();
    return 0;
    case DesignerPropertyList::CommandMessage:
        m_properties->ProcessCommand(static_cast<unsigned int>(wParam), static_cast<unsigned int>(lParam));
        return 0;
    case DesignerShell::LayoutMessage:
        if (m_shell)
            m_shell->NormalizeSizes();
        return 0;
    case DesignerShell::ToggleSourceMessage:
        m_shell->SetSourceVisible(false);
        return 0;
    case WM_SIZE:
    case WM_DPICHANGED:
    {
        const LRESULT result = ::DefSubclassProc(hwnd, message, wParam, lParam);
        if (m_shell)
            m_shell->RequestNormalize();
        return result;
    }
    case WM_GETMINMAXINFO:
    {
        const LRESULT result = ::DefSubclassProc(hwnd, message, wParam, lParam);
        MINMAXINFO* info = reinterpret_cast<MINMAXINFO*>(lParam);
        if (info)
            info->ptMinTrackSize =
        {
            Scale(1060), Scale(680)
        };
        return result;
    }
    case WM_LBUTTONDOWN:
    {
        const LUI::Point point{m_window.PixelsToDipValue(static_cast<float>(GET_X_LPARAM(lParam))),
                               m_window.PixelsToDipValue(static_cast<float>(GET_Y_LPARAM(lParam)))};
        if (m_shell && m_shell->Menu()->Bounds().Contains(point))
            SaveMenuFocus();
        break;
    }
    case WM_SYSKEYDOWN:
    case WM_KEYDOWN:
        if (wParam == VK_MENU || wParam == VK_F10)
            SaveMenuFocus();
        break;
    case WM_CLOSE:
        if (!ConfirmDiscard())
            return 0;
        break;
    case WM_DESTROY:
        m_loading = true;
        ClosePreview();
        break;
    case WM_NCDESTROY:
        ::RemoveWindowSubclass(hwnd, SubclassProc, 1);
        m_hwnd = nullptr;
        break;
    }
    return ::DefSubclassProc(hwnd, message, wParam, lParam);
}
