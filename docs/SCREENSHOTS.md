# README 截图与配图维护

中文 · [English](SCREENSHOTS_EN.md) · [项目首页](../readme.md) · [图片目录](../images/README.md)

这套流程用于给 GitHub 首页和使用指南生成**真实 Windows 界面截图**，并在图片上附加控件用途、操作方法和代码说明。

**交付状态：**截图脚本和 Demo 采集入口已提供；本次文档工作在 Linux 完成，未运行 Windows 构建或截图。现有 SVG 是项目视觉与说明图，不能替代运行截图。

## 1. 采集范围

| 类型 | 数量 | 内容 |
|---|---:|---|
| 主题 | 10 | 每个 ThemeKind 各一张，保持相同 Demo 页面便于比较 |
| Glass | 1 | 毛玻璃、完整 Caption 与右侧三键；需要确认真实模糊已经出现 |
| 控件／用法 | 57 | 49 种公开类型以及代码、掩码、建议输入和浮层等用法 |
| Designer | 6 | 工作区、插入控件、属性编辑、结构调整、浮层依附、F5 预览 |
| 合计 | **74** | 中英文说明由同一份清单驱动 |

清单为 [capture-catalog.json](../images/capture-catalog.json)。每项包含稳定 ID、实际 Demo 页与子页、目标名称、交互方式、代码片段、源码依据和输出路径。

## 2. 在 Windows 运行

准备 Windows 10+ 的**可交互、未锁定桌面**，安装 VS2022 的 C++ 桌面开发组件与 Windows SDK，并安装 Python 3 以更新 Markdown 图库。截图过程会切换窗口前景和鼠标位置；留出这一段桌面使用时间。

在仓库根目录执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\CaptureReadme.ps1 -InteractiveManual
python .\Tools\UpdateReadmeGallery.py
python .\Tools\UpdateReadmeGallery.py --check --require-complete
```

第一条命令定位 MSBuild 并构建解决方案，再依次启动 LumaDemo、切换页面／主题和采集。第三条命令只有在 74 项都具备合格的图片记录时返回成功。**部分采集不是全部完成**；剩余项目会保留明确状态。

请使用足够大的显示区域，宽表格示例建议至少 1920 × 1080 且使用 100% 缩放，或提供更大的等效工作区。窗口不能被其他应用遮挡或移出屏幕。若环境不满足，先调整工作区再补拍，不要把空白或缺失区域的截图提交。

### 常用参数

| 参数 | 作用 |
|---|---|
| `-Configuration Release` | Debug 或 Release，默认 Release |
| `-Platform x64` | Win32 或 x64，默认 x64 |
| `-MSBuildPath "...\MSBuild.exe"` | 指定构建工具；未提供时通过 vswhere 查找 |
| `-SkipBuild` | 复用已由这份源码构建的二进制；不生成“构建通过”结论 |
| `-Only button` | 只采集给定 ID，用于补拍 |
| `-SettleMilliseconds 2500` | 增加界面稳定等待时间 |
| `-InteractiveManual` | 启用 Glass 确认、系统托盘和 Designer 编辑步骤的引导 |

例如，使用已有构建补拍按钮：

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\CaptureReadme.ps1 -SkipBuild -Only button
python .\Tools\UpdateReadmeGallery.py
```

补拍只更新所选项目的记录。未参与本次采集的有效记录应保留；一项失败不能被计为新的成功图片。采集结果及日志是排查依据。

## 3. 自动步骤与人工步骤

### 主题和大多数控件

截图专用启动参数让 LumaDemo 使用原有 Window、控件和渲染路径，定位真实 Gallery 页面和命名控件。涉及弹出菜单、浮层或 Tooltip 的项目会执行对应动作。

Panel、ToggleButton、Canvas 和独立 CodeEditor 在截图模式的 **Readme samples** 页演示；这些是实际 LumaUI 控件，仅为补齐使用示例而增加。普通启动不会加入此页。

### Glass

Glass 的刷新请求可能异步排队，返回成功不能单独证明屏幕上已经有模糊位图。因此该项需要 `-InteractiveManual`：

