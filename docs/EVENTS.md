# 事件约定与覆盖范围

## 两类入口，不混为一谈

1. **语义回调**：用于业务动作。Button 点击/分割点击，TextBox 文字/提交/校验，Selector 选择，ListView/TreeView/DataGrid 数据项操作，Tab 切换，Navigation Key 操作，FloatPanel 确认/关闭等。使用每个类的 `Set...Handler`；准确声明见 [API_INDEX](API_INDEX.md)。
2. **通用观察回调（本版新增）**：适用于不可继承的 final 控件，记录输入和已通知的属性变化。不取消或替代控件固有操作，不是 WPF 式完整隧道/冒泡系统。

```cpp
static void ObserveInput(LUI::UIElement& sender, LUI::InputEventKind kind,
                         const LUI::RoutedEventArgs& args, void* context)
{
    // args 仅在当前调用有效。回调收到 const 视图，不能阻止默认动作。
    // 需要读取 KeyEventArgs/MouseEventArgs 时，根据 kind 再转换引用。
    (void)sender; (void)kind; (void)args; (void)context;
}
static void ObserveProperty(LUI::UIElement& sender, const LKT::String& property, void*)
{
    LKT::String value;
    if (LUI::PropertyEngine::Get(sender, property, value))
    {
        // 使用 value 的拷贝；也可直接调用该类的类型安全 getter。
    }
}
```

```cpp
input.SetInputEventHandler(&ObserveInput, context);
input.SetPropertyChangedHandler(&ObserveProperty, context);
// context 到期之前：
input.SetInputEventHandler(nullptr);
input.SetPropertyChangedHandler(nullptr);
```

InputEventKind 覆盖已路由到元素的鼠标进入/离开/移动/按下/松开/双击/滚轮、上下文菜单、KeyDown/KeyUp、文本输入、获得/失去焦点。Window 已增加键盘松开路由，保留系统 Alt 键和菜单键处理。**不是每条 Windows 消息都会广播给每个元素**：目标由命中、捕获、焦点、弹窗/模态层决定；默认快捷键可能提前消费 KeyDown。可点击部件使用控件现有 QueryCursor，不要求观察回调自行 SetCursor。

观察回调为单个可替换槽位，非多播事件总线；上下文非 owning；相同观察器递归通知会被保护，避免观察器内改文本产生无限递归。语义回调仍是保存/发送/选择等功能的推荐入口。

## 属性通知不是所有 setter 的镜像

PropertyChangedHandler 只接收代码实际调用 NotifyPropertyChanged 的属性。样式/几何/内部缓存 setter 不保证全部通知。PropertyEngine.Get/Set 支持的是显式登记的字符串属性，不等于 C++ 反射。API_INDEX 附带从实际调用提取的通知清单，动态属性名可能未列出；无法读取时用类型安全 getter，不虚构属性。

DataGrid 本版补上 SelectedIndex 通知，允许 -1 取消选择；RefreshDataSource 通知 RowCount，并重新约束选择和滚动。其他控件的语义回调名称、参数和调用时机以本版头文件/实现为准。程序调用 setter 是否触发语义回调并非全框架强制统一，业务不得假定“只用户操作才有回调”。

## 回调安全

回调不应阻塞 UI、网络等待、磁盘大批量读取或重建百万行；后台执行完成后通过 Dispatcher 返回。不要同步删除 sender/祖先；不要保留 args 引用；不要从其他线程直接取控件引用读取数据。回调不得抛异常穿越 Win32 窗口过程。跨线程、异步确认和关闭后的返回值必须有业务生命周期/token 检查。

Demo `Events & Data` 展示通用属性观察、Focus/KeyUp、类型安全表单取值/写回和 DataGrid 选择；按钮 Command 回调为普通业务示例，没有网络/数据库副作用。
