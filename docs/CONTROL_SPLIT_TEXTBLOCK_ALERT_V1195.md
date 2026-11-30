# LumaSln v1.19.5 — 分文件组织控件与 TextBlock Alert

基线：v1.19.4。交付版本：v1.19.5（2026-10-12）。

## 一、源码组织

原 `CommonControls.cpp` 中的全部 20 个公开控件已分别放入 `LumaUI/include/LumaUI/UI/<Class>.h` 和 `LumaUI/src/<Class>.cpp`：

| 类别 | 同名文件中的控件 |
|---|---|
| 容器与布局 | Border、SplitterPanel、Splitter、Separator、GroupBox |
| 按钮、输入与进度 | RadioButton、RadioGroup、ToggleSwitch、Slider、ProgressBar |
| 标签页 | TabItem、TabControl |
| 导航 | AnchorItem、Anchor、Breadcrumb |
| 展示与反馈 | Carousel、Rate、Popover、TimelineItem、Timeline |

`TabTypes.h` 和 `RadioTypes.h` 仅存放共享枚举/值类型，避免交叉包含。Breadcrumb 的内部编辑器放在私有 `BreadcrumbEditor.h/.cpp`。`FloatButton` 也从 `Button.cpp` 移回实际的 `FloatButton.cpp`，不再保留“为兼容旧工程把实现塞进其他文件”的空壳。

`CommonControls.cpp` 和 `AdvancedControls.cpp` 已从源包及工程编译项中删除。`CommonControls.h`、`AdvancedControls.h` 保留为**仅含 include 的兼容总头文件**，原使用方不会因 include 路径直接失效；不是第二份类定义或第二套实现。

推荐按需包含：

```cpp
#include <LumaUI/UI/TabControl.h>
#include <LumaUI/UI/Splitter.h>
#include <LumaUI/UI/Breadcrumb.h>
#include <LumaUI/UI/TextBlock.h>
```

每个控件的 `QueryCursor`、`OnMouseCaptureLost` 等实现移回对应 `.cpp`。`Cursor.cpp` 只保留 Window 的统一命中光标与捕获处理。原有 Tab/Splitter/光标/ListView 行为不在本次重构中重写。

## 二、TextBlock 普通模式保持不变

```xml
<TextBlock Text="普通文本" FontSize="16" />
<TextBlock Text="宽度不足时自动换行的文本。" TextWrapping="True" />
```

默认 `Mode="Text"`；没有 Alert 背景、图标或操作按钮。未配置交互区域时不分配 Button 子控件。Plain 模式的光标/鼠标输入仍沿用原有 UIElement 规则，可继承父控件光标。

TextBlock 从 FrameworkElement 改为 Control，复用统一 Back、ARGB/Brush、Border、Foreground 和焦点基础设施；需要全量重新编译，不保证旧 `.obj/.lib` 的二进制兼容。

## 三、Alert 模式

```xml
<TextBlock
    Name="downloadAlert"
    Mode="Alert"
    AlertType="Warning"
    Title="需要确认"
    Description="请选择继续或关闭此消息。较长的文字会自动换行。"
    ShowIcon="True"
    Closable="True"
    CloseDuration="200"
    ActionText="继续" />
```

参考 Ant Design 官方 Alert 的非浮层状态提示、四种状态、描述、图标、关闭及 action 区概念：
https://ant.design/components/alert-cn/

这是 LumaUI 的原生实现，不依赖 React/WebView，不提供 React ErrorBoundary、DOM classNames/styles 等网页 API。Banner 是静态横幅，不自动跑马灯；需要轮播公告时可由既有 Carousel 组合承载。没有自动消失定时器，也不会覆盖创建独立窗口。

### 主要属性（XAML / C++）

| 属性 | 默认值 / 行为 | C++ 设置 |
|---|---|---|
| Mode | Text；可选 Alert | SetMode(TextBlockMode::Alert) |
| Text / Title | 同一份标题文本；两个属性同时给出时后者覆盖 | SetText / SetTitle |
| AlertType / Type | Info；Success、Info、Warning、Error。设置类型会启用 Alert 模式 | SetAlertType(AlertType::Warning) |
| Description | 空；非空时使用更宽松的描述布局 | SetDescription |
| FontSize | 16 | SetFontSize |
| DescriptionFontSize | 14 | SetDescriptionFontSize |
| ShowIcon | false；Banner 未显式设置时默认 true | SetShowIcon |
| Icon / AlertIcon | 空，按类型选择内置状态 SVG | SetAlertIcon |
| Variant | Outlined；Filled 默认不画边框 | SetAlertVariant |
| Banner | false；true 时默认 Warning、显示图标、无圆角/边框 | SetBanner |
| Closable | false | SetClosable |
| CloseDisabled | false；仅禁用关闭按钮，不禁止程序调用 CloseAlert | SetCloseDisabled |
| CloseText | 空则显示 CloseIcon | SetCloseText |
| CloseIcon | Close | SetCloseIcon |
| CloseDuration | 200 毫秒，0 立即关闭，上限 5000 | SetCloseDuration |
| ActionText | 空；非空生成一个 command=0 的小按钮 | SetActionText |
| ActionDisabled | false；只作用于 ActionText 生成的按钮 | SetActionDisabled |
| IsEnabled | true；false 时整个 Alert 不可交互 | SetEnabled |

`Padding`、`CornerRadius`、`BorderEnabled`、`BorderColor`、`BorderThickness`、`Back/BackColor`、`Foreground`、`Opacity` 复用通用属性；显式设置优先于 Alert 默认值。`Back="#30FFFFFF"` 仅使背景层半透明，文字/图标/按钮不跟随变淡；`Opacity` 是整个控件树淡化。

