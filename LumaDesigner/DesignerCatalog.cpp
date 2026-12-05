#include "DesignerCatalog.h"
#include <wchar.h>
#include <wctype.h>
#include <math.h>

namespace
{
    const DesignerControlInfo Controls[] = {
        {L"布局容器", L"Grid", L"Grid · 行列", L"<Grid Name=\"$NAME$\" Width=\"380\" Height=\"220\" Rows=\"*,*\" Columns=\"*,*\" Back=\"#FFF3F6FC\" />"},
        {L"布局容器", L"StackPanel", L"StackPanel · 顺序排列", L"<StackPanel Name=\"$NAME$\" Width=\"300\" Height=\"180\" Padding=\"12\" Spacing=\"10\" Back=\"#FFF3F6FC\" />"},
        {L"布局容器", L"Canvas", L"Canvas · 自由定位", L"<Canvas Name=\"$NAME$\" Width=\"400\" Height=\"240\" Back=\"#FFF5F7FA\" />"},
        {L"布局容器", L"WrapPanel", L"WrapPanel · 紧凑排列", L"<WrapPanel Name=\"$NAME$\" Width=\"360\" Height=\"200\" Padding=\"12\" HorizontalSpacing=\"8\" VerticalSpacing=\"8\" Back=\"#FFF3F6FC\" />"},
        {L"布局容器", L"Border", L"Border · 边框容器", L"<Border Name=\"$NAME$\" Width=\"280\" Height=\"160\" Padding=\"12\" BorderThickness=\"1\" CornerRadius=\"8\" />"},
        {L"布局容器", L"ScrollViewer", L"ScrollViewer · 滚动容器", L"<ScrollViewer Name=\"$NAME$\" Width=\"320\" Height=\"220\" HorizontalScrollEnabled=\"False\"><StackPanel Padding=\"12\" Spacing=\"8\" /></ScrollViewer>"},
        {L"布局容器", L"GroupBox", L"GroupBox · 分组", L"<GroupBox Name=\"$NAME$\" Header=\"设置\" Width=\"300\" Height=\"180\"><StackPanel Margin=\"16\" Spacing=\"8\" /></GroupBox>"},
        {L"布局容器", L"Splitter", L"Splitter · 分割", L"<Splitter Name=\"$NAME$\" Width=\"420\" Height=\"200\"><SplitterPanel Size=\"160\"><TextBlock Text=\"左面板\" Margin=\"12\" /></SplitterPanel><SplitterPanel><TextBlock Text=\"右面板\" Margin=\"12\" /></SplitterPanel></Splitter>"},
        {L"布局容器", L"SplitterPanel", L"SplitterPanel · 分割面板", L"<SplitterPanel Name=\"$NAME$\" Size=\"160\"><Grid /></SplitterPanel>"},
        {L"布局容器", L"TabControl", L"TabControl · 标签页", L"<TabControl Name=\"$NAME$\" Width=\"420\" Height=\"240\"><TabItem Header=\"第一页\" Padding=\"12\"><TextBlock Text=\"从结构树选择页面内容\" /></TabItem><TabItem Header=\"第二页\" Padding=\"12\" /></TabControl>"},
        {L"布局容器", L"TabItem", L"TabItem · 页面", L"<TabItem Name=\"$NAME$\" Header=\"新页面\" Padding=\"12\" />"},
        {L"布局容器", L"Collapse", L"Collapse · 折叠组", L"<Collapse Name=\"$NAME$\" Width=\"320\" ActiveKeys=\"first\"><CollapseItem Key=\"first\" Header=\"设置\"><StackPanel Spacing=\"8\"><TextBox Placeholder=\"输入内容\" Height=\"36\" /></StackPanel></CollapseItem></Collapse>"},
        {L"布局容器", L"CollapseItem", L"CollapseItem · 折叠项", L"<CollapseItem Name=\"$NAME$\" Key=\"$NAME$\" Header=\"新分组\"><StackPanel /></CollapseItem>"},
        {L"文本与按钮", L"Button", L"Button · 按钮", L"<Button Name=\"$NAME$\" Text=\"按钮\" Width=\"112\" Height=\"38\" />"},
        {L"文本与按钮", L"TextBlock", L"TextBlock · 文本", L"<TextBlock Name=\"$NAME$\" Text=\"双击属性值即可修改\" Width=\"240\" TextWrapping=\"True\" FontSize=\"16\" />"},
        {L"文本与按钮", L"Icon", L"Icon · SVG 图标", L"<Icon Name=\"$NAME$\" Icon=\"Star\" Width=\"36\" Height=\"36\" IconSize=\"28\" />"},
        {L"文本与按钮", L"ImageControl", L"ImageControl · 图片", L"<ImageControl Name=\"$NAME$\" Width=\"200\" Height=\"130\" Stretch=\"Uniform\" />"},
        {L"文本与按钮", L"Separator", L"Separator · 分割线", L"<Separator Name=\"$NAME$\" Width=\"220\" Height=\"2\" />"},
        {L"输入与选择", L"TextBox", L"TextBox · 输入框", L"<TextBox Name=\"$NAME$\" Width=\"220\" Height=\"38\" Placeholder=\"请输入内容\" />"},
        {L"输入与选择", L"CodeEditor", L"CodeEditor · 代码编辑器", L"<CodeEditor Name=\"$NAME$\" Language=\"Cpp\" Width=\"480\" Height=\"280\" Text=\"int main() {&#10;    return 0;&#10;}\" />"},
        {L"输入与选择", L"ComboBox", L"ComboBox · 下拉框", L"<ComboBox Name=\"$NAME$\" Width=\"220\" Height=\"38\" Items=\"选项一|选项二|选项三\" SelectedIndex=\"0\" />"},
        {L"输入与选择", L"CheckBox", L"CheckBox · 复选框", L"<CheckBox Name=\"$NAME$\" Text=\"复选框\" Width=\"160\" Height=\"34\" />"},
        {L"输入与选择", L"RadioButton", L"RadioButton · 单选框", L"<RadioButton Name=\"$NAME$\" Text=\"单选项\" GroupName=\"options\" Width=\"160\" Height=\"34\" />"},
        {L"输入与选择", L"RadioGroup", L"RadioGroup · 单选组", L"<RadioGroup Name=\"$NAME$\" Width=\"280\" Height=\"40\"><RadioButton Text=\"选项一\" /><RadioButton Text=\"选项二\" /></RadioGroup>"},
        {L"输入与选择", L"ToggleSwitch", L"ToggleSwitch · 开关", L"<ToggleSwitch Name=\"$NAME$\" Width=\"64\" Height=\"32\" />"},
        {L"输入与选择", L"Slider", L"Slider · 滑块", L"<Slider Name=\"$NAME$\" Width=\"240\" Height=\"36\" Value=\"35\" />"},
        {L"输入与选择", L"DatePicker", L"DatePicker · 日期", L"<DatePicker Name=\"$NAME$\" Width=\"220\" Height=\"38\" />"},
        {L"输入与选择", L"ColorPicker", L"ColorPicker · 颜色", L"<ColorPicker Name=\"$NAME$\" Width=\"160\" Height=\"38\" />"},
        {L"数据展示", L"ListView", L"ListView · 列表", L"<ListView Name=\"$NAME$\" Width=\"280\" Height=\"180\" View=\"List\" ListLayout=\"SingleColumn\" Items=\"项目一|项目二|项目三\" />"},
        {L"数据展示", L"TreeView", L"TreeView · 树", L"<TreeView Name=\"$NAME$\" Width=\"240\" Height=\"200\"><TreeViewItem Header=\"分类\" IsExpanded=\"True\"><TreeViewItem Header=\"项目一\" /><TreeViewItem Header=\"项目二\" /></TreeViewItem></TreeView>"},
        {L"数据展示", L"DataGrid", L"DataGrid · 表格", L"<DataGrid Name=\"$NAME$\" Width=\"400\" Height=\"180\" Columns=\"名称:180|状态:120\" />"},
        {L"数据展示", L"ProgressBar", L"ProgressBar · 进度", L"<ProgressBar Name=\"$NAME$\" Width=\"240\" Height=\"26\" Value=\"65\" ShowInfo=\"True\" />"},
        {L"数据展示", L"Rate", L"Rate · 评分", L"<Rate Name=\"$NAME$\" Width=\"180\" Height=\"36\" Value=\"3\" />"},
        {L"导航与复合", L"Navigation", L"Navigation · 导航", L"<Navigation Name=\"$NAME$\" Mode=\"Inline\" Width=\"220\" Height=\"180\"><NavigationItem Key=\"home\" Label=\"首页\" Icon=\"Home\" /><NavigationSubMenu Key=\"settings\" Label=\"设置\" Icon=\"Settings\"><NavigationItem Key=\"profile\" Label=\"个人资料\" /></NavigationSubMenu></Navigation>"},
        {L"导航与复合", L"MenuBar", L"MenuBar · 菜单栏", L"<MenuBar Name=\"$NAME$\" Width=\"320\" Height=\"36\" Items=\"文件|编辑|查看\" />"},
        {L"导航与复合", L"Breadcrumb", L"Breadcrumb · 路径", L"<Breadcrumb Name=\"$NAME$\" Width=\"340\" Height=\"36\" Path=\"Home/Documents\" />"},
        {L"导航与复合", L"Carousel", L"Carousel · 轮播", L"<Carousel Name=\"$NAME$\" Width=\"320\" Height=\"160\"><Border Back=\"#FFDCEAFF\"><TextBlock Text=\"第一页\" Margin=\"16\" /></Border><Border Back=\"#FFE8F5E9\"><TextBlock Text=\"第二页\" Margin=\"16\" /></Border></Carousel>"},
        {L"导航与复合", L"Timeline", L"Timeline · 时间线", L"<Timeline Name=\"$NAME$\" Width=\"300\" Height=\"180\"><TimelineItem Title=\"创建\" Text=\"第一步\" /><TimelineItem Title=\"完成\" Text=\"第二步\" /></Timeline>"},
        {L"导航与复合", L"Anchor", L"Anchor · 锚点", L"<Anchor Name=\"$NAME$\" Width=\"220\" Height=\"120\"><AnchorItem Title=\"概览\" /><AnchorItem Title=\"设置\" /></Anchor>"},
        {L"浮层", L"FloatPanel", L"FloatPanel · 悬浮面板", L"<FloatPanel Name=\"$NAME$\" Mode=\"Fixed\" Anchor=\"TopRight\" Width=\"240\" Height=\"160\" Title=\"悬浮面板\" Padding=\"12\"><Button Text=\"操作\" Height=\"36\" /></FloatPanel>"}
    };

