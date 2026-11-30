# LumaSln v1.20.7 编译修复

基线：LumaSln_v1206_2026_10_16.zip  
修复版：LumaSln_v1207_2026_10_18.zip  
本版不增加功能；保留 FloatPanel 的三边吸附、自动收起细线、靠近恢复、输入保护及现有计时逻辑。

## 1. 语法错误：Windows SDK 的 near 宏与变量名冲突

在原版的下列位置确认了同一命名问题：

| 文件 | 原版位置 | 原代码 |
|---|---|---|
| LumaUI/include/LumaUI/UI/FloatPanel.h | 第169行 | TickAutoHide 的 bool near 参数 |
| LumaUI/src/FloatPanel.cpp | 第964、988行 | 方法参数及 if (near) |
| LumaUI/src/WindowFloatPanels.cpp | 第141—152行 | bool near、赋值、调用参数和条件判断 |

Windows SDK 的 minwindef.h 定义了空的 `near` 和 `far` 宏。预处理会将这些标识符展开为空：

```cpp
// 原代码
bool near = false;
if (near)
{
    // ...
}
panel->TickAutoHide(now, near, protectedInput, paused);

// 概念上等同于下列无效代码
bool = false;
if ()
{
    // ...
}
panel->TickAutoHide(now, , protectedInput, paused);
```

因此会连锁出现 `bool: no variable declared before '='`、关于 `=`、`,`、`)`、`&&` 的语法错误，以及后续分号、花括号、else 配对错误。不是逐个增加分号就能解决。

修复：将这三个文件中的参数、变量及引用统一改为 `pointerNearPanel`。方法参数类型、顺序、返回类型和状态机逻辑保持不变。不在生产头文件中使用 `#undef near`，避免改变系统头文件的宏环境。

```cpp
void TickAutoHide(unsigned long long now, bool pointerNearPanel, bool protectedInput, bool paused);
```

依据：[Microsoft Windows SDK minwindef.h](https://github.com/microsoft/win32metadata/blob/main/generation/WinSDK/RecompiledIdlHeaders/shared/minwindef.h)。

## 2. 六个颜色变量遮蔽

原 `LumaUI/src/PopupMenuView.cpp` 的 `PopupMenuView::OnRender()` 在第692—697行定义了外层 `surface / hover / border / text / muted / accent`，又在循环内的第705—720行定义同名变量。实际绘制一直使用循环内的每层菜单配色，外层六个变量没有被使用。

本版只删除六个无用的外层声明；循环内的菜单 Palette 优先级、回退颜色和绘制代码不变。没有关闭警告，没有降低警告级别，也没有改成忽略告警的编译配置。

依据：[Microsoft C4456](https://learn.microsoft.com/en-us/cpp/error-messages/compiler-warnings/compiler-warning-level-4-c4456?view=msvc-170)。该诊断是局部声明遮蔽告警；是否升级为错误取决于编译设置，与上面的语法错误分别处理。

## 3. LumaUI.lib 无法打开

根据这组报错，首先应处理 LumaUI 自身的编译失败：源码没有成功编译时，库无法按本次构建生成，下游 LumaDemo 或 LumaDesigner 随后就可能报告找不到 LumaUI.lib。

本版核对并保留原工程引用和输出配置：

- LumaUI 输出目录：`$(ProjectDir).bin\$(Platform)\$(Configuration)\`。
- LumaUI 引用 LumaKit 工程；LumaDemo/LumaDesigner 引用 LumaUI 和 LumaKit。
- 解决方案、项目文件、Filters、RC 脚本未改动，未加入任何开发机绝对库路径。
- 所有 Release 配置保持 `/MT`、`/GS-`、`/sdl-`，最终可执行文件保持 `/NXCOMPAT:NO`。

这里没有远程检查用户的 Z: 共享目录；如果 LumaUI 工程已成功生成库后仍报告相同错误，则还需核对实际构建输出和目录访问，而不能将所有 LNK1104 一概归为语法错误。

依据：[Microsoft LNK1104 — Can't open a file built by your project](https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/linker-tools-error-lnk1104?view=msvc-170#cant-open-a-file-built-by-your-project)。

## 4. 为什么上一版便携测试没有发现

上一版便携测试使用精简 Windows.h 替身，没有定义系统 SDK 中的 near/far 宏。代码在该宏缺失的环境可被接受，但在真实 Windows 头文件环境下会被预处理为无效代码。这是此前测试覆盖的缺口。

本版增强共享测试 Windows.h，始终模拟 near/far/NEAR/FAR 宏，并将测试自身的 `near()` 比较函数改名为 `NearlyEqual()`，将拖动测试的 `far` 坐标改为 `limitPoint`。断言内容不变。

新增 `Tests/WindowsBuildRegression/run.py`：

1. 检查包含公共 FloatPanel.h 后宏仍被定义且展开为空。
2. 编译故意使用 near/far 的错误示例，必须失败，确认测试环境真实覆盖这类冲突。
3. 编译故意遮蔽局部变量的示例，必须因 shadow 诊断失败。
4. 使用 `-Wshadow -Werror=shadow -Werror=unused-variable` 编译三个完整的生产实现文件。
5. 可选读取原 v1.20.6 ZIP，在同一环境编译原始文件并确认原错误能复现。原 ZIP 不会被修改。

这仍然是便携编译器与测试 SDK 的验证，不是 Windows SDK/MSBuild 全工程构建。

## 5. 更新与重新构建

推荐将完整修复包解压到新目录，打开根 `LumaSln.sln`，选择 `Release | x64`，执行 `Clean Solution` 后再 `Rebuild Solution`。不要直接拿旧版 LumaUI.lib 去遮盖源码编译失败。

已有本地修改、不方便替换整个工程时，可使用 `docs/BUILD_FIX_V1207.patch` 对照修复以下四个核心文件：

```text
LumaUI/include/LumaUI/UI/FloatPanel.h
LumaUI/src/FloatPanel.cpp
LumaUI/src/WindowFloatPanels.cpp
LumaUI/src/PopupMenuView.cpp
```

独立补丁仅含核心编译修复，不含版本文字、测试和文档更新；完整包则包含这些更新。内嵌加密布局包已重新生成，使磁盘 XAML、打包输入和 RCDATA 布局统一显示 v1.20.7。

具体执行的验证结果及未验证范围见 `docs/VERIFICATION_V1207.md`。
