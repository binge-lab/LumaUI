# LumaSln v1.19.9 — 掩码输入的示例虚影

基线：v1.19.8。此次只调整已有 TextBox 掩码输入的提示显示，不改变输入规则、固定分隔符、真实槽位、删除和验证模型。

## 1. 显示规则

原先的下划线空槽位现在显示低透明度的示例字符。分隔符仍来自 InputMask，保持固定位置；真实输入用正常文字颜色绘制，剩余提示用当前主题 MutedText 颜色乘以 MaskGhostOpacity 绘制。

| 输入类型 | 默认空值时显示的虚影 |
|---|---|
| IPv4 | `192.168.100.100` |
| SN | `ABCDE-12345-FGHIJ-67890` |
| IPv6 | `2001:0db8:0000:0000:0000:0000:0000:0001` |
| GUID | `f81d4fae-7dec-11d0-a765-00a0c91e6bf6` |
| MAC | `00:1A:2B:3C:4D:5E` |
| OTP（默认六位） | `123456` |
| 日期 | `2026-01-23` |
| Tel + `000-00000000` | `010-12345678` |
| 自定义掩码 | 根据数字、字母、十六进制槽位自动生成示例，也可明确指定 |

表格是文字表示；实际控件中上述示例为淡色，而不是默认输入值。固定槽位仍使用 v1.19.8 的固定字符单元，换成字母或数字不会让分隔符移动。父布局 Padding、文本框内部 Padding、滚动、光标和选区继续使用原有位置计算。

### 固定长度的 SN

空值时整条示例为淡色；输入 `AB` 后，前两个字符为正常颜色，其余仍为淡色示例。删除某个字符时，该槽位重新显示虚影，不把后续字符前移。清空恢复虚影，实际 Text 仍为空。

### IPv4 / IPv6 的可选位

IP 分组允许少于最大槽位数的输入。某段已有真实字符时，不在它后面的剩余可选位画虚影：例如输入 `1` 就显示正常颜色的 `1`，余下两格留白，避免看起来像填入 `100`。完全空的分组继续显示完整示例；段内删除形成的中间缺口仍显示淡色提示，但不会自动填补或变为合法数据。

分隔符和预留位置不变，仍可以继续输入第二、第三位；按 `.` 提前进入下一组的行为不变。IPv6 同样处理可选尾部槽位。

## 2. XAML

使用默认虚影不需要配置额外属性：

```xml
<TextBox InputFormat="IPv4" Required="True" AllowClear="True" Height="38" />
```

显式指定示例和淡化程度：

```xml
<StackPanel Padding="16" Spacing="12">
    <TextBox
        Name="ipv4Input"
        InputFormat="IPv4"
        MaskExample="192.168.100.100"
        MaskGhostOpacity="0.35"
        Required="True"
        AllowClear="True"
        Height="38" />

    <TextBox
        Name="serialInput"
        InputFormat="SerialNumber"
        InputMask="XXXXX-XXXXX-XXXXX-XXXXX"
        MaskExample="ABCDE-12345-FGHIJ-67890"
        MaskGhostOpacity="0.35"
        CharacterCase="Upper"
        Required="True"
        AllowClear="True"
        Height="38" />
</StackPanel>
```

不要把示例写进 `Text`，那会被当作实际数据。`InputMask` 中的 `X` 等字符仍是槽位规则，不是示例文字。

`MaskExample` 可采用带分隔符的完整示例，或原掩码解析器能够明确映射的连续文本。例：SN 的 `ABCDE12345FGHIJ67890`。IPv4 示例也可写 `192.168.1.10`，不足三位的分组在固定单元中保留空白。

示例可以在格式和掩码属性之前或之后设置；改变格式、掩码或大小写规则会重建提示缓存。只修改示例或虚影 Alpha 不清空数据、不清空撤销历史、不改光标或选区，也不会触发 TextChanged。

## 3. C++ / 属性接口

```cpp
input.SetMaskExample(L"192.168.100.100");
input.SetMaskGhostOpacity(0.35f);

// 空字符串恢复该格式的自动示例。
input.SetMaskExample(L"");
```