普通 Text 模式只有 `TextWrapping=True` 才换行；Alert 标题和描述始终换行。纵向 auto Height 推荐不写固定 Height，以避免描述被固定高度裁掉。窄宽度时 action 区移到正文下方并换行，关闭按钮独占自己的命中区。

### 多个操作按钮

```xml
<TextBlock Name="updateAlert" Mode="Alert" AlertType="Info"
           Title="有可用更新" Description="请选择安装或查看详情。"
           ShowIcon="True" Closable="True">
    <TextBlock.Actions>
        <Button Name="installButton" Text="安装" Type="Primary"
                ButtonSize="Small" Icon="Download" CommandId="101" />
        <Button Name="detailsButton" Text="详情"
                ButtonSize="Small" CommandId="102" />
    </TextBlock.Actions>
</TextBlock>
```

Action 集合当前接受 Button，不接受任意 UIElement/任意 ReactNode。子按钮使用原 Button 的字体、图标、状态、尺寸、禁用和 Loading API，支持 Tab/Shift+Tab、Enter/Space、手形光标、按下/移出/捕获丢失等反馈；消息正文是非按钮区域，不因鼠标经过改变外观。

```cpp
LUI::TextBlock* alert = dynamic_cast<LUI::TextBlock*>(window.FindName(L"updateAlert"));
if (alert)
{
    alert->AddAction(L"稍后", 103);
    alert->SetAlertActionHandler(&OnAlertAction, context);
    alert->SetAlertClosingHandler(&OnAlertClosing, context);
    alert->SetAlertClosedHandler(&OnAlertClosed, context);
}
```

回调签名：

```cpp
void OnAlertAction(LUI::TextBlock& sender, unsigned int command, void* context);
bool OnAlertClosing(LUI::TextBlock& sender, void* context); // false 取消关闭
void OnAlertClosed(LUI::TextBlock& sender, void* context);  // 动画结束后
```

C++ `AddAction(Button*, command)` 成功时取得所有权并安装内部转发回调；失败时仍由调用方管理指针。请使用 TextBlock 的 action 回调分发 command，不要随后用 Button::SetClickHandler 覆盖内部转发。按钮可通过 Name 查找并修改属性。

所有回调都在 UI 线程执行。回调中不要同步 delete sender、其子按钮或整个视觉树；需要销毁时使用既有 Dispatcher/Post 或窗口关闭消息延后执行。Closing 返回值用于同步取消，不用于同步销毁。

### 关闭、恢复与不可见优化

```cpp
alert->CloseAlert();      // 执行可取消关闭；有宿主时走动画
alert->CloseAlert(false); // 不使用动画，但仍执行 Closing/Closed 回调
alert->ResetAlert();      // 恢复关闭前的 Height/Margin，不重新创建对象
```

程序关闭不要求 Closable=True；CloseDisabled 只影响 UI 关闭按钮。IsEnabled=False 时 CloseAlert 返回 false。Closing/Closed 查询分别使用 `IsClosing()` / `IsClosed()`。

关闭保留对象及子按钮，不在输入分发中删除内存；动画采用现有唯一 Master Timer 的绝对时间淡出和高度收缩。不可见阶段不逐帧重排/重绘，到完成时仍提交一次折叠布局并发出 Closed 回调。完成后 Height=0、垂直 Margin=0，父 StackPanel 自身的 Spacing 规则不改变。ResetAlert 恢复原高度（含 auto）和 Margin。默认没有自动超时消失。

## 四、Demo 与资源

左树 Feedback & overlays 下新增 `TextBlock` 页，名称来源仍为实际 TabItem.Header。根页数量为 39。页面包含普通文本、四种状态、10 个命名 Alert、描述、自定义图标、Banner、Filled、禁用关闭、关闭否决、恢复、多按钮、窄宽度及 ARGB 示例。

示例回调独立放在 `Examples/LumaDemo/TextBlockDemo.h/.cpp`。磁盘、ZIP 打包输入和加密 RCDATA 中的 MainWindow.xaml 必须字节一致。内嵌 ZIP 密码仍为 `LumaDemo#2026`。

## 五、构建与验证范围

工程 `.vcxproj/.filters` 已更新。请解压到新目录，通过根 LumaSln.sln 执行 **Clean + Rebuild / Release x64**，不要混用旧 CommonControls.obj 或旧静态库。原有 Release /MT、/GS-、/sdl-、EXE /NXCOMPAT:NO 不变。

可运行：

```text
python Tests/ControlSplitRegression/run.py
python Tests/TabHeaderRegression/run.py
python Tests/InteractionRegression/run.py
python Tests/ListViewRegression/run.py --sanitize
python Tests/TextBlockRegression/run.py --sanitize
python Tests/validate_v1195.py
```

便携测试编译真实的相关 C++ 实现，但 Win32、DirectWrite、绘制及部分宿主是测试替身。TextBlock 测试覆盖普通文本兼容、状态默认值、Banner 显式优先级、窄宽度/变高布局、真实 Button 键鼠反馈、回调、焦点清理、关闭否决、动画完成/恢复与隐藏重绘抑制；绘制测试只能检查调用/几何，不是 Windows 截图或 GPU 验收。

尚未执行 Windows SDK/MSBuild 编译链接、真实 XmlLite/资源启动、Windows GUI/DPI 和显卡实测。正式使用前请验证四种布局来源、不同主题、Tab 导航、关闭/恢复以及原 Tab/Splitter/ListView 页面。
