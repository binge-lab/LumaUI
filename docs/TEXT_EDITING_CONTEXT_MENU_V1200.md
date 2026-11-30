# LumaSln v1.20.0 — TextBox 文本编辑与默认右键菜单

基线：v1.19.9。能力集成到现有 TextBox，不新增 Input 控件。下文中的右键菜单使用 LumaUI PopupMenu，不是系统原生 EDIT 控件的菜单。

## 1. 默认行为

普通 TextBox 无需增加任何配置，即启用全选、复制、剪切、粘贴、撤销、重做和默认右键菜单。菜单包含 Undo、Redo、Cut、Copy、Paste、Delete、Select all，带共享 SVG 图标和快捷键提示。文字默认英文，跟随现有 Demo 风格；可以通过 Opening 回调替换成中文或其他语言。

鼠标右键打开菜单；Shift+F10 或键盘菜单键也能打开。已有选区保持不变；无选区时右键将插入位置移到命中处。键盘打开时按光标位置定位。菜单打开期间保持 TextBox 编辑焦点，不触发它的失焦校验或规范化。方向键、Enter、Esc 由菜单处理；Tab 关闭菜单，下一次 Tab 恢复控件间焦点导航。

| 操作 | 快捷键 |
|---|---|
| 全选 | Ctrl+A |
| 复制 | Ctrl+C、Ctrl+Insert |
| 粘贴 | Ctrl+V、Shift+Insert、Ctrl+Shift+V（仍是纯文本） |
| 剪切 | Ctrl+X、Shift+Delete |
| 撤销 | Ctrl+Z |
| 重做 | Ctrl+Y、Ctrl+Shift+Z |
| 删除选中内容／当前位置字符 | Delete |
| 删除前一个字符 | Backspace |
| 普通文本按词移动／删除 | Ctrl+左右、Ctrl+Backspace、Ctrl+Delete |
| 选择扩展 | Shift+方向键、Ctrl+Shift+左右 |
| 行首／行尾 | Home、End（多行按逻辑换行，不是自动折行） |
| 文本首／尾 | Ctrl+Home、Ctrl+End；加 Shift 扩选 |
| 打开右键菜单 | Shift+F10、菜单键 |

掩码输入继续采用固定槽位／分组导航：Ctrl+左右按组跳转，Backspace/Delete 清槽，不删除固定分隔符；不能将普通文本的词边界规则套到掩码上。普通文本双击选取一段词／标点／空白；掩码双击选一组。

Window 在应用全局 Accelerator 前，先给焦点控件 OnPreviewKeyDown。TextBox 保留本地编辑组合键，即便对应操作不可用，也不会把 Ctrl+X 等误交给同名应用快捷键。未占用的 Ctrl+S 等仍走 Window Accelerator。含 Alt 的组合不会按 Ctrl 编辑键处理，以免破坏 AltGr 输入。

## 2. XAML

```xml
<StackPanel Padding="16" Spacing="12">
    <TextBox Name="input" Text="支持复制、粘贴和默认右键菜单" Height="38" />
    <TextBox AcceptsReturn="True" WordWrap="True" Height="110" />
    <TextBox Text="只读内容仍可复制" IsReadOnly="True" Height="38" />
    <TextBox IsPassword="True" Height="38" />
    <TextBox InputFormat="IPv4" AllowClear="True" Height="38" />
    <TextBox InputFormat="SerialNumber" CharacterCase="Upper" Height="38" />
    <TextBox ContextMenuEnabled="False" Height="38" />
</StackPanel>
```

ContextMenuEnabled 默认 True。关闭菜单不关闭键盘编辑快捷键。未指定 Width 时，仍由父布局扣除 Padding／Margin 后分配宽度。

## 3. C++ 命令接口

