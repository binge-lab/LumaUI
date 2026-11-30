# LumaSln v1.20.15 编译修复说明

基线：LumaSln v1.20.14（2026-10-21）。修订包日期：2026-10-23。
本版修复 Windows SDK 宏导致的源码语法错误，不增加功能，不改变浮层接口和行为。

## 1. 与报错逐行对应的原因

Windows SDK `rpcndr.h` 定义 `#define small char`。上一版两处局部数组命名为
`small`，预处理后它们的声明、条件表达式与比较式中的 `small` 全部变成关键字 `char`。

| v1.20.14 文件 | 报错行 | 内容 |
|---|---|---|
| LumaUI/src/WindowFloatPanels.cpp | 312、313、327 | 栈上快照数组声明、三元表达式、释放前比较 |
| LumaUI/src/WindowFloatPresentations.cpp | 111、112、182 | 同样的三处数组使用 |

例如 `FloatPanel* small[64]{};` 会变成非法的 `FloatPanel* char[64]{};`。
C2143 是解析失败后的连锁报错，不需要在这些大括号附近乱加分号。

本版两个数组均改名为 `stackSnapshot`，每个文件三处同步更新：

```cpp
FloatPanel* stackSnapshot[64]{};
FloatPanel** snapshot = count <= 64 ? stackSnapshot : new FloatPanel*[count];
// 原有复制、遍历和回调代码保持不变。
if (snapshot != stackSnapshot)
{
    delete[] snapshot;
}
```

保留容量64、超容量堆分配及释放判定，不使用 `#undef small`，不改系统头文件，
不关闭警告。两个文件的词元比对确认：忽略新增说明注释并映射变量名后，其余代码相同。

## 2. 为什么此前便携测试没发现

测试头文件已包含 `near/far`，但没有模拟 `rpcndr.h` 的 `small` 宏；独立宏语法检查还
漏掉了新增的 WindowFloatPresentations.cpp。因此，在 Linux 替身头文件下通过不代表
Windows SDK 能编译。此次补齐共享宏环境并将该文件纳入检查。
同时将 WrapPanel 测试中一个同名局部变量改为 compactItem；其断言语义未变。

## 3. 交付方式

完整包：LumaSln_v12015_2026_10_23.zip。根目录含 LumaSln.sln，版本标识、Demo 标题、
磁盘布局及内嵌加密布局已同步到1.20.15。

最小覆盖包：LumaSln_v12015_TwoFile_Fix.zip。仅覆盖以下两个文件即可修复本次错误：

- LumaUI/src/WindowFloatPanels.cpp
- LumaUI/src/WindowFloatPresentations.cpp

另提供 LumaSln_v12015_Core_BuildFix.patch，用于基于v1.20.14的补丁合并。
有本地修改时优先合并这六处变量名变更，不要覆盖自己的业务修改。
最小修复不更新原工程版本标识/资源标题，也不要求改项目文件。

## 4. 关于 LNK1181

这组日志首先显示 LumaUI 编译失败；应先让 LumaUI 成功构建出本次的 LumaUI.lib，
再构建 LumaDemo。不要为绕过报错随意复制旧库或添加机器相关的绝对路径。
如果 LumaUI 成功后仍有 LNK1181，再检查实际生成位置、配置与平台是否一致。
本包所有 vcxproj 与v1.20.14逐字节相同，库路径和Release策略没有改动。

## 5. 已执行的验证及未覆盖范围

- 17项宏/语法编译场景全部满足预期，包含旧版两个实际文件失败、修复版通过的对照。
- 20,046项综合行为断言通过；可执行测试启用 AddressSanitizer 与 UndefinedBehaviorSanitizer。
- 1,475项源码/工程/XAML/加密ZIP检查通过。
- 实际Windows SDK宏定义已与Microsoft公开rpcndr.h核对。

编译器为Linux上的Clang 17，Win32/绘制/部分宿主是测试替身。
**没有执行Windows SDK/MSBuild完整编译链接，没有Windows GUI实测，不附带生成的lib/exe。**

可在VS2022的x64 Native Tools命令行运行：

```bat
Tests\WindowsBuildRegression\run_windows.cmd
```

该脚本使用实际Windows SDK和cl /Zs检查两个文件，已随包提供，但未在本环境执行。
最终打开根LumaSln.sln，选择Release | x64，Clean Solution → Rebuild Solution。

## 原始依据

Microsoft SDK header：
https://raw.githubusercontent.com/microsoft/win32metadata/main/generation/WinSDK/RecompiledIdlHeaders/shared/rpcndr.h

Microsoft /char 文档：
https://learn.microsoft.com/en-us/windows/win32/midl/-char

Microsoft LNK1181 文档：
https://learn.microsoft.com/en-us/cpp/error-messages/tool-errors/linker-tools-error-lnk1181
