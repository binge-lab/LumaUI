# LumaSln v1.19.8 — 实时掩码／分段输入

## 本版修正的需求

v1.19.7 提供了格式字符过滤、最终校验和提交时补分隔符；这不等同于实时掩码。
本版在同一个 TextBox 中增加真实槽位编辑：空输入也显示模板，`.`、`-`、`:` 等是不可删除的固定文字，`_` 是尚未填写槽位的显示字符。

```text
IPv4 空值       ___.___.___.___
IPv4 完整值     192.168.1__.10_
读取的有效值    192.168.1.10

SN 空值         _____-_____-_____-_____
输入 abc        ABC__-_____-_____-_____
完整值          ABCDE-12345-FGHIJ-67890
```

模型不把 `_` 存作用户数据；固定格宽保证填入字符后分隔符的横坐标不移动。
原来的 TextBox 外观、父布局 Padding、单行垂直居中、清除按钮、I 形光标仍保留。

## 配置

```xml
<StackPanel Padding="16" Spacing="12">
    <TextBox Name="ipv4" InputFormat="IPv4" Required="True"
             AllowClear="True" Height="38" />
    <TextBox Name="serial" InputFormat="SerialNumber"
             InputMask="XXXXX-XXXXX-XXXXX-XXXXX"
             CharacterCase="Upper" Required="True" Height="38" />
</StackPanel>
```

宽度仍由父布局分配。上例不需要 Placeholder，也不要把 `___.___.___.___` 写进 Text。
`InputMask` 中 `0`、`X` 等是可编辑槽位的类型；显示占位由 `MaskPromptChar` 控制，默认 `_`。
分隔符一直存在，即使失焦或点击 Clear 也不消失。

### InputEditMode

- `Auto`（默认）：为有默认固定模板的格式启用掩码；存在显式 InputMask 时也启用。
- `Masked`：要求掩码编辑，没有默认模板时必须提供 InputMask。
- `ValidationOnly`：保留 v1.19.7 的普通文本式编辑和提交时校验，不显示固定模板。

```cpp
input.SetInputEditMode(LUI::InputEditMode::Auto);
input.SetInputFormat(LUI::TextInputFormat::IPv4);
input.SetMaskPromptChar(L'_');
```

已有业务需要自由输入，例如 IPv6 zone ID、电话的多种国家写法或可变长序列号，可以明确选择 ValidationOnly。
普通 TextBox（InputFormat=None 且没有 InputMask）行为不变。
InputMode=Number 仍是独立的数值微调方式，不叠加掩码。

### 默认模板

| InputFormat | 空值显示 | 补充规则 |
|---|---|---|
| IPv4 | `___.___.___.___` | 四个必填段，每段1至3位，值0–255，不自动补零 |
| IPv6 | `____:____:____:____:____:____:____:____` | 八个必填十六进制段，每段1至4位；完整压缩地址可以粘贴或 SetText 后展开 |
| Guid | `________-____-____-____-____________` | 8-4-4-4-12 十六进制槽位 |
| MAC | `__:__:__:__:__:__` | 六组十六进制对 |
| SerialNumber | `_____-_____-_____-_____` | 默认四组五位字母／数字；可自定义 InputMask |
| OTP | `______` | 默认六个数字，ExactLength 可配置1至256位 |
| Date | `____-__-__` | 年-月-日固定槽位，最终还检查真实日期 |

IPv6 掩码是展开的八段编辑器。逐键输入 `::` 不压缩模板；完整的 `2001:db8::1` 或含 IPv4 尾部的合法地址通过粘贴/赋值可以展开。
掩码模式不接收 `%zone`；需要 zone ID 使用 ValidationOnly。Email、Domain、URL 等天生可变长格式不会被擅自套上固定长度模板。
Tel、Time、DateTime 或业务号码需要固定布局时，明确给出模板，例如：

```xml
<TextBox InputFormat="Tel" InputMask="000-00000000" />
<TextBox InputFormat="Time" InputMask="00:00:00" />
<TextBox InputFormat="DateTime" InputMask="0000-00-00T00:00:00" />
<TextBox InputFormat="Mask" InputMask="AA00-000000" />
```

### 掩码字符

