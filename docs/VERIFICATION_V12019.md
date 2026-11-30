# v1.20.19 验证记录（2026-11-02）

本版从 `LumaSln_v12018_2026_11_01.zip` 修改。以下是本次实际执行结果，不把模拟 API 的语法检查等同于 Windows SDK/ABI/链接或 GUI 验收。

## 已执行

| 项目 | 结果及范围 |
|---|---|
| 新 DesignerWorkspace / DesignerTreeDrop / DesignerCodeModel 及实际旧模型、目录、历史 | **60,845 项断言通过**，启用 AddressSanitizer / UndefinedBehaviorSanitizer |
| 原 Designer 模型、目录、历史回归 | **1,765 项断言通过**，启用 ASan / UBSan |
| 完整生产实现编译单元语法 | **11 个通过**：DesignerApp、Main、DesignerCodeEditor、DesignerCodeModel、DesignerWorkspace、DesignerTreeDrop、DesignerSurface、DesignerPropertyList、DesignerMarkup、DesignerHistory、DesignerCatalog；启用 Wall/Wextra/Wshadow/Werror |
| 工程 / Filters / XAML / 内嵌布局及编码约束 | **435 项通过**，实际解密资源 ZIP 并与磁盘 XAML 对比 |
| 基线逐字节核对 | **251 个 LumaUI、LumaKit 和 LumaDemo 文件无变化**，未向这些目录添加文件；Designer 的编译器/链接器配置组保持不变 |

60,845 是执行断言数，不是60,845个人工场景；其中包含多种窗口尺寸矩阵及1,200步不完整XML输入随机序列的状态不变量检查。用例固定种子，可复现。重点包括：

- 五工作区及四分隔线、非负/不相交矩形、尺寸夹取、同位置拖动、取消、双击重置与隐藏源码区。
- 把已有控件从 Grid/Canvas 移到第一个 TabItem，按源区间保留子树、命名及绑定，清理父容器专属布局属性；非法循环/容器/单内容规则拒绝且不改原文。
- 词法颜色、完整源码与显示行映射、折叠内容复制、同一结束行跟随兄弟元素、编辑中未闭合XML安全。
- UTF-16代理对、CRLF编辑、缩进、选择、撤销重做、保守格式化幂等、绑定/实体/CDATA/xml:space/混合文本保留。

## 方法和边界

纯模型测试实际编译交付的生产 `.cpp`，没有把对应功能替换成重复的伪实现。源模型使用真实 LumaKit String。Windows相关完整实现的语法检查则使用**声明型 Win32/IMM/Direct2D/DirectWrite 测试头文件**，没有真正加载这些 API。

保留 `near/far/small` 旧 SDK 宏以拦截此前出现过的标识符冲突，但声明替身不保证与真实 SDK 逐项相同。

**未执行**：Windows SDK/MSVC编译、MSBuild完整链接、真实 DirectWrite 字体测量/Direct2D颜色、真实 TreeView 拖放/捕获、中文输入法/剪贴板、DPI/多屏、屏幕阅读器及长期大文件性能。没有生成或声称交付已通过原生验收的 EXE/LIB。

## 可复现命令

```sh
python Tests/DesignerWorkspaceRegression/run.py --build-dir /tmp/luma-designer-core --sanitize
python Tests/DesignerRegression/run.py --build-dir /tmp/luma-designer-old --sanitize
python Tests/DesignerWorkspaceRegression/check_syntax.py --build-dir /tmp/luma-designer-syntax
python Tests/DesignerRegression/validate_delivery.py
```

VS2022 Native Tools 命令行（本环境未执行）：

```bat
Tests\DesignerWorkspaceRegression\run_windows.cmd
```

该脚本执行模型原生编译运行和真实 SDK `/Zs` 检查。完整链接另外执行 `Tools\TestRelease.ps1 -AllConfigurations` 或打开根 `LumaSln.sln` 重建。启动 **LumaDesigner**，按 `DESIGNER_WORKSPACE_V12019.md` 的八项界面清单验收。

## 原始记录

`Tests/DesignerWorkspaceRegression/results/` 包含本次真实编译/运行日志、JSON、旧回归日志、11实现语法检查日志和基线对比。日志中的 Linux 工作路径只用于重现检查，生产工程没有写入这些绝对路径。
