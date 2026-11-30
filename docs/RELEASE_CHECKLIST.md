# 发布验收单（空白验收模板，不是已通过记录）

版本：1.20.17　提交/包SHA：________　机器/OS：________　GPU/驱动：________　DPI：________　验收人/日期：________

## 1. 自动原生门禁（必须）

```powershell
powershell -ExecutionPolicy Bypass -File .\Tools\TestRelease.ps1 -AllConfigurations
```

安装VS2022/v143/C++桌面工具和Windows SDK。脚本对4个配置Rebuild，再运行 NativeReleaseSmoke.exe；结果在 `.build/release-gate/<timestamp>/`，保存build.log、binlog、smoke日志和result.json。任何FAIL/TIMEOUT不能填PASS。关闭占用旧EXE的调试器，不使用旧LIB掩盖编译失败。

| 检查 | 结果 | 日志/责任人 |
|---|---|---|
| Debug x64 构建/冒烟 | 待执行 | |
| Release x64 构建/冒烟 | 待执行 | |
| Debug Win32 构建/冒烟 | 待执行 | |
| Release Win32 构建/冒烟 | 待执行 | |
| RC与加密布局和磁盘内容一致 | 待复核 | |

## 2. Designer（必须）

- 打开中文UTF-8 XAML；修改后标题有星号。New/Open/Close的Yes/No/Cancel行为正确；保存失败和取消另存为不丢文档。
- SaveAs写入另一路径，重新打开内容一致；无权限目录报错且原文件不损坏。
- 正确XAML F5成功；删去结束标签、拼错Width、重复Name、引用不存在ElementName时报告位置，旧成功预览仍可使用。
- 相对图片相对布局目录；从其他CWD启动也正确。选择无密码/有密码ZIP的res图片，错误密码不替换好预览。
- preview中Ctrl+A/C/X/V、右键、Tab和IME正常，不被Designer快捷键劫持；右侧树读取对象，动态移除后无崩溃。
- 高DPI字体、工具栏、树和状态栏可读；长时间编辑预览不持续泄漏。**拖拽设计并非验收范围，因为未实现。**

## 3. 控件与事件（必须）

按Demo每个分类页至少执行：鼠标进入/移出、单击/双击、按下拖出、捕获丢失、禁用、Tab/ShiftTab、焦点切换、窗口缩放。

重点：ComboBox可编辑区无白点和残留蓝框；Splitter持续拖动无消息循环；Tab静态左图标不抢点击；TextBox中文IME、密码、掩码、选区/剪贴板失败安全；菜单靠右下翻转与子菜单命中；FloatPanel目标内拖动/自动收起/嵌套Dialog/Drawer/Esc焦点返回；Badge目标卸载；Navigation折叠Hover；WrapPanel三种紧凑尺寸；Progress增加/减少动画；TextBlock展开/复制/Alert；托盘闪烁和Explorer重启恢复（实际支持情况需记录）。

Events & Data：链式A→B→C、TwoWay、OneTime快照；保存前校验，取值写回无数据丢失；DataGrid刷新/缩减行数、无选择-1、非法单元格读取返回false。多次打开关闭窗口后无陈旧回调访问。

## 4. 性能与稳定性（必须给实测值）

Release构建，分别记录开启/关闭FPS overlay。10万ListView、100万TreeView与DataGrid真实数据源：冷启动、首次布局、筛选/排序/分组、滚动峰值CPU、WorkingSet/PrivateBytes、反复打开关闭100次的内存趋势。测试空集、1项、超长文本和滚动到末尾。不以虚拟化宣称固定毫秒数。

至少100%、150%、200%DPI和双屏切换；缩放、最小化、远程桌面/显卡资源重建；XAML/图片/ZIP错误输入。应用后台线程尚在运行时关闭窗口，确认取消策略有效。

## 5. 分发与安全（负责人签字）

- LICENSE/NOTICE、示例图片/地图/图标等来源已核对：________
- `/GS- /sdl- /NXCOMPAT:NO`保留风险已批准，或另行生成受保护构建：________
- ZipCrypto不存放真实秘密；第三方输入/资源不能默认可信：________
- 目标平台、已知限制、支持渠道、版本号、SHA256、签名/安装卸载策略明确：________
- UIA/屏幕阅读器实测范围，不宣传未通过能力：________

**最终结论：待验收。** 自动脚本不会写入“生产已放行”；项目负责人审核证据后填写允许发布范围。