| Token | 可编辑内容 |
|---|---|
| `0` | ASCII 数字 |
| `A` | ASCII 字母 |
| `X` | ASCII 字母或数字 |
| `H` | 十六进制字符 |
| `*` | ASCII 可打印非空格字符（当前 prompt 字符保留为占位，不作数据） |
| `\` | 将下一个字符转为固定字面量 |

其余字符是固定字面量。比如 `\A\B-0000` 固定前缀为 AB，后接四个数字槽位。
当前上限为256个显示单元，不支持可选槽位、正则重复量词或任意 Unicode 字素槽位。普通文本/ValidationOnly 不受这个 ASCII 槽位模型限制。

## 编辑语义

1. 输入只写可编辑槽位，默认覆盖，不把后面的数据推到另一段。写满一组自动越过分隔符。
2. IPv4/IPv6 的短段可以输入 `.`/`:` 提前进入下一段；不把未使用格补成0。完整段自动跳转后再按同一分隔符，不会误跳过空的下一组。
3. IPv4 段超过255的输入整次拒绝；不静默改成255。不接受具有多个数字的前导零段，避免语义不清。
4. Backspace 清前一个槽位，Delete 清当前槽位；分隔符不被删除，数据不向左坍缩。
5. 选择后输入/粘贴只替换选区中的槽位，选区可跨分隔符；固定文字保持原位。清除按钮及全选删除还原空模板。
6. Left/Right 跳过分隔符；Ctrl+Left/Right 按组导航；Home/End、Shift 选区、鼠标点击和拖选共享显示位置坐标。Tab/Shift+Tab 仍切换控件，不被内部段落占用。
7. 粘贴支持原始字符和带分隔符字符串；完整 GUID 可带大括号，MAC 可使用已有校验器支持的常见写法，IPv6 完整压缩地址可展开。失败时保留原槽位、选区和光标，触发 InputRejectedHandler。
8. 完整全选复制得到带分隔符的有效格式文本；不完整或局部复制保留显示占位以保存位置。剪切不会删除固定文字。密码框继续禁止 Copy/Cut。
9. Ctrl+Z 撤销，Ctrl+Y / Ctrl+Shift+Z 重做（掩码编辑的64步历史）；一段粘贴、一次清除为一个步骤。赋值及规则变更清理历史。
10. IME 预编辑不插入模板、不把分隔符挤走；已提交的 IME 文本按相同的原子粘贴逻辑处理。仍需实机确认不同输入法的候选窗交互。

`FilterInput=False` 不能绕过槽位字符类型或IPv4段范围；掩码本身就是编辑约束。

## 显示、编辑文本、业务取值必须区分

```cpp
LKT::String display = input.MaskedText();   // 例如 192.168.1__.10_
LKT::String editing = input.Text();         // 当前已输入字符及分隔符，不含 prompt
LKT::String raw = input.RawInputText();     // 只含已填槽位字符，不含固定分隔符
bool complete = input.IsMaskComplete();

LKT::String value;
if (input.TryGetInputValue(value))
{
    // 值已完成必要槽位/段，并通过格式和业务校验。
    // IPv4 示例 value == L"192.168.1.10"。
}
```

Text() 和 RawInputText() 可以是不完整的编辑文本；空洞的位置只在 MaskedText()/内部槽位模型中保留。
因此不要仅把 Text() 重新交给独立校验器就绕过控件的槽位完整性判断；业务保存时使用 TryGetInputValue() 或 CommitInput()。
TryGetInputValue 失败不修改输出参数。Required=False 的全空字段允许返回空值。
MinLength/MaxLength/ExactLength 沿用 Text 的长度口径（含分隔符）；固定SN用 InputMask 指定20个槽位即可，不要再设置 MaxLength=20，否则23个字符的带连字符值会被长度规则限制。
IsMaskComplete 只说明结构完整，不意味着2025-02-29等日历语义正确，也不代表外部业务系统确认有效。

程序赋值：

```cpp
if (!input.TrySetText(L"192.168.1.10"))
{
    // 无法装入模板；原内容保留。
}
```

SetText 在掩码模式下使用同一入口，但没有返回值；需要获知失败时使用 TrySetText。
与旧 ValidationOnly 不同，不能映射进槽位的程序赋值也会拒绝，而不是破坏模板。
更换格式/掩码时若旧内容不兼容，新配置不会覆盖原值；先 Clear，再应用新格式。
XAML 在应用 TextBox 各输入规则之后再应用 Text，避免属性书写顺序改变赋值结果。

支持 XAML 属性/绑定读取：InputEditMode、MaskPromptChar、MaskedText、RawInputText、MaskComplete；后面三个为只读诊断。

## Demo 与源码

Input 展示页新增首个 **Masked** 子页，9个示例初始为空模板，提供 Clear to templates、Load samples、Read valid values。
旧36种格式展示保留为 **Validation** 子页，显式使用 ValidationOnly，Basic 子页保留。
MaskedInputDemo.h/.cpp 负责示例回调；没有继续向 Main.cpp 堆叠实现。

`MaskedInput.h/.cpp` 是独立非可视槽位模型，TextBox 调用它完成编辑，再使用共同的内容裁剪与状态边框绘制。
没有新增控件 HWND、计时器、STL、项目模板或第三方运行时。

所有资源布局必须一起更新：磁盘 MainWindow.xaml、Resources/MainPackageInput/MainWindow.xaml、Resources/MainWindowPackage.zip（RCDATA 203）。
包内已经同步，默认加密ZIP密码仍为 LumaDemo#2026。请完整解压到新目录，Clean + Rebuild Release | x64。

## 验证边界

本版包含真实 MaskedInput 与真实 TextBox 的便携回归及 ASan/UBSan 检查；Win32、剪贴板、DirectWrite、绘制和部分宿主行为使用测试替身。
字宽与分隔符坐标检查针对固定单元布局，不是实际Windows字体截图。
未进行 Windows SDK/MSBuild 编译链接，未进行 Windows 实机界面/真实IME测试。
测试脚本及实际执行结果见 Tests/MaskedInputRegression 与 docs/VERIFICATION_V1198.txt。
