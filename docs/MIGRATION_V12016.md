# 从 v1.20.15 迁移到 v1.20.16

1. 全量解压到新目录并重新编译，UIElement新增观察回调/KeyUp虚函数和Window状态，不混用旧LIB/OBJ。新源文件：WindowAssets.cpp、XamlValidation.cpp、DesignerApp.cpp、DesignerDocument.cpp、DataEventsDemo.cpp，均已加入工程；NativeReleaseSmoke工程加入根解决方案。
2. 既有LoadWindow四种来源保留。新增LoadWindowFromText、ValidateWindowText、XamlDiagnostic；strictAttributes默认false，Designer启用true。完整XML结构/重复Name校验现在对所有入口生效，原先容忍的坏XML可能被拒绝，按诊断修复而非跳过校验。
3. 磁盘布局的相对图片按布局目录解析。应用依赖旧CWD的路径请使用绝对路径或显式assetBaseDirectory。res://语义不变。
4. OneTime改为首次成功快照，RefreshAll不再强制重新赋值。需要实时刷新请使用OneWay，或显式清除/重建绑定。链式与双向传播现在会继续通知；不要编写不收敛的属性反馈循环。
5. DataGrid.SetSelectedIndex(-1)现在正确清除选择；外部数据源内容/数量改变后调用RefreshDataSource。RowCount/GetCellText读接口和诊断可用于业务，不需要访问私有行容器。
6. 新输入/属性观察接口为可选，既有语义回调不替换。上下文销毁前置空handler。递归通知保护不是context自动所有权管理。
7. DesignerSample已更新；旧未识别属性会在严格预览中暴露。代码只有XML布局就不会执行业务C++，请在应用中注册事件或源对象。
8. 新原生测试和验收脚本必须在Windows执行；CI配置仅是模板，不代表远程测试成功。

本版没有恢复已删除控件，也没有修改Release的MT/GS/SDL/NX策略，唯一Master Timer与现有样式/资源机制保持。