    bool HasType(const wchar_t* types, const LKT::String& tag)
    {
        const wchar_t* first = types;
        while (*first)
        {
            const wchar_t* end = wcschr(first, L'|');
            if (!end)
                end = first + wcslen(first);
            if (tag == LKT::String(first, static_cast<LKT::usize>(end - first)))
                return true;
            first = *end ? end + 1 : end;
        }
        return false;
    }

    using Kind = DesignerValueKind;
    const DesignerPropertyInfo Properties[] = {
        {L"*", L"标识", L"Name", L"", Kind::Text, L""},
        {L"Window", L"窗口", L"Title", L"LumaUI", Kind::Text, L""},
        {L"Window", L"窗口", L"Theme", L"Dark", Kind::Choice, L"Dark|Light|OceanBlue|NeonViolet|CrimsonEmber|MintTeal|SunsetSurf|OrchidHaze|SolarBloom|PearlSilk"},
        {L"Window", L"窗口", L"CustomCaption", L"True", Kind::Boolean, L"True|False"},
        {L"Window", L"窗口", L"SystemCaptionButtons", L"False", Kind::Boolean, L"True|False"},
        {L"Window", L"窗口", L"CaptionHeight", L"40", Kind::NonNegative, L""},
        {L"Window", L"窗口", L"ShowFpsOverlay", L"False", Kind::Boolean, L"True|False"},
        {L"*|Window", L"尺寸与位置", L"Width", L"Auto", Kind::Dimension, L""},
        {L"*|Window", L"尺寸与位置", L"Height", L"Auto", Kind::Dimension, L""},
        {L"*", L"尺寸与位置", L"Margin", L"0", Kind::Thickness, L""},
        {L"*", L"尺寸与位置", L"HorizontalAlignment", L"Stretch", Kind::Choice, L"Stretch|Left|Center|Right"},
        {L"*", L"尺寸与位置", L"VerticalAlignment", L"Stretch", Kind::Choice, L"Stretch|Top|Center|Bottom"},
        {L"*", L"尺寸与位置", L"Canvas.Left", L"0", Kind::Number, L""},
        {L"*", L"尺寸与位置", L"Canvas.Top", L"0", Kind::Number, L""},
        {L"*", L"尺寸与位置", L"Grid.Row", L"0", Kind::Integer, L""},
        {L"*", L"尺寸与位置", L"Grid.Column", L"0", Kind::Integer, L""},
        {L"*", L"尺寸与位置", L"Grid.RowSpan", L"1", Kind::Integer, L""},
        {L"*", L"尺寸与位置", L"Grid.ColumnSpan", L"1", Kind::Integer, L""},
        {L"Grid|StackPanel|WrapPanel|Border|SplitterPanel|Button|TextBox|Edit|CodeEditor|TextBlock|FloatPanel", L"布局", L"Padding", L"0", Kind::Thickness, L""},
        {L"Grid|SplitterPanel", L"布局", L"Rows", L"*", Kind::Text, L""},
        {L"Grid|SplitterPanel", L"布局", L"Columns", L"*", Kind::Text, L""},
        {L"StackPanel|WrapPanel|Splitter|RadioGroup|Timeline", L"布局", L"Orientation", L"Vertical", Kind::Choice, L"Vertical|Horizontal"},
        {L"StackPanel|TabItem|FloatPanel", L"布局", L"Spacing", L"0", Kind::NonNegative, L""},
        {L"WrapPanel", L"布局", L"HorizontalSpacing", L"0", Kind::NonNegative, L""},
        {L"WrapPanel", L"布局", L"VerticalSpacing", L"0", Kind::NonNegative, L""},
        {L"WrapPanel", L"布局", L"ItemWidth", L"Auto", Kind::Dimension, L""},
        {L"WrapPanel", L"布局", L"ItemHeight", L"Auto", Kind::Dimension, L""},
        {L"ScrollViewer", L"布局", L"HorizontalScrollEnabled", L"True", Kind::Boolean, L"True|False"},
        {L"*|Window", L"外观", L"Back", L"", Kind::Color, L""},
        {L"*", L"外观", L"BorderColor", L"", Kind::Color, L""},
        {L"*", L"外观", L"BorderThickness", L"1", Kind::NonNegative, L""},
        {L"*", L"外观", L"CornerRadius", L"0", Kind::NonNegative, L""},
        {L"*", L"外观", L"Opacity", L"1", Kind::NonNegative, L""},
        {L"Button|TextBlock|TextBox|Edit|CodeEditor|CheckBox|RadioButton|ComboBox", L"内容", L"Text", L"", Kind::Text, L""},
        {L"Button|TextBlock|TextBox|Edit|CodeEditor|ComboBox", L"内容", L"FontSize", L"14", Kind::NonNegative, L""},
        {L"TextBlock", L"内容", L"TextWrapping", L"False", Kind::Boolean, L"True|False"},
        {L"TextBlock", L"内容", L"Ellipsis", L"False", Kind::Boolean, L"True|False"},
        {L"TextBlock", L"内容", L"EllipsisRows", L"3", Kind::Integer, L""},
        {L"TextBlock", L"内容", L"Copyable", L"False", Kind::Boolean, L"True|False"},
        {L"TextBox", L"内容", L"Placeholder", L"", Kind::Text, L""},
        {L"TextBox", L"内容", L"AcceptsReturn", L"False", Kind::Boolean, L"True|False"},
        {L"TextBox|Edit|CodeEditor", L"内容", L"IsReadOnly", L"False", Kind::Boolean, L"True|False"},
        {L"TextBox|Edit", L"代码编辑", L"CodeLanguage", L"PlainText", Kind::Choice, L"PlainText|C|Cpp|JavaScript|HTML|CSS|Python|XML"},
        {L"CodeEditor", L"代码编辑", L"Language", L"PlainText", Kind::Choice, L"PlainText|C|Cpp|JavaScript|HTML|CSS|Python|XML"},
        {L"TextBox|Edit|CodeEditor", L"代码编辑", L"CodeTabSize", L"4", Kind::Integer, L""},
        {L"TextBox|Edit|CodeEditor", L"代码编辑", L"ShowLineNumbers", L"True", Kind::Boolean, L"True|False"},
        {L"TextBox|Edit|CodeEditor", L"代码编辑", L"CodeFolding", L"True", Kind::Boolean, L"True|False"},
        {L"TextBox|Edit|CodeEditor", L"代码编辑", L"SyntaxHighlighting", L"True", Kind::Boolean, L"True|False"},
        {L"ComboBox", L"内容", L"IsEditable", L"False", Kind::Boolean, L"True|False"},
        {L"ComboBox|ListView|MenuBar", L"数据", L"Items", L"", Kind::Text, L""},
        {L"ComboBox|ListView|TreeView|DataGrid|TabControl|Carousel", L"数据", L"SelectedIndex", L"0", Kind::Number, L""},
        {L"Slider|ProgressBar|Rate", L"数据", L"Value", L"0", Kind::Number, L""},
        {L"Slider|ProgressBar", L"数据", L"Minimum", L"0", Kind::Number, L""},
        {L"Slider|ProgressBar", L"数据", L"Maximum", L"100", Kind::Number, L""},
        {L"CheckBox|RadioButton|ToggleSwitch", L"数据", L"IsChecked", L"False", Kind::Boolean, L"True|False"},
        {L"GroupBox|TabItem|CollapseItem", L"内容", L"Header", L"", Kind::Text, L""},
        {L"ImageControl|Image", L"内容", L"Source", L"", Kind::Text, L""},
        {L"ImageControl|Image", L"内容", L"Stretch", L"Uniform", Kind::Choice, L"None|Fill|Uniform|UniformToFill"},
        {L"Button|Icon|TabItem|CollapseItem", L"内容", L"Icon", L"", Kind::Text, L""},
        {L"Icon", L"外观", L"HoverColor", L"", Kind::Color, L""},
        {L"Icon", L"外观", L"PressedColor", L"", Kind::Color, L""},
        {L"Button", L"按钮", L"Type", L"Default", Kind::Choice, L"Default|Primary|Dashed|Text|Link"},
        {L"Button", L"按钮", L"Danger", L"False", Kind::Boolean, L"True|False"},
        {L"Button", L"按钮", L"Split", L"False", Kind::Boolean, L"True|False"},
        {L"Button", L"按钮", L"SplitIcon", L"Down", Kind::Text, L""},
        {L"*", L"交互", L"IsEnabled", L"True", Kind::Boolean, L"True|False"},
        {L"*", L"交互", L"IsTabStop", L"True", Kind::Boolean, L"True|False"},
        {L"*", L"交互", L"TabIndex", L"0", Kind::Integer, L""},
        {L"*", L"交互", L"ToolTip", L"", Kind::Text, L""},
        {L"*", L"交互", L"CaptionHitTest", L"Auto", Kind::Choice, L"Auto|Drag|Client"},
        {L"TabControl", L"标签页", L"TabPlacement", L"Top", Kind::Choice, L"Top|Bottom|Left|Right"},
        {L"TabControl", L"标签页", L"TabType", L"Line", Kind::Choice, L"Line|Card"},
        {L"Collapse", L"折叠", L"Accordion", L"False", Kind::Boolean, L"True|False"},
        {L"Collapse", L"折叠", L"ActiveKeys", L"", Kind::Text, L""},
        {L"CollapseItem", L"折叠", L"Key", L"", Kind::Text, L""},
        {L"Navigation", L"导航", L"Mode", L"Inline", Kind::Choice, L"Inline|Vertical|Horizontal"},
        {L"Navigation", L"导航", L"Collapsed", L"False", Kind::Boolean, L"True|False"},
        {L"FloatPanel", L"浮层", L"Mode", L"Fixed", Kind::Choice, L"Fixed|Free|SnapEdges|Drawer|Popover|Dialog"},
        {L"FloatPanel", L"浮层", L"Title", L"", Kind::Text, L""},
        {L"FloatPanel", L"浮层", L"IsOpen", L"True", Kind::Boolean, L"True|False"},
        {L"FloatPanel", L"浮层", L"Anchor", L"BottomRight", Kind::Choice, L"TopLeft|Top|TopRight|Left|Center|Right|BottomLeft|Bottom|BottomRight"},
        {L"FloatPanel", L"浮层", L"PlacementTarget", L"", Kind::PlacementTarget, L""},
        {L"FloatPanel", L"浮层", L"EdgeMargin", L"12", Kind::NonNegative, L""},
        {L"FloatPanel", L"浮层", L"OffsetX", L"0", Kind::Number, L""},
        {L"FloatPanel", L"浮层", L"OffsetY", L"0", Kind::Number, L""},
        {L"FloatPanel", L"浮层", L"ShowDragHandle", L"True", Kind::Boolean, L"True|False"},
        {L"FloatPanel", L"浮层", L"SnapEdges", L"Left|Right|Bottom", Kind::Text, L""},
        {L"FloatPanel", L"浮层", L"AutoHide", L"False", Kind::Boolean, L"True|False"}
    };
}

