# GitHub README 文档交付说明

本文件记录 2026-12-03 的文档交付快照。后续源码更新见 [v1.20.29 标题栏修改](CAPTION_THEME_BUTTONS_V12029.md)，当前统计见 [项目统计](PROJECT_STATS.md)。下列历史数字与验证结论按当时范围保留。

日期：2026-12-03。源码基线为已交付的 **LumaUI v1.20.28**；本次为文档与采集工具更新，未改变 LumaUI / LumaKit / LumaDesigner 核心实现及版本号。

## 已交付

- 默认中文首页 [readme.md](../readme.md)，以及可切换的 [readme_en.md](../readme_en.md)。根目录仅保留这一份中文默认 README，避免 Windows 文件系统上的大小写重名。
- 首页明确说明作者使用 ChatGPT Pro 套餐生成项目，作者负责想法、验证和改进；新增双语 [开发过程与统计口径](PROJECT_STATS.md) / [measurement notes](PROJECT_STATS_EN.md)、可复算的统计脚本和 [统计数据](project-stats.json)。当前核实为含首尾 86 个自然日、113 条版本／修订记录（110 个版本号）、84,439 行主体 C/C++ 源码；完整历史描述字／词数和累计生成量暂缺原始对话，未作估算。
- 双语 [控件指南](COMPONENTS.md) / [component guide](COMPONENTS_EN.md)，包含 57 个示例，覆盖 49 种公开类型。
- 双语 [Designer 指南](DESIGNER_GUIDE.md) / [Designer guide](DESIGNER_GUIDE_EN.md)，覆盖工具箱、画布、属性、结构树、XAML、预览、保存和接入项目。
- `images/` 图片目录：6 个原创 SVG 项目视觉／源码说明图，实际主题色数据，以及 74 项真实截图采集计划。
- 中英文首页末尾的自愿打赏说明，以及 `images/donate/` 中的微信支付和 PayPal 二维码；两张 WebP 保留用户提供原图的全部字节，点击可查看原图。
- Windows 截图脚本、Demo 显式启用的采集入口、双语图片注释，以及 Markdown 图库更新工具。
- 旧首页保存在 [历史归档](history/README_v12028_before_github_docs.md)。原有版本记录与测试报告保留历史含义。

首页的信息顺序参考 [Ant Design](https://github.com/ant-design/ant-design) 的项目定位、语言切换、特性、环境、安装／使用和文档入口组织方式。正文、代码示例和 SVG 均按当前 LumaUI 源码制作，没有复制 Ant Design 品牌图片或宣称同等实现范围。

## 尚未完成的实机工作

本次环境为 Linux，无 MSVC、Windows SDK、PowerShell / .NET 编译环境或 Windows 交互桌面。因此：

- Windows 编译和运行 **未执行**。
- PowerShell 脚本 **未执行**，C# 图片工具 **未编译**。
- **真实运行截图为 0 / 74**，没有用 SVG、网页仿制或生成图片冒充。

Windows 上需要完成 10 套主题、1 个 Glass、57 个控件／用法及 6 个 Designer 场景。命令和补拍方法见 [截图维护](SCREENSHOTS.md)。Glass、托盘和部分 Designer 状态需要按引导操作。

## 已进行的检查

完整最终 `Main.cpp` 和新增 `ReadmeCapture.cpp` 通过 GCC C++17 严格便携语法检查，使用当前 LumaUI 公开头文件；这不验证 Windows SDK ABI、MSVC、原生链接或 GPU 像素。

图库更新逻辑检查覆盖初始无截图、临时测试 PNG 的路径插入、失败后移除过期图片链接、拒绝未运行的原生记录、拒绝哈希不符、Glass 确认条件及完整性检查。临时 PNG 仅用于工具逻辑检查，没有放入交付图片目录。

SVG 已渲染并检查可读性；主题图由 `Theme.cpp` 实际值生成。最终打包会核对工程引用、文档链接、源码哈希、大小写重名、资源与 ZIP 内容。

记录入口：

- [采集状态](../images/capture-result.json)
- [C++ 与工具验证状态](../Tools/ReadmeCapture/verification/tooling_status.json)
- [图库逻辑检查](../Tests/Reports/GitHubDocs_20261203/gallery_logic.json)
- [环境检查](../Tests/Reports/GitHubDocs_20261203/environment.json)
- [打包检查](../Tests/Reports/GitHubDocs_20261203/package_checks.json)

## 文件维护

`Tools/GenerateReadmeArt.py` 只生成 SVG 和主题配色数据。`Tools/CaptureReadme.ps1` 负责实际 Windows 图像；`Tools/UpdateReadmeGallery.py` 只将成功且哈希匹配的 PNG 插入文档。

本包没有附带新编译的 EXE / LIB，也没有更改源码的许可证。上传 GitHub 前应由维护者决定并补充项目的 `LICENSE`。
