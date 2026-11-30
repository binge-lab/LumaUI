# LumaSln v1.20.17 — Property.cpp C2440 编译修复

基线：`LumaSln_v12016_2026_10_31.zip`。核心修复只涉及 `LumaUI/src/Property.cpp` 的两行赋值。

## 根因

`PropertyEngine::GetDouble(..., double& value)` 的 DataGrid RowCount / ColumnCount 分支误用了本文件的 `Integer(int)`。这个函数用 `swprintf` 生成并返回 `LKT::String`，不是把值转换为整数。因此 `value = Integer(...)` 试图把 String 赋给 double，编译失败，与用户报告的第3725、3730行对应。

原代码：

```cpp
value = Integer(grid->RowCount());
value = Integer(static_cast<int>(grid->ColumnCount()));
```

修正为：

```cpp
value = static_cast<double>(grid->RowCount());
value = static_cast<double>(grid->ColumnCount());
```

没有为 LKT::String 添加隐式数值转换，没有执行“格式化为字符串再解析”，没有改 GetDouble 签名。ColumnCount 直接从 LKT::usize 转到 double，去掉不必要的中间 int 窄化。其他数值分支保持原样；字符串版 PropertyEngine::Get 和 Integer 格式化辅助函数本身没有修改。

## 为什么上一版没拦住

之前的 Binding 回归使用模拟的 PropertyEngine，若干控件的属性测试只提取其对应分支；独立源文件语法清单没有列出 Property.cpp。这些测试不能证明整个属性适配器可编译。本版将真实完整 Property.cpp 加入 `Tests/ControlSplitRegression/run.py`、`Tests/WindowsBuildRegression/run.py` 和 `run_windows.cmd`，并提供独立负向/正向编译回归。

## 库文件错误

用户日志先报 LumaUI 的源码编译失败，随后 LumaDesigner/LumaDemo 找不到 LumaUI.lib。先修复源码、成功构建 LumaUI，再检查下游链接。本版不修改库路径、项目引用或任何 Release 选项；不能通过复制旧 lib 或忽略错误来修复。本说明不排除修复源码后机器上还存在独立路径/权限问题。

## 交付和替换

- 完整包：v1.20.17，包含原有工程、资源、文档和新增检查。
- 单文件修复包：只含 `LumaUI/src/Property.cpp`，解压覆盖解决方案中的相对路径；已有本地改动时改用差异补丁。
- 核心差异补丁：只有两行赋值变更，可在解决方案根目录执行 `git apply --check <patch>` 后 `git apply <patch>`，或手工修改上述两行。

完整包更新 Demo/Designer 版本标识并重打内嵌布局 ZIP；最小修复不需要替换资源、工程文件或修改界面标题。所有 vcxproj/filters/sln 与 v1.20.16 保持字节一致，保留 /MT /GS- /sdl- 和原可执行程序 NX 配置。

## 重新构建

在 VS2022 打开根 `LumaSln.sln`，选择 Release | x64。先确认 LumaUI 项目 Rebuild 成功生成库，再 Rebuild Solution。也可使用现有 `Tools/TestRelease.ps1 -Configuration Release -Platform x64` 执行真实构建和原生冒烟检查。

`Tests/WindowsBuildRegression/run_windows.cmd` 需要 VS Native Tools 命令行，仅对指定文件做真实 SDK 语法检查，不代替链接。

本次环境是 Linux / Clang，**没有执行 Windows SDK/MSBuild 编译链接或 Windows GUI 验收**。不把新加的六个原生断言写成已通过；本次实际结果见 VERIFICATION_V12017.md。

## 外部参考（仅用于解释错误码）

- Microsoft C2440: https://learn.microsoft.com/en-us/cpp/error-messages/compiler-errors-1/compiler-error-c2440?view=msvc-170
- Microsoft LNK1181: https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/linker-tools-error-lnk1181?view=msvc-170

根因判断依据用户日志和实际源代码，不是根据通用错误码猜测。
