# v1.20.17 验证记录

日期：2026-10-31；基线：v1.20.16；工具：Clang 17 on Linux。核心修复两行赋值。

| 检查 | 本次实际结果 | 范围 |
|---|---|---|
| 直接编译原始完整 Property.cpp | 恰好两处 String→double 错误 | 使用真实项目头文件和便携 SDK 声明；不是 MSVC |
| 反向恢复两行的负向对照 | 按预期失败，要求两条精确类型错误 | 确认检查能拦住本次缺陷 |
| 修正后的完整 Property.cpp 语法 | 通过 | 不是只检查生成的局部分支 |
| 完整 Property.cpp 对象编译 | `-O0`、`-O2` 均通过 | Linux 对象文件，不是 Windows Release 库链接 |
| 数值分支执行 | 15 项通过，ASan/UBSan 通过 | 从源码原样提取 DataGrid 分支；真实 LKT::String，简化 DataGrid/UIElement/名称比较替身；不代表 GUI 集成 |
| 独立头文件/源文件语法 | 30 个公开头文件、43 个完整实现文件通过 | 包含 Property.cpp；便携 SDK |
| Windows 宏/遮蔽夹具 | 16 项符合预期 | 包括4项负向编译案例，不把它们的失败误报为生产失败 |
| Binding 回归 | 249 项通过，ASan/UBSan 通过 | 真实 Binding.cpp，宿主和 PropertyEngine 替身；不用于替代本次完整 Property.cpp 编译 |
| 新增原生 GetDouble 断言 | 6 项已写入，未执行 | NativeReleaseSmoke 中测试真实框架，仅 Windows 运行 |
| Windows SDK / MSBuild / Windows GUI | **未执行** | 本包不声称已生成可用 Windows lib/exe |

覆盖的数值分支包括空数据、正常行列数、百万行、INT_MAX、重新读取变化后的数量、大小写属性名、未知属性保持输出、非 DataGrid 对象，以及原 SelectionIndicatorY 行为。大 ColumnCount 只在夹具中验证类型转换不经 int 窄化，不建立实际巨型表格。

日志在 `Tests/Reports/v12017/`。既有 `v12016` 及更早版本日志原样保留，属于历史数据；本次没有重跑完整 GUI/全部控件行为套件，不将旧的20,085项断言当成本次结果。

重现命令：

```bash
python Tests/PropertyNumericRegression/run.py --sanitize --build-dir /tmp/luma-property
python Tests/ControlSplitRegression/run.py
python Tests/WindowsBuildRegression/run.py --build-dir /tmp/luma-macros
python Tests/ReleaseReadinessRegression/run.py --sanitize --build-dir /tmp/luma-binding
python Tests/validate_v12017.py --output /tmp/luma-source.json
```

源/工程/资源检查与最终压缩包清单在打包后记录；见本文件末尾及 `source_invariants.json`、`change_manifest.json`。

## 打包前复核

- `Tests/validate_v12017.py`：**757/757** 项通过。
- 全部 `.vcxproj`、`.vcxproj.filters`、`.sln` 与基线字节一致；Release 设置和库路径未改。
- 核心 `Property.cpp` 差异确认只有两行赋值；完整包其他源码差异仅版本标识，测试/文档另列。
- 磁盘 MainWindow.xaml、打包输入和加密 RCDATA ZIP 解密后的布局字节一致；所有包内资源均可解密并匹配打包输入。
- 源码包不携带测试生成的对象文件、可执行文件或未经 Windows 链接验证的库。
- 文件级 SHA-256 清单为根目录 `MANIFEST_SHA256.txt`，不自包含自身哈希。

## 打包前复核

- `Tests/validate_v12017.py`：**757/757** 项通过。
- 全部 `.vcxproj`、`.vcxproj.filters`、`.sln` 与基线字节一致；Release 设置和库路径未改。
- 核心 `Property.cpp` 差异确认只有两行赋值；完整包其他源码差异仅版本标识，测试/文档另列。
- 磁盘 MainWindow.xaml、打包输入和加密 RCDATA ZIP 解密后的布局字节一致；所有包内资源均可解密并匹配打包输入。
- 源码包不携带测试生成的对象文件、可执行文件或未经 Windows 链接验证的库。
- 文件级 SHA-256 清单为根目录 `MANIFEST_SHA256.txt`，不自包含自身哈希。