```cpp
input.SelectAll();
bool copied = input.Copy();
bool cut = input.Cut();
bool pasted = input.Paste();
bool undone = input.Undo();
bool redone = input.Redo();
input.ClearUndoHistory();

bool enabled = input.CanExecuteEditCommand(LUI::TextEditCommand::Copy);
bool executed = input.ExecuteEditCommand(LUI::TextEditCommand::Copy);
LKT::String selected = input.SelectedText();

input.SetContextMenuEnabled(true);
// Coordinates are relative to the owning Window client area, in DIPs.
input.ShowContextMenu({100.0f, 120.0f});
// Keyboard invocation uses the caret/selection position.
input.ShowContextMenu({}, true);
```

这些接口在 UI 线程调用。一般在控件已附着到有效 Window 后使用剪贴板；尚未附着时，复制会尝试使用当前 UI 线程的活动窗口，无有效 HWND 时直接失败，不清空原剪贴板。Paste/Copy/Cut 返回 bool，失败不会被当作成功处理。

撤销历史上限 64 步，覆盖普通文本、Number、Mask 的编辑。保存完整值或可逆槽位快照以及光标／选区；不合并连续键入，因此一次字符输入通常是一条历史。真实生效的程序 SetText/SetNumberValue 或格式规则变更会清理旧历史。恢复历史不会写入示例虚影。

## 4. 菜单自定义／本地化

```cpp
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/MenuBar.h>

static bool OnOpening(
    LUI::TextBox& input,
    LUI::PopupMenu& menu,
    void*)
{
    // Existing default entries are already populated. Clear() replaces them;
    // omit Clear() to append application commands instead.
    menu.Clear();
    return menu.AddItem(
        static_cast<unsigned int>(LUI::TextEditCommand::Copy),
        L"复制(&C)", L"Copy", L"Ctrl+C",
        input.CanExecuteEditCommand(LUI::TextEditCommand::Copy)) &&
        menu.AddItem(
        static_cast<unsigned int>(LUI::TextEditCommand::Paste),
        L"粘贴(&P)", L"Paste", L"Ctrl+V",
        input.CanExecuteEditCommand(LUI::TextEditCommand::Paste));
}

input.SetContextMenuOpeningHandler(&OnOpening, nullptr);
```

Opening 返回 false 取消这次菜单。回调内可以调用 menu.Clear() 替换菜单、AddItem()/AddSeparator() 扩展菜单。PopupMenu 数据在 Show 时复制，回调中的局部菜单对象不必长期保存。回调执行期间不要同步销毁 sender 或其祖先。

内置 TextEditCommand 的 ID 1～7 保留给编辑命令。使用这些 ID，即使修改标签，仍由 TextBox 内置命令执行器处理，并重新检查状态。业务自定义命令使用 ID >= 0x10000，通过以下回调接收：

```cpp
static void OnCustomCommand(
    LUI::TextBox& input,
    unsigned int commandId,
    void* context)
{
    if (commandId != 0x10001u) return;
    input.SelectAll();
    const bool copied = input.Copy();
    (void)copied;
    (void)context;
}

input.SetContextMenuCommandHandler(&OnCustomCommand, context);
```

只要没有用 Clear() 替换菜单，默认七项一直存在。LumaDemo 的 InputEditingDemo.h/.cpp 演示追加 Copy entire value；不另建菜单框架。

## 5. 可用状态与数据安全

| 场景 | 行为 |
|---|---|
| 无选中数据 | Copy/Cut/Delete 不可用；Select all 视内容或掩码长度而定 |
| 只读 | 允许选中、全选和复制；禁止粘贴、剪切、删除、撤销／重做等修改 |
| 密码框 | 复制／剪切及 SelectedText 禁止，即使临时揭示密码；粘贴／删除／撤销等仍按可写策略执行 |
| 禁用 | 不执行编辑命令，不打开菜单 |
| 剪贴板无 Unicode 文本 | Paste 不可用 |
| 菜单打开后状态改变 | 点击时重新检查，不直接信任旧菜单的 enabled 状态 |
| IME 预编辑 | 不将预编辑串当已提交文本；破坏性编辑与菜单暂缓，确认串经过原有输入路径 |