| 属性／方法 | 含义 |
|---|---|
| `MaskExample` / `SetMaskExample()` | 自定义示例文本，默认为空（使用自动示例） |
| `MaskGhostOpacity` / `SetMaskGhostOpacity()` | 仅示例文字的 Alpha 系数，默认 0.35；范围 0～1 |
| `MaskExampleApplied()` | 当前自定义示例是否成功匹配掩码；自动示例或不匹配时为 false |
| `MaskDisplayText()` | 当前屏幕字符组合，包括真实字符、示例和留白；是显示诊断，不是业务值；隐藏密码时真实字符为圆点 |

`MaskGhostOpacity="0"` 隐藏提示字符，但不隐藏实际输入和固定分隔符。大于1或小于0的数值会限制到边界，NaN 归零。

自定义示例的匹配只检查掩码结构和已有槽位规则，不运行业务自定义校验。不匹配时保留原有真实数据，回退到自动示例；不截断错误示例，不悄悄改变掩码。`MaskExampleApplied()` 可用于检查这种情况。泛化的自定义掩码提示是字符槽位示范，不承诺满足额外业务校验。

普通文本或 `InputEditMode="ValidationOnly"` 不启用掩码虚影，仍使用既有 Placeholder 机制。

## 4. 真实数据与显示层严格分开

```cpp
LKT::String value;
if (input.TryGetInputValue(value))
{
    // 这里只包含实际输入且通过最终校验的值。
}
```

虚影不进入 `Text()`、`RawInputText()`、`TryGetInputValue()`、TextChanged、业务验证或撤销记录。空的 Required 输入框即使外观看起来是完整示例，也不能通过提交校验。

为了不破坏 v1.19.8 的结构快照兼容性，`MaskedText()` 和 `MaskPromptChar` 继续使用原有带缺口的结构表示。**它们不再代表虚影外观**：例如 `MaskedText()` 仍可能包含 `_`，但控件不会把它作为屏幕空位绘制。读取屏幕提示组合应使用 `MaskDisplayText()`，读取业务值应使用 `TryGetInputValue()`。

完整且结构有效的全选复制仍复制真实规范值。部分／不完整选区继续复制带缺口占位字符的结构快照，以便同类掩码粘贴恢复；绝不复制淡色示例字符。撤销、重做和配置保留仍使用原结构快照，不能因为虚影与真实内容看起来相同而把空槽位判定为已填。

## 5. Demo 和资源

LumaDemo 的 Input → Masked 子页已更新九个示例：初始数据为空，显示示例虚影；说明区域明确区分未提交 Text 与显示提示。IPv4、SN、业务编码示例展示 MaskExample 和 MaskGhostOpacity 的设置。

磁盘 MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml 和加密 MainWindowPackage.zip 内容一致。默认从 RCDATA ZIP 启动也会使用新界面，无需外置布局文件。

本版保持原有静态 CRT 和 Release 编译／链接配置，没有增加控件类、独立计时器、STL、模板或外部库。

## 6. 检查与验证边界

执行了实际 MaskedInput 模型和 TextBox 编辑／绘制调用的便携测试，新增颜色与字符记录，覆盖虚影与真实字符的 Alpha、固定坐标、短 IP 分段、示例不入数据／剪贴板／历史、Required 校验、属性顺序、错误提示回退、密码及普通输入兼容。

掩码测试（3225 模型 + 242 编辑断言）、既有格式测试（4920 检查）和其他控件回归（5740 断言）均通过，总计 14127。掩码与格式测试启用 ASan/UBSan。另有 1466 项源码／工程／资源检查、20个独立头文件和24个拆分实现单元语法检查；Property.cpp 单独做了语法检查。

所有便携检查涉及 Win32、文字测量和绘制时使用测试替身，未进行 Windows SDK/MSBuild 编译链接或 Windows 实机 GUI 测试。计数代表断言／检查数，不代表独立用户场景数。

建议解压到新目录，打开根 LumaSln.sln，执行 Clean Solution → Rebuild Solution → Release | x64。TextBox 类增加了成员字段，不能混用旧头文件、obj 或 lib。
