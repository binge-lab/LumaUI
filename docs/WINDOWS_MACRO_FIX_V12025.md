# v1.20.25：Windows SDK Caption 编译修复

日期：2026-11-14。基线为完整 `LumaSln_v12024_2026_11_14.zip`，SHA-256：
`722bbd7a21694615b8caaf2173b12c2016f7b525c584a6b548368da0c9432463`。

## 根因

v1.20.24 新增的 `Window::IsMinimized()` / `Window::IsMaximized()` 与 `windowsx.h` 中的函数式宏同名：

```cpp
#define IsMinimized(hwnd) IsIconic(hwnd)
#define IsMaximized(hwnd) IsZoomed(hwnd)
```

原 `Window.cpp` 先包含 `Window.h`，然后包含 `windowsx.h`。声明先被解析，后面的定义和调用却被宏改写。例如：

```cpp
bool Window::IsMaximized() const noexcept
```

预处理后会变成 `Window::IsZoomed()`。类里没有对应成员，因而出现 C2039；随后的 C2270、C2065 是声明与定义不匹配后的错误恢复结果。原本无参数的状态查询被改成需要 HWND 的 Win32 调用时，又产生 C2660。

若把 `windowsx.h` 放到公共头前面，声明和定义可能一起被改名，表面上通过编译，却改变了实际公开符号。因此，只调整包含顺序无法可靠解决问题。本版同时验证两种顺序和成员符号身份。

上一版便携回归没有包含这两个宏，遗漏了此兼容问题。本版补上原版负向对照，确保新检查能实际发现它。

## 修复与接口迁移

| v1.20.24 名称 | v1.20.25 名称 |
|---|---|
| `Window::IsMinimized()` | `Window::IsWindowMinimized()` |
| `Window::IsMaximized()` | `Window::IsWindowMaximized()` |

声明、定义、窗口命令内部调用、Demo、使用示例和公开 API 索引均已同步。旧方法名不再保留。没有全局取消 Windowsx 宏，应用仍可调用它们。

真实 Win32 查询继续带窗口句柄调用：

```cpp
bool Window::IsWindowMinimized() const noexcept
{
    return m_hwnd && ::IsIconic(m_hwnd) != FALSE;
}

bool Window::IsWindowMaximized() const noexcept
{
    return m_hwnd && ::IsZoomed(m_hwnd) != FALSE;
}
```

应用中的自定义 Caption 状态同步相应改为：

```cpp
const bool minimized = window.IsWindowMinimized();
const bool maximized = window.IsWindowMaximized();
```

此改动修复预处理兼容性，窗口状态语义、Caption 布局、系统菜单和按钮行为保持原有实现。Glass 与 Splitter 的实现未改动。

## LumaUI.lib 缺失

工程检查确认 `LumaUI` 的类型为静态库，输出路径为：

```text
$(ProjectDir).bin\$(Platform)\$(Configuration)\LumaUI.lib
```

因此 `Release | x64` 下的 `LumaUI\.bin\x64\Release\LumaUI.lib` 就是预期文件。`LumaDesigner` 的 ProjectReference、解决方案依赖和构建配置均指向这个 LumaUI 工程。项目文件相对 v1.20.24 没有变更。

用户日志中的 Window.cpp 编译失败会阻止静态库生成，与随后 Designer 的 LNK1181 相符。修复源代码后需要重新生成完整解决方案，而非更改库搜索路径或使用旧库占位。

## 本版实际验证

| 场景 | 结果 |
|---|---|
| 新版，两宏先于公共头 | 编译通过；成员指针确认公开方法没有被改名 |
| 新版，两宏后于公共头 | 编译通过；真实定义与内部无参数调用均保留 |
| 原 v1.20.24，不启用两宏 | 编译通过，建立夹具和依赖有效的对照 |
| 原 v1.20.24，两宏先于公共头 | 按预期失败；检测到公开成员被宏改名 |
| 原 v1.20.24，两宏后于公共头 | 按预期失败；复现 IsIconic / IsZoomed 无参调用和声明 / 定义不匹配 |
| 完整 Caption 行为回归，两宏开启 | 10 组场景、146 条检查通过；ASan / UBSan 无诊断 |
| 完整 Demo Main.cpp，两宏开启 | 严格 C++17 语法检查通过，编译器无诊断 |

宏检查使用真实公共 `Window.h`，原样提取两个查询方法、Minimize / Maximize / Restore、系统菜单及标题双击方法。负向对照使用旧版本自身的方法名，不靠缺失的新 API 或缺失依赖制造失败。两种正向检查还保留调用原 Windowsx 宏，验证公共头没有破坏消费者的宏环境。

另外对完整 `Examples/LumaDemo/Main.cpp` 在两宏开启时执行严格 C++17 语法检查，结果及命令记录于 `Tests/Reports/v12025/`。NativeReleaseSmoke 增加真实 `<windowsx.h>` 和状态查询的编译 / 运行入口，留待 Windows 上执行。

### 证据与复现

- 当前行为结果、日志和源码哈希：`Tests/CaptionRegression/results/v12025/`。
- 五项宏编译结果、原版失败日志和预处理片段：`Tests/CaptionRegression/results/v12025/macros/`。
- 当前 Demo 检查与完整包一致性记录：`Tests/Reports/v12025/`。
- 文件改动清单：[CHANGED_FILES_V12025](CHANGED_FILES_V12025.md)。

从源码根目录执行：

```sh
python3 Tests/CaptionRegression/check_windowsx_macros.py --build-dir /tmp/luma-caption-macros
python3 Tests/CaptionRegression/run.py --sanitize --disable-leak-detection --build-dir /tmp/luma-caption-tests
```

若有解压后的原 v1.20.24，可在第一条命令附加 `--baseline-root /path/to/LumaSln_v12024_2026_11_14` 复现负向对照。构建输出应放在源码树外。当前 tracing / ptrace 宿主关闭 LeakSanitizer，保留 ASan 和 UBSan。

### 验证边界

**未执行原生 Windows SDK / MSBuild 构建和链接，未运行 NativeReleaseSmoke，也未执行 Windows GUI 验收。** 本版使用 GCC、两个 Windowsx 同形宏和便携 SDK 声明；没有把它报告为完整 Window.cpp 的 Windows SDK 编译通过。

此前各版本的验证记录继续保留为历史证据。除本节列出的检查外，本次没有重复执行 Glass、Splitter 或其他控件全套回归。

## Windows 重建步骤

1. 将完整 v1.20.25 包解压到新目录，打开 `LumaSln.sln`。
2. 选择 `Release | x64`，执行 Clean Solution，再执行 Rebuild Solution。
3. 确认 LumaUI 编译完成并生成库，再检查 LumaDesigner 和 LumaDemo 的链接结果。
4. 应用若使用了旧查询接口，按上表替换并一起重编。

原生构建矩阵也可运行 `Tools/TestRelease.ps1 -AllConfigurations`。这一修复无需改变工程库路径。

## Win32 参考

- [Microsoft：IsIconic(HWND)](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-isiconic)
- [Microsoft：IsZoomed(HWND)](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-iszoomed)

上面两页确认原生函数的参数与状态语义；宏碰撞证据以随包保留的实际预处理和编译结果为准。
