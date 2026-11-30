# v1.20.18 — 实际验证记录

## 基线和范围

输入：`LumaSln_v12017_2026_10_31.zip`。
本版直接升级现有 `LumaDesigner` 工程，不建立另一个无关联的演示程序。
LumaUI/src 与 LumaKit 的生产实现对基线逐字节比对未变化；库侧只更新版本号/窗口类版本标识。
LumaDemo 只同步版本标识与加密根布局，未改变其控件逻辑。

## 已实际执行

| 检查 | 结果 | 范围与限制 |
|---|---|---|
| Designer生产模型测试 | 1765断言 PASS | 编译并执行真实 DesignerMarkup/History/Catalog 与 LumaKit 字符串/数组；不是重写测试算法 |
| AddressSanitizer / UndefinedBehaviorSanitizer | PASS | 上述模型测试；不包含实际Win32窗口和Direct2D |
| 完整Designer实现语法检查 | PASS | 7个生产编译单元＋1个新增原生测试源码；使用真实项目头文件与便携Win32声明，启用-Wall/-Wextra/-Wshadow/-Werror |
| 工程、源码、XML与加密资源 | 391项 PASS | 编译项路径/重复项、Filters、Release策略、源码约束、示例名字、XAML XML、内嵌ZIP解密一致性 |
| 展开代码排版 | PASS | 本次可执行语句换行前后词元比较一致，没有为了格式改变语句 |

生产模型断言覆盖：XML节点区间、评论/资源/未知属性保留、实体与中文、单属性修改、匿名节点、名称重复、Name与已知引用重命名、插入/删除/移动、循环父子防护、特殊容器规则、属性类型基本校验、64步/32MiB历史边界、redo分支、多次编辑、所有39个模板的结构解析，以及Parse自身源字符串别名。

完整语法检查文件：DesignerMarkup.cpp、DesignerHistory.cpp、DesignerCatalog.cpp、DesignerSurface.cpp、DesignerPropertyList.cpp、DesignerApp.cpp、Main.cpp，另加 NativeReleaseSmoke/DesignerCases.cpp。
原有 DesignerDocument.cpp 字节不变，没有把这一次未运行的文件IO测试记为通过。

实际命令和输出位于 `Tests/DesignerRegression/results/`。重新执行方式见同目录 README。

## 新增但未执行的原生验证

- `Tests/DesignerRegression/run_windows.cmd`：真实Windows SDK检查8个Designer编译单元。
- 既有NativeReleaseSmoke增加 `DesignerCases.cpp`：39个模板实际XmlLite/XAML加载、真实WS_CHILD窗口父子关系、源节点/控件映射、错误候选保留旧视图。
- `Tools/TestRelease.ps1 -AllConfigurations`：四配置完整编译、链接及原生冒烟入口。

**上述Windows脚本/项目在当前环境没有执行。没有MSVC生成的EXE/LIB，没有运行Windows图形界面，也没有声称已经完成真实鼠标拖放、焦点、IME、多屏、高DPI或长期资源泄漏验收。**

本次未复跑全部历史控件回归。旧版验证文档保留是历史记录，不等于本版再次执行其统计。

## 人工验收步骤

1. 用根解决方案构建 LumaDesigner；打开默认 DesignerSample.xaml，应看到左工具箱、中间Canvas/Grid/Tab示例、右结构树和属性列表。
2. 从左侧拖Button到Canvas；从右下把Text改成中文，修改Width、Height、Margin；画面和源码同步。
3. 在Canvas拖动、用右下角把手改尺寸，释放后提交；Esc取消。
4. 拖入Grid/StackPanel，再从结构树把现有控件放入；Grid写行列，顺序容器写顺序，不写随意绝对定位。
5. 将TabItem拖到TabControl，普通控件拖到TabItem；非法父容器和移到自身子孙应被拒绝。
6. 属性输入非法数值或不支持表达式，旧视图和旧源文保留；恢复默认删除显式属性。
7. Ctrl+Z/Redo、手改源码Ctrl+Enter、故意输错XML、修正；资源/绑定/评论不被全量重写。
8. 另存为，重新打开核对位置、文字和属性；未保存关闭提示可取消。
9. F5独立运行预览，输入和菜单可操作；设计区点击只选择不触发业务动作。
10. 100/150/200%DPI、调整三栏宽度、画布与源编辑滚动、中文输入法、编辑框复制粘贴、连续编辑，确认不残留窗口/GDI资源。

## 已知边界

单选编辑；没有多选对齐、自由旋转、缩放倍率、事件代码生成或业务数据源设计。
运行态新值不会反向捕获为设计属性；保存的是XAML编辑值。
样式/绑定的最终有效值不是属性列表的默认值提示；复杂资源/模板继续在源码区编辑。
临时浮层在设计画布默认关闭，运行预览才验证其打开行为。
所有源修改采用候选控件树验证，因此大型复杂页面每次提交可能比增量修改耗时；不把未测的交互延迟描述成性能指标。