int DesignerCatalog::Count()
{
    return static_cast<int>(sizeof(Controls) / sizeof(Controls[0]));
}

const DesignerControlInfo* DesignerCatalog::At(int index)
{
    return index >= 0 && index < Count() ? &Controls[index] : nullptr;
}

bool DesignerCatalog::IsVisual(const LKT::String& tag)
{
    if (tag == L"Window" || tag == L"Badge" || tag == L"Image" || tag == L"DockManager" ||
        tag == L"DockPane" || tag == L"Watermark" || tag == L"Map" || tag == L"AnchorItem" || tag == L"TimelineItem")
        return true;
    for (int i = 0; i < Count(); ++i)
    {
        if (tag == Controls[i].tag)
            return true;
    }
    return false;
}

bool DesignerCatalog::CanContain(const LKT::String& parent, const LKT::String& child)
{
    if (child == L"Window.Caption")
        return parent == L"Window";
    if (parent == L"Window.FloatPanels")
        return child == L"FloatPanel";
    if (parent == L"Window.Badges")
        return child == L"Badge";
    if (child == L"FloatPanel" || child == L"Badge" || child == L"Window")
        return false;
    if (parent == L"TabControl")
        return child == L"TabItem";
    if (parent == L"Collapse")
        return child == L"CollapseItem";
    if (parent == L"Splitter")
        return child == L"SplitterPanel";
    if (child == L"TabItem" || child == L"CollapseItem" || child == L"SplitterPanel")
        return false;
    if (parent == L"RadioGroup")
        return child == L"RadioButton";
    return HasType(L"Window|Window.Caption|Grid|StackPanel|Canvas|WrapPanel|Border|GroupBox|ScrollViewer|TabItem|SplitterPanel|CollapseItem|FloatPanel|DockPane|Carousel|Watermark", parent)
        && IsVisual(child);
}