1. 等待 Glass 窗口显示，在窗口后放置有明显颜色或纹理的背景。
2. 确认能够看到模糊，而不是整个窗口只显示纯色回退。
3. 在提示处输入 **G**，按倒计时完成采集。未确认时跳过该项。

说明图、图片后期模糊或纯色主题都不能填充这一位置。采集记录必须带有 `glass_verified_by_operator=true`，图库更新器才会接受。

Glass 为避免捕获自身而使用窗口截图排除。截图专用入口只在实际取图期间暂时解除当前 Demo HWND 的排除状态，并立即恢复；不改变普通启动的 Glass 行为，也不修改 LumaUI 核心捕获调度。

### 系统托盘

TrayIcon 的实际界面位于 Windows 通知区域。脚本会指导你打开 Demo 托盘图标／菜单，用 **Win+Shift+S** 截取该区域并保存 PNG，再输入文件路径。它不会把 Demo 中的托盘介绍页当作系统托盘截图。

### Designer

工作区概览可以采集默认界面。其他项目按终端显示的步骤完成操作，然后等待倒计时：

| ID | 需要展示的操作 |
|---|---|
| `designer-overview` | 五区工作台、菜单和状态区 |
| `designer-insert` | 新建 Canvas，拖入 TextBox、CheckBox 和 Button |
| `designer-properties` | 选择 Button 并打开 Type 属性编辑器 |
| `designer-hierarchy` | 在结构树中将示例按钮重挂接到 TabItem 内容 |
| `designer-floatpanel` | 选择 FloatPanel 的 PlacementTarget，展示依附目标 |
| `designer-preview` | F5 的独立运行窗口，而不是设计画布 |

Designer 不支持通过命令行直接打开任意 XAML。脚本使用当前工程的实际启动行为；编辑步骤在界面中完成。操作详情见 [Designer 指南](DESIGNER_GUIDE.md)。

## 4. 图片和说明

原图保存在 `images/raw/<kind>/<id>.png`。带说明的图片按清单写入 `images/themes/`、`images/glass/`、`images/controls/` 或 `images/designer/`。

图片保留原始界面像素及宽高比，用外扩区域承载以下信息：

- 中英文示例标题。
- 中英文用途或操作说明。
- 代码片段或快捷键。

不要将文字覆盖在控件、错误信息或状态指示器上。`raw/` 默认不提交到 Git；公开仓库使用带说明的 PNG，原图可保留用于复核。

## 5. 更新中英文 Markdown

`UpdateReadmeGallery.py` 根据 `capture-result.json` 更新已有的 `LUMA` 标记区。它检查条目 ID、图片路径、PNG 头、最低尺寸和 SHA-256；只有 `native_execution=true` 的成功采集记录能进入图库。

- 首页展示 10 套主题、Glass、精选控件和 Designer 图片。
- 每个控件图片放到 [控件指南](COMPONENTS.md) 对应章节。
- Designer 完整图片放到中英文 Designer 指南。
- 中英文文档引用同一批带双语说明的 PNG。
- 缺失或失败项保留待采集状态，不插入不存在的图片链接。

图片文件存在只能证明有图片；它不能证明所有交互正确。提交前仍应检查文字可读性、裁切、主题是否正确、弹出状态是否出现，以及截图是否对应当前源码。

## 6. 日志和完成条件

构建与采集过程日志位于 `.build/readme-capture/`，当前结果保存在 [capture-result.json](../images/capture-result.json)。

| 情况 | 判定 |
|---|---|
| Windows / 交互桌面条件不满足 | 不执行原生采集，不宣称成功 |
| MSBuild 失败 | 保存错误，先解决编译问题 |
| 目标不存在、窗口被遮挡、Tooltip 未出现或空白图片 | 该项失败，重新定位原因后补拍 |
| 未启用人工步骤，或选择跳过 | `skipped_manual`，不计为成功 |
| 有成功 PNG 及哈希 | 可插入文档，仍需人工视觉检查 |
| 74 项均采集并人工检查 | 可作为这套 README 图库的完整交付 |

对照 [capture-catalog.json](../images/capture-catalog.json) 逐项验收，不以“脚本启动过”代替“截图完成”。