复制使用 CF_UNICODETEXT。只有成功写入剪贴板，Cut 才删除选区。分配、锁定和打开失败不清空原剪贴板；EmptyClipboard 成功而 SetClipboardData 失败时，旧剪贴板可能已被系统清空，但输入框文本仍不删除。成功 SetClipboardData 后不释放已转移给系统的 HGLOBAL。

读取剪贴板以 GlobalSize 为界，拒绝缺少终止符、尺寸非法或超过 16MiB 的分配，不对外部内存无界 wcslen。普通多行文本导出换行为 CRLF；粘贴回内部统一 LF，普通单行将换行转为空格。格式输入继续走已有原子校验路径，不通过时不改动数据／选区／历史。

UTF-16 代理对和 CRLF 在方向键及删除边界上保持整体；这不是完整 Unicode grapheme（字素簇）编辑器，组合字符、复杂表情簇没有新增完整分词能力。文本框仍是纯文本控件，不粘贴 HTML／RTF 样式。

### 掩码与示例虚影

完整选中完整 IPv4 等掩码值时复制实际规范值，例如 192.168.1.10，不复制虚影示例。部分选区或部分完成的掩码沿用 v1.19.9 的结构快照策略：可复制 `_` 等空槽标记以保留槽位，不把空槽后的真实字符挪到前面。例如部分 SN 的结构快照可为 AB___-_____-_____-_____，这不是示例虚影，也不表示完整业务值。剪切后固定分隔符保留，空槽重新画虚影。

## 6. 生命周期与当前边界

Window 和 ModalDialog 内的 TextBox 支持右键菜单。菜单绘制在 modal 之后，但不会让输入落到 modal 背后的主页面。关闭 modal 之前先关闭它的编辑菜单。

当前 Window 只有一个通用 Popup 内容槽。TextBox 已经处于该 Popup 子树中时，再用 PopupMenu 替换原 Popup 会删除 TextBox 自己。因此本版明确拒绝这种嵌套菜单打开，保持原弹出输入框存活；Ctrl+A/C/X/V/Z/Y 等键盘操作仍可使用。这不影响主 Window 和 ModalDialog 的输入框，也不影响主输入框关闭 Suggestions 候选列表后打开自己的菜单。未声称实现任意弹窗栈。

关闭菜单沿用现有 generation 标识，避免延后的旧 Close 消息误关新弹窗。移除 TextBox 时先 DetachPopupOwner，防止未执行的菜单命令再回调到已销毁对象。

## 7. 构建与测试

完整包保留 Release /MT、/GS-、/sdl- 和 EXE /NXCOMPAT:NO，Debug 未改变。新增 InputEditingDemo.cpp/.h 已加入项目。磁盘 MainWindow.xaml 与 MainPackageInput 及 RCDATA 203 加密 ZIP 中布局同步。

请使用完整工程，Clean Solution → Rebuild Solution，Release | x64。UIElement 新增虚方法，不能混用旧 obj/lib。

便携测试见 Tests/TextEditingRegression/run.py，可加 --sanitize；操作系统消息、剪贴板和绘制部分为替身，不是 Windows 实测。实机重点测试中文／英文输入法、多显示器负坐标、右键已有选区、Shift+F10、菜单手形、打开／关闭、真实剪贴板占用、只读／密码、掩码部分选区和数值提交。实际执行结果单列在 docs/VERIFICATION_V1200.md。

## Win32 参考（外部规则，不是本工程实测证明）

- WM_CONTEXTMENU：右键、Shift+F10、VK_APPS，屏幕坐标及键盘 -1,-1 语义：
  https://learn.microsoft.com/en-us/windows/win32/menurc/wm-contextmenu
- SetClipboardData：所有权转移、GMEM_MOVEABLE、NULL owner 限制：
  https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setclipboarddata