bool DesignerCatalog::CanInsert(const DesignerMarkup& model, int parent, const LKT::String& child, int moving)
{
    const DesignerNode* node = model.Node(parent);
    if (!node || !CanContain(node->tag, child) || (moving >= 0 && model.IsDescendant(parent, moving)))
        return false;
    if (node->tag == L"Window" && child == L"Window.Caption")
    {
        for (int i = 0; i < model.Count(); ++i)
            if (i != moving && model.Node(i)->parent == parent && model.Node(i)->tag == L"Window.Caption")
                return false;
        return true;
    }
    if (node->tag == L"Window" || node->tag == L"Window.Caption" || node->tag == L"ScrollViewer")
    {
        int children = model.DirectChildCount(parent);
        if (moving >= 0 && model.Node(moving) && model.Node(moving)->parent == parent)
            --children;
        if (children > 0)
            return false;
    }
    return true;
}

LKT::String DesignerCatalog::Instantiate(int index, const LKT::String& name)
{
    const DesignerControlInfo* control = At(index);
    if (!control)
        return LKT::String();
    LKT::String output;
    const wchar_t* p = control->xml;
    while (*p)
    {
        if (wcsncmp(p, L"$NAME$", 6) == 0)
        {
            output.Append(DesignerMarkup::Escape(name));
            p += 6;
        }
        else
            output.Append(*p++);
    }
    return output;
}

