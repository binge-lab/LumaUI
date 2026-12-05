# GitHub 文档更新改动清单

日期：2026-12-03。基线：`LumaSln_v12028_2026_12_02.zip`。

完整包共 1,193 个文件；修改 6 个，新增 44 个。旧根 README.md 改为小写 readme.md，并归档旧内容。

LumaUI、LumaKit、LumaDesigner 核心文件与基线逐字节一致。运行截图 0 / 74；当前提供说明图和未在 Windows 执行的采集工具。中英文首页末尾已加入打赏说明及用户提供的微信支付、PayPal 原始二维码。

首页新增 ChatGPT Pro 生成过程说明和项目统计：含首尾 86 个自然日、113 条版本／修订记录（110 个版本号）、84,439 行主体 C/C++。完整历史需求描述字／词数与累计生成量因缺少原始对话保留待统计。

## 修改

- `.gitignore`
- `Examples/LumaDemo/LumaDemo.vcxproj`
- `Examples/LumaDemo/LumaDemo.vcxproj.filters`
- `Examples/LumaDemo/Main.cpp`
- `MANIFEST_SHA256.txt`
- `docs/README.md`

## 新增

- `Examples/LumaDemo/ReadmeCapture.cpp`
- `Examples/LumaDemo/ReadmeCapture.h`
- `Tests/Reports/GitHubDocs_20261203/environment.json`
- `Tests/Reports/GitHubDocs_20261203/gallery_logic.json`
- `Tests/Reports/GitHubDocs_20261203/package_checks.json`
- `Tools/CaptureReadme.ps1`
- `Tools/GenerateReadmeArt.py`
- `Tools/MeasureProjectStats.py`
- `Tools/ReadmeCapture/CaptureImages.cs`
- `Tools/ReadmeCapture/README.md`
- `Tools/ReadmeCapture/check_driver_syntax.py`
- `Tools/ReadmeCapture/portable_declarations.h`
- `Tools/ReadmeCapture/verification/cpp_syntax.json`
- `Tools/ReadmeCapture/verification/demo_compile.log`
- `Tools/ReadmeCapture/verification/demo_syntax.json`
- `Tools/ReadmeCapture/verification/driver_compile.log`
- `Tools/ReadmeCapture/verification/tooling_status.json`
- `Tools/UpdateReadmeGallery.py`
- `docs/CHANGED_FILES_GITHUB_DOCS_20261203.md`
- `docs/COMPONENTS.md`
- `docs/COMPONENTS_EN.md`
- `docs/DESIGNER_GUIDE.md`
- `docs/DESIGNER_GUIDE_EN.md`
- `docs/GITHUB_README_DELIVERY.md`
- `docs/PROJECT_STATS.md`
- `docs/PROJECT_STATS_EN.md`
- `docs/SCREENSHOTS.md`
- `docs/SCREENSHOTS_EN.md`
- `docs/history/README_v12028_before_github_docs.md`
- `docs/project-stats.json`
- `images/README.md`
- `images/branding/lumaui-banner-en.svg`
- `images/branding/lumaui-banner-zh.svg`
- `images/branding/lumaui-logo.svg`
- `images/capture-catalog.json`
- `images/capture-result.json`
- `images/diagrams/designer-workflow.svg`
- `images/diagrams/runtime-stack.svg`
- `images/diagrams/theme-palette.svg`
- `images/donate/paypal-qr.webp`
- `images/donate/wechat-qr.webp`
- `images/theme-palette.json`
- `readme.md`
- `readme_en.md`

## 重命名与归档

- `README.md` → `readme.md`；旧正文在 `docs/history/README_v12028_before_github_docs.md`。

详见 [交付说明](GITHUB_README_DELIVERY.md) 和 [截图流程](SCREENSHOTS.md)。
