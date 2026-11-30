# LumaSln v1.20.16 验证记录

基线：v1.20.15；修订：v1.20.16；执行环境：Linux / Clang。**未执行 Windows SDK、MSBuild、真实 Win32 GUI 和远程 Windows CI。**

## 本次实际执行

| 检查 | 结果 | 证据 |
|---|---|---|
| 真实控件综合回归＋ASan/UBSan | 20,085项断言通过 | `Tests/Reports/v12016/combined_asan_ubsan.log` |
| 真实 Binding.cpp 独立回归＋ASan/UBSan | 249项断言通过 | `binding_result.json`、`binding_compile.log`、`binding_run.log` |
| Windows宏与变量遮蔽便携检查 | 15项符合预期，包括4个预期失败的负向对照 | `windows_macro_fixture.json`、`macro_logs/` |
| 源码／工程／资源／文档链接一致性 | 以 `source_invariants.json` 的实际计数为准 | `Tests/Reports/v12016/source_invariants.json` |
| 新 DataGrid 与 DataEventsDemo 独立语法检查 | 测试SDK环境通过 | `standalone_syntax.log` |
| git diff空白检查、ZIP可读性、清单/SHA256 | 打包时检查 | 包外SHA文件、包内MANIFEST_SHA256.txt |

综合20,085项**包含**31项新增 DataGrid 取值、取消选择和数据源刷新断言；各测试日志显示的分项存在嵌套，不应再相加声称更大覆盖率。Binding 的249项是另外执行的独立套件。

## 测试边界

综合测试使用真实相关控件实现，但操作系统、文字度量/绘制、剪贴板和部分Window宿主/属性通知采用替身。窗口路由有从生产源提取的函数，不等于整个Window.cpp经过WindowsSDK编译。Binding测试使用真实Binding.cpp与LumaKit基础类型，UIElement/属性适配为独立测试宿主。

新增 DesignerApp、DesignerDocument、XamlValidation 和 WIC 实际像素解码流程没有通过本环境的原生Windows执行。它们完成了源码审查、工程注册和原生测试入口编写；不能据此写成“Designer已实机验收”或“真实XmlLite已通过”。静态检查只证明登记/一致性，不证明所有函数语义。

## Windows上必须执行

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

脚本构建 Debug/Release × Win32/x64，执行真实 `NativeReleaseSmoke.exe` 并保存日志与result.json；检查内存XAML、严格属性/未解析绑定、真实数据绑定、WIC资源图片、Designer文档保存、实际Designer示例及加密Demo布局。CI workflow只是已提供模板，本次未连接或触发远程CI。

然后按照 `docs/RELEASE_CHECKLIST.md` 执行鼠标、键盘、IME、剪贴板、焦点、DPI、多屏、Designer编辑/保存/预览失败恢复、长期内存和性能验收。保留日志和操作者记录后再决定发布级别。

## 对外依赖依据

- Microsoft `/GS`：`/GS-`关闭此类编译器缓冲区检查。本包保留用户既定配置，负责人需评估生产风险。
  https://learn.microsoft.com/en-us/cpp/build/reference/gs-buffer-security-check?view=msvc-170
- Microsoft `/NXCOMPAT`：`/NXCOMPAT:NO`改变映像DEP兼容标志；不将其等同于所有架构/系统上全面关闭DEP。
  https://learn.microsoft.com/en-us/cpp/build/reference/nxcompat-compatible-with-data-execution-prevention?view=msvc-170
- WIC `CreateBitmapFromSource` 的 CacheOnLoad：创建时缓存像素，与本版资源图片缓冲生命周期处理对应。
  https://learn.microsoft.com/en-us/windows/win32/api/wincodec/nf-wincodec-iwicimagingfactory-createbitmapfromsource
- XmlLite Security：DTD、递归深度和资源消耗等应显式约束；本版预检不是对不可信输入的完整沙箱。
  https://learn.microsoft.com/en-us/previous-versions/windows/desktop/ms752816(v=vs.85)

**放行结论：受控开发／集成验证源码包，生产稳定发布待Windows验收、许可和安全策略确认。**