int DesignerCatalog::PropertyCount()
{
    return static_cast<int>(sizeof(Properties) / sizeof(Properties[0]));
}

const DesignerPropertyInfo* DesignerCatalog::PropertyAt(int index)
{
    return index >= 0 && index < PropertyCount() ? &Properties[index] : nullptr;
}

bool DesignerCatalog::Supports(const DesignerPropertyInfo& property, const LKT::String& tag)
{
    return (property.types[0] == L'*' && tag != L"Window" && IsVisual(tag)) || HasType(property.types, tag);
}

const DesignerPropertyInfo* DesignerCatalog::Property(const LKT::String& tag, const wchar_t* name)
{
    for (int i = 0; i < PropertyCount(); ++i)
    {
        if (wcscmp(Properties[i].name, name) == 0 && Supports(Properties[i], tag))
            return &Properties[i];
    }
    return nullptr;
}

bool DesignerCatalog::Validate(const DesignerPropertyInfo& property, const LKT::String& value, LKT::String& error)
{
    error.Clear();
    if (property.kind == Kind::Text || property.kind == Kind::PlacementTarget || value.StartsWith(L"{Binding ") || value.StartsWith(L"{StaticResource "))
        return true;
    if (property.kind == Kind::Boolean || property.kind == Kind::Choice)
    {
        if (HasType(property.choices, value))
            return true;
        error = LKT::String(L"请选择以下值：") + property.choices;
        return false;
    }
    if (property.kind == Kind::Dimension && value == L"Auto")
        return true; // UI deletes Width/Height instead of serializing unsupported Auto.
    if (property.kind == Kind::Color)
    {
        if ((value.Length() == 7 || value.Length() == 9) && value.CStr()[0] == L'#')
        {
            bool valid = true;
            for (LKT::usize i = 1; i < value.Length(); ++i)
                valid = valid && iswxdigit(value.CStr()[i]) != 0;
            if (valid)
                return true;
        }
        error = L"颜色使用 #RRGGBB、#AARRGGBB 或 {StaticResource key}。恢复默认请右键该属性。";
        return false;
    }
    const wchar_t* p = value.CStr();
    int count = 0;
    do
    {
        wchar_t* end = nullptr;
        const double number = wcstod(p, &end);
        if (p == end || !(number >= -100000 && number <= 100000))
            break;
        if ((property.kind == Kind::NonNegative || property.kind == Kind::Dimension || property.kind == Kind::Integer) && number < 0)
            break;
        if (property.kind == Kind::Integer && floor(number) != number)
            break;
        if (wcscmp(property.name, L"Opacity") == 0 && number > 1)
            break;
        if ((wcscmp(property.name, L"Grid.RowSpan") == 0 || wcscmp(property.name, L"Grid.ColumnSpan") == 0) && number < 1)
            break;
        while (iswspace(*end))
            ++end;
        ++count;
        if (!*end)
        {
            if (property.kind != Kind::Thickness || count == 1 || count == 2 || count == 4)
                return true;
            break;
        }
        if (property.kind != Kind::Thickness || *end != L',' || count >= 4)
            break;
        p = end + 1;
    } while (*p);
    error = property.kind == Kind::Thickness ? L"请输入 1、2 或 4 个以逗号分隔的数值。" :
        L"请输入有效数值（尺寸非负、索引为整数、Opacity 为 0～1）。";
    return false;
}
