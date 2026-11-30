# 控件数据读取、展示与绑定

## 先区分三层

- 业务模型保存原始数据和持久化状态；控件不自动连接数据库。
- 类型安全 getter/setter 负责读写控件状态。
- Binding 是 Window 内的 ElementName/直接源元素属性同步，不是任意业务对象反射、ObservableCollection 或全功能 MVVM 框架。

## 常用数据接口

| 控件 | 读 | 写/刷新 | 注意 |
|---|---|---|---|
| TextBox | Text(); CommitInput(); TryGetInputValue(out) | SetText() | 掩码显示虚影不是实际值，保存时先校验提交 |
| TextBlock | Text() | SetText() | 段落/Alert/Divider 为展示，复制读取正文而非省略预览 |
| CheckBox | IsChecked(); State() | SetChecked(); SetState() | 三态业务不要仅用 bool |
| ToggleSwitch | IsChecked()（继承） | SetChecked() | 程序写入与交互事件请看实现 |
| ComboBox | Text(); SelectedIndex(); SelectedValues() | SetText(); SetSelectedIndex(); AddSelectedValue() | 编辑文本可能不对应项目下标；多选不等于单个 SelectedIndex |
| Slider / ProgressBar | Value() | SetValue() | ProgressBar.DisplayedValue() 为动画显示值，不代替业务目标 |
| ListView | SelectedIndex(); GetSelectedItemText(out); GetItemText(i,sub,out) | 本地 AddItem/SetItemText，或 SetDataSource/RefreshView | 排序/分组后按稳定源索引读取，不能用视觉行号当源行号 |
| TreeView | SelectedIndex(); GetNodeText(i,out) | AddNode 或 SetDataSource/RefreshDataSource | 虚拟源有前序连续子树约束 |
| DataGrid | SelectedIndex(); RowCount(); GetCellText(row,col,out) | SetDataSource; RefreshDataSource | 本版 GetCellText 和 RefreshDataSource 为新增；默认借用数据源 |
| Navigation | SelectedKey(); SelectedKeys(); OpenKeys() | SetSelectedKey/SetSelectedKeys/SetOpenKeys | 标题可变，业务路由使用 Key |
| Collapse | ActiveKeys() | SetActiveKeys/SetItemExpanded | 收起不销毁正文 |
| TabControl | SelectedIndex() | SetSelectedIndex() | 静态左图标不是按钮 |

具体签名与输出所有权见 [API_INDEX](API_INDEX.md)。不要假设返回的内部字符串引用长期有效；需要跨回调保存时拷贝到 LKT::String。

## 表单保存与恢复

新 Demo 的 Events & Data 页包含必填名称、Email、CheckBox、Slider、ComboBox。保存先 CommitInput，再逐个读取到本地模型；恢复通过 setter 写回。示例 snapshot 只在内存中，不写盘或联网。格式验证不代表邮箱存在、手机号有效或网络可达。

独立保存按钮必须显式 CommitInput，不应仅依赖“输入框曾失焦”。有掩码时 TryGetInputValue 返回业务值；MaskedText/示例虚影仅用于显示。密码复制限制保留。

## Binding 本版修复

旧全局防重入 guard 会丢弃传递中的通知；本版把通知入队并迭代排空，A→B→C 可传播。传入相同文本值时不再重复写入；OneTime 只在第一次成功传递时捕获，RefreshAll 不会覆盖其快照。不存在的后续 ElementName 保留到完整树附着之后解决，避免静默丢弃前向引用。

```xml
<TextBox Name="source" Text="initial" Height="38" />
<TextBlock Name="mirror" Text="{Binding ElementName=source, Path=Text}" />
<TextBlock Text="{Binding ElementName=mirror, Path=Text}" />
<TextBlock Text="{Binding ElementName=source, Path=Text, Mode=OneTime}" />
<TextBox Text="{Binding ElementName=source, Path=Text, Mode=TwoWay}" Height="38" />
```

诊断入口：`window.Bindings().Count()`、`UnresolvedCount()`、`FailedTransferCount()`、`LastError()`、`ClearDiagnostics()`。同一目标属性只允许一条绑定；值不能转换或属性不存在时记录错误。一个 drain 最多处理4096条通知，超过会停止并报告不收敛循环，不能无限卡住 UI。该上限是防错措施，不是任意大规模绑定网的性能保证。

元素卸载时清理涉及它的直接引用；命名源卸载可在下一次 RefreshAll 解析替代对象。结构性修改不要在 setter/观察回调中同步销毁当前树，应延后执行。绑定不是跨线程机制。

## 虚拟数据展示

DataGrid 的 IDataGridSource 返回 RowCount 和 GetCellText。ListView 的 IListViewSource 提供文本/图标/描述；TreeView 的 ITreeViewSource 按稳定前序源索引提供父关系，父先于子且同一子树范围连续。源默认借用，寿命必须长于使用它的控件；选择 takeOwnership=true 后不得再自行删除。

数据变化后在 UI 线程显式调用 DataGrid.RefreshDataSource、TreeView.RefreshDataSource 或 ListView.RefreshView。本版 DataGrid 在被选择行删除后置 -1，不错误选中第一行；非法 GetCellText 清空输出并返回 false。索引稳定性由应用负责，过滤/排序后的源映射不能随意改变而仍沿用旧索引。

虚拟化减少可见行对象/文本请求，不代表业务过滤、排序、分组或节点展开永远 O(1)。大批量转换放到后台形成快照，再在 UI 线程交换引用和刷新；不能在 GetCellText 中临时访问数据库/网络。DataGrid 当前不提供可编辑单元格事务、公式/统计引擎或服务端分页协议，需要业务自行实现，不因名称叫 Grid 就当作完整表格编辑器。
