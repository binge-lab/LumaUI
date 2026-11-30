# LumaSln v1.19.7 — TextBox 格式输入与校验

版本：1.19.7；基线：1.19.6；日期：2026-10-13。

## 1. 设计与使用入口

格式能力集成于既有 `LUI::TextBox`，没有创建第二套输入控件，也不创建原生 EDIT 子窗口。普通 Text、Password、Suggestions、数字微调等原有用法继续保留。UI 呈现和选择、粘贴、输入法、光标沿用现有 TextBox。

使用 `InputFormat` 选择格式，`InputMode` 仍只有既有的 Text / Number。不要同时配置 `InputMode="Number"` 和非 None 的 `InputFormat`：设置非 None 格式切回 Text，设置 Number 则清除格式，最后一次对应设置生效。格式输入为单行。

```xml
<StackPanel Padding="16" Spacing="12">
    <TextBox Name="serverAddress" InputFormat="IPv4"
             Placeholder="192.168.1.10" Required="True"
             AllowClear="True" Height="38" />
    <TextBox Name="ipv6Address" InputFormat="IPv6"
             Placeholder="2001:db8::1" AllowIPv6ZoneId="True"
             AllowClear="True" Height="38" />
    <TextBox Name="contactEmail" InputFormat="Email"
             Placeholder="name@example.com" Required="True"
             ValidationErrorText="请输入有效的邮箱地址。" Height="38" />
    <TextBlock Text="{Binding ElementName=contactEmail, Path=ValidationMessage}"
               TextWrapping="True" />
    <TextBox Name="telephone" InputFormat="Tel"
             Placeholder="+86 (10) 1234-5678 x123" Height="38" />
    <TextBox Name="identifier" InputFormat="Guid"
             Placeholder="f81d4fae-7dec-11d0-a765-00a0c91e6bf6" Height="38" />
    <TextBox Name="serialNumber" InputFormat="SerialNumber"
             InputMask="XXXXX-XXXXX-XXXXX-XXXXX"
             CharacterCase="Upper" Required="True" Height="38" />
</StackPanel>
```

子输入框不指定 Width，保持 Stretch，宽度由父布局在扣除 Padding、Margin 后分配。滚动表单需要换行/横向填充时，使用 `ScrollViewer HorizontalScrollEnabled="False"`。

## 2. 格式清单及精确边界

下表描述**本版本实际实现的策略**。它是本地语法校验，不代表网络可达性、号码分配、邮箱存在、授权有效或服务端数据合法性。表中示例需要配合 Required 等属性决定空值是否允许。

| InputFormat | 示例 | 本版规则 |
|---|---|---|
| None | 普通文本 | 默认值，不额外限制格式。可单独叠加 Required、MinLength、ExactLength 或自定义回调。 |
| IPv4 | `192.168.1.10` | 四段十进制，0–255；拒绝 `01.2.3.4` 等多位前导零；不接受缩写、十六进制或八进制地址。 |
| IPv6 | `2001:db8::1` | 支持八组十六进制、单个 `::`、IPv4 尾部；可选 `%zone`。纯地址不含方括号。 |
| IPAddress | `::ffff:192.0.2.128` | IPv4 或 IPv6 自动判定；同样不含地址外方括号。 |
| IPv4CIDR | `192.168.1.5/24` | IPv4 / 0–32；允许地址带主机位，不自动换算网络地址。 |
| IPv6CIDR | `2001:db8::/64` | IPv6 / 0–128；不接受 zone；不检查主机位是否为零。 |
| CIDR | `10.0.0.0/8` | 自动识别 IPv4/IPv6 前缀，使用对应前缀长度范围。 |
| IPPort | `[2001:db8::1]:443` | IPv4:端口或 [IPv6]:端口；端口 0–65535。不是 hostname:port 解析器。 |
| Port | `65535` | 十进制 0–65535；业务要求必须非零时用自定义校验追加限制。 |
| MAC | `001a.2b3c.4d5e` | 支持 12 位连续十六进制、六对冒号/连字符、三组四位点分；分隔符必须一致。仅 48 位。 |
| Email | `User+Tag@example.com` | 实用 ASCII dot-atom 子集；本地部分不超过64、整体不超过254，不允许首尾或连续点；允许单标签域。 |
| Tel | `+86 (10) 1234-5678 x123` | 宽松电话展示语法；首位可有 +，主号码3–15位数字，支持空格、点、连字符及配对非空括号；可有 x/X/# 引入的1–10位分机。 |
| E164 | `+8613800000000` | 本版采用严格展示形式：+ 后2–15位数字，首数字非零；不带空格/分机，不校验国家号段或号码分配。 |
| Guid | `{F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6}` | 支持标准8-4-4-4-12、带大括号的标准形式、连续32位十六进制；不校验版本/变体、是否唯一或是否全零。 |
| SerialNumber | `SN-2026-AB12` | 无掩码时为 ASCII 字母数字段，段间可有单个 - 或 _，不得连续或在首尾；有 InputMask 时使用掩码。 |
| Digits | `000123` | 仅 ASCII 十进制数字，保留前导零，不自动转换整数。 |
| Integer | `-42` | 可选首位正负号的十进制整数文本；不做机器整数范围限制。 |
| UnsignedInteger | `12345678901234567890` | 仅十进制数字文本，不使用浮点转换；保留前导零。 |
| Decimal | `-12.75` | 可选正负号，一个小数点且至少一个数字；接受 `.5`、`12.`，不接受指数和千分位。 |
| Hex | `0x12AbEF` | 十六进制字符串，可带0x/0X前缀，前缀后必须有数字；不限制为机器整数长度。 |
| OTP | `000123` | 默认6位纯数字；ExactLength 可改成8等其他长度；不做短信或验证码正确性核验。 |
| Date | `2024-02-29` | 固定YYYY-MM-DD，公历实际月/日和闰年校验，年份0001–9999。 |
| Time | `23:59:01.125` | HH:mm 或 HH:mm:ss，可在秒后有小数；小时0–23、分秒0–59。 |
| DateTime | `2026-10-13T12:30:05+08:00` | 日期+T/t/空格+时间；可选Z/z或±HH:mm；有时区时要求秒。无时区时允许分钟精度。 |
| Domain | `example.com` | ASCII字母数字/连字符标签，至少两级；单标签长度≤63，总长≤253（不含可选末尾点）；支持已经转换好的ASCII punycode。 |
| Hostname | `server-01` | 与Domain相同标签规则，但允许单标签。不是任意DNS记录名，不接受下划线。 |
| Url | `https://example.com:443/a%20b?q=1#part` | 仅 http/https/ftp/ws/wss 网络URL，ASCII主机或IPv4/[IPv6]，可选端口0–65535、路径/查询/片段；检查百分号转义。 |
| ColorHex | `#80112233` | 仅 `#RRGGBB` 或 LumaUI 的 `#AARRGGBB`；8位不是CSS的RRGGBBAA顺序。 |
| SemVer | `1.2.3-beta.1+build.7` | 三段数字及可选预发布/构建信息；限制主版本数字和纯数字预发布段的前导零。 |
| Base64 | `Zg==` | 标准字母表、4字符分块与所需填充，检查填充位；不接受内部空白。 |
| Base64Url | `_w` | URL安全字母表，允许省略填充，也接受正确的填充；检查填充位。 |
| Mask | `AB12-3456` | 固定槽位掩码，详见下一节；不是正则表达式。 |
| Custom | 业务约定 | 调用方提供同步验证回调；未设置回调的非空Custom值验证失败。 |

XAML 格式名大小写不敏感，另外支持 `UUID→Guid`、`Serial→SerialNumber`、`Phone→Tel`、`IP→IPAddress`、`Text→None`。C++ 枚举请使用表中规范名称，例如 `TextInputFormat::Guid`。

### 不默默扩张的边界

Email 不支持 SMTPUTF8、本地部分中文、引号邮箱、显示名称或多个地址列表。Url 不支持 Unicode 主机或未转义的国际化路径、userinfo、file/mailto/javascript，也不在UI线程请求网络。IDN 转换及特殊格式应在业务层或 Custom 中实现。

Time/DateTime 是实用固定格式子集，不支持闰秒60、24:00、周日期、序数日期或时区名称；不声称涵盖完整 ISO 8601/RFC 3339。DateTime 不做本地/UTC换算。

Digits/Integer/UnsignedInteger/Decimal/Hex 是**文本格式校验**，不会触发既有数字输入的 Minimum、Maximum、Precision、Step。需要数值微调和自动夹取范围时继续用 `InputMode="Number"`；需要格式加业务范围时追加验证回调。

## 3. 掩码与序列号

所有槽位为必填槽位，固定字面量使用原字符，特殊槽位需要作为字面量时用反斜线转义。掩码仅支持 ASCII，最长1024字符，必须至少含一个槽位。

| 掩码字符 | 含义 |
|---|---|
| `0` | 数字0–9 |
| `A` | ASCII字母A–Z/a–z |
| `X` | ASCII字母或数字 |
| `H` | 十六进制数字 |
| `*` | ASCII可打印非空格字符 |
| `\` | 将下一个字符作为字面量 |

```xml
<TextBox InputFormat="SerialNumber"
         InputMask="XXXXX-XXXXX-XXXXX-XXXXX"
         CharacterCase="Upper" Height="38" />

<TextBox InputFormat="Mask" InputMask="000000"
         Placeholder="六位邮编格式" Height="38" />

<TextBox InputFormat="Mask" InputMask="000-00000000"
         Placeholder="固定格式座机号码" Height="38" />

<TextBox InputFormat="Mask" InputMask="AAXX-0000"
         Placeholder="AB12-3456" Height="38" />
```

本版不会在每次键入时自动插入分隔符或显示占位下划线。输入期间保持用户输入和光标；在 `CommitInput()` / 默认失焦提交时，完整的无分隔符输入可以补齐字面量，再验证，例如：

```text
abcde12345fghij67890 → ABCDE-12345-FGHIJ-67890
AB123456            → AB12-3456
```

未输完的内容不会被截断、补数字或填成一个假完整值。`ValidateInput()` 只校验、不补分隔符；`NormalizeOnCommit="False"` 时请直接输入完整格式。若字面量也可能与下一槽位输入混淆，优先输入含分隔符的完整格式。

邮编、工号、座机、订单号等示例只是固定格式，不验证分配表、行业校验位或业务数据库。授权码/序列号的真实性需另接业务校验，不做虚假的“激活验证”。

## 4. 输入状态、校验时机与反馈

`ValidationState()` 返回：Unchecked（未完成校验）、Empty（空值）、Incomplete（编辑中的未合格值）、Valid、Invalid。使用 `InputValidationResult::Accepted()` 区分允许的可选空值与 Required 空值；不要仅凭 Empty 判断能否提交。

Incomplete 表示当前文本还不满足格式，但允许继续编辑；它不保证仅追加字符就能修正。

| 属性 | 默认值 | 行为 |
|---|---|---|
| InputFormat | None | 选择格式 |
| Required | False | 是否必填 |
| MinLength / MaxLength / ExactLength | 0 | 0表示不额外限制；长度按字符串代码单元计算，默认修剪后校验。OTP的ExactLength=0表示6位。 |
| TrimInput | True | 校验忽略两端ASCII空白；提交规范化时去掉两端空白；格式输入的多字符粘贴/IME提交也处理边缘空白。 |
| FilterInput | True | 对键入、粘贴、IME提交采用允许字符过滤；不是每个字符都要求成为完整IP或邮箱。 |
| NormalizeOnCommit | True | 提交时做支持的规范化；不是每帧/每次按键格式化。 |
| CharacterCase | Preserve | Preserve / Upper / Lower；显式Upper/Lower作用于规范化后的整个值，适合序列号，不宜随意用于区分大小写的标识或Base64。 |
| AllowIPv6ZoneId | True | IPv6、IPAddress、IPPort允许 `%zone`；CIDR和URL仍不允许zone。 |
| ValidationTrigger | LostFocus | LostFocus / TextChanged / Manual，控制自动最终检查/反馈。 |
| BlockInvalidSubmit | True | 校验失败时不执行TextBox的SubmitHandler；不阻止鼠标离开、不锁住Tab键或全局加速键。 |
| ValidationErrorText | 空 | 覆盖错误说明，支持业务本地化；不包含用户敏感输入原文。 |

默认失焦或 Enter/Search 提交时作最终校验；TextChanged 模式在编辑期间更新状态并执行相应自定义校验；Manual 不在失焦时最终提交。各模式仍会维护内建的轻量编辑状态。显式 Enter/Search 或 `CommitInput()` 都要求完整验证，除非业务关闭 BlockInvalidSubmit 放行提交回调。

未完成编辑时不强制显示红框；最终失败或需要即时反馈的Invalid状态使用既有InputStatus/Common Control Chrome错误边框。格式状态转为正常后恢复业务显式设置的Status，而不是永久覆盖它。ValidationMessage 可通过现有绑定显示到外部 TextBlock，输入框本身不额外占据错误说明高度。

### 编辑操作

一个标准TextBox保持同一套选择、退格/删除、Home/End/方向键和剪贴板机制。格式过滤后若候选文本包含不允许的字符，整次插入被拒绝，保留旧值和选区，并调用 InputRejectedHandler；不会从一串错误IP/授权码中悄悄删掉字符拼成另一串“正确值”。超出MaxLength的格式粘贴同样整次拒绝。

值范围或整体结构错误，例如 `999.1.1.1`，不一定在键入时阻止；最终校验才判定不合格。删除始终允许用户回退到不完整状态。程序 `SetText()` 对格式输入保留不合格原文便于显示和诊断，不静默纠正或截断；原有普通Text的MaxLength截断行为不变。

IME 预编辑字符串不参与格式校验；仅最终提交经过同一条插入路径。拒绝提交时清除预编辑视觉并保留原值。此逻辑有便携测试，但真实Windows输入法显示、候选位置及真实剪贴板仍需实机验证。

## 5. 规范化范围

Guid 转为小写8-4-4-4-12，移除外层大括号；MAC 转为大写六对冒号；IPv6 转为小写并压缩最长第一组连续零；Email 默认只降低域名部分大小写、不修改本地部分；Domain/Hostname 转为小写；Mask/带掩码SerialNumber可补齐固定字面量。其余格式默认只做修剪及显式CharacterCase处理。

IPv4映射IPv6输入被接受，规范化输出可使用等值的十六进制尾部，例如 `::ffff:192.0.2.128` 变为 `::ffff:c000:280`。因此不能把本版称为覆盖所有混合表示偏好的完整RFC 5952规范化器。IPPort不自动改写内部地址，CIDR不自动归零主机位，Url不自动改写scheme/host/path大小写。

规范化只在输入完整且结果校验通过时替换Text；失败保留原文。读写控件在值确实发生规范化变化时将光标移到新值结尾；普通键入期间不做这些改写。只读控件不会因失焦修改数据。

## 6. C++ API

```cpp
#include <LumaUI/LumaUI.h>

void ConfigureAddress(LUI::TextBox& input)
{
    input.SetInputFormat(LUI::TextInputFormat::IPv6);
    input.SetRequired(true);
    input.SetAllowIPv6ZoneId(true);
    input.SetValidationTrigger(LUI::InputValidationTrigger::LostFocus);
    input.SetNormalizeOnCommit(true);
    input.SetValidationErrorText(L"请输入有效的 IPv6 地址。");
}

bool AcceptAddress(LUI::TextBox& input)
{
    // Explicit Save buttons should also call this; a Button is not TextBox Submit.
    if (!input.CommitInput())
        return false;
    const LKT::String value = input.Text();
    // Pass value to the application's own configuration layer here.
    return !value.IsEmpty();
}
```

验证接口区别：

```cpp
input.ValidateInput(false); // 编辑阶段检查，不做规范化
input.ValidateInput(true);  // 最终检查，不做规范化
input.NormalizeInput();     // 显式规范化；结果是否合格仍应检查
input.CommitInput();        // 按开关规范化，再最终验证；保存前推荐用它

input.ValidationResult();
input.ValidationState();
input.ValidationMessage();
input.IsInputValid();       // 当前缓存状态，不替代保存前最终校验
```

错误提示和输入拒绝事件：

```cpp
void OnValidationChanged(LUI::TextBox&, const LUI::InputValidationResult& result, void* context)
{
    LUI::TextBlock* label = static_cast<LUI::TextBlock*>(context);
    if (label)
        label->SetText(result.message);
}

void OnInputRejected(LUI::TextBox&, LUI::InputValidationError, void* context)
{
    LUI::TextBlock* label = static_cast<LUI::TextBlock*>(context);
    if (label)
        label->SetText(L"输入字符或长度不符合要求，原内容未改变。");
}

void BindFeedback(LUI::TextBox& input, LUI::TextBlock& label)
{
    input.SetValidationChangedHandler(&OnValidationChanged, &label);
    input.SetInputRejectedHandler(&OnInputRejected, &label);
}
```

### 自定义校验：既可替代格式，也可叠加业务条件

```cpp
LUI::InputValidationState CheckProjectCode(
    LUI::TextBox&,
    const LKT::String& value,
    bool finalValidation,
    LKT::String& message,
    void*)
{
    bool valid = value.Length() == 12 && value.SubString(0, 4) == L"PRJ-";
    for (LKT::usize i = 4; valid && i < value.Length(); ++i)
        valid = value[i] >= L'0' && value[i] <= L'9';

    if (valid)
        return LUI::InputValidationState::Valid;

    message = L"编号必须是 PRJ- 加8位数字。";
    return finalValidation ? LUI::InputValidationState::Invalid
                           : LUI::InputValidationState::Incomplete;
}

void ConfigureProjectCode(LUI::TextBox& input)
{
    input.SetInputFormat(LUI::TextInputFormat::Custom);
    input.SetRequired(true);
    input.SetInputValidatorHandler(&CheckProjectCode, nullptr);
}
```

也可对 `InputFormat::Port` 追加“端口必须非0”等条件；回调在通用和内置规则合格后调用。Required空值不会进入业务校验。默认LostFocus下，未执行自定义最终校验的完整输入保持Unchecked，避免误标Valid。

这些回调是UI线程同步回调，不应请求网络、长时间阻塞或同步删除sender/其视觉树。回调如果修改了文本或规则，旧结果将被丢弃。销毁业务上下文前请撤销回调。当前不提供异步格式验证请求管理。

## 7. 不创建控件也能使用同一个校验器

```cpp
LUI::InputFormatOptions options;
options.required = true;

const LUI::InputValidationResult result =
    LUI::InputFormatValidator::Validate(
        L"192.168.1.1/24", LUI::TextInputFormat::IPv4CIDR, options, true);

if (!result.Accepted())
{
    // result.error / result.message identify the local format problem.
}
```

独立校验器的Custom表示仅通过通用规则；业务回调属于TextBox，所以独立使用Custom时应由调用方自己执行实际业务验证。生产实现不依赖STL、模板、正则库、WinSock、后台线程或新Timer。

## 8. Demo 与资源

根目录 `Examples/LumaDemo/MainWindow.xaml` 的 Input 页新增 Formats / Basic 两个子页。Formats默认显示36个示例，提供“Load valid values / Load invalid values / Validate all”，每项带独立状态说明；Basic保留旧输入例子。720 DIP父容器和Padding决定宽度，子输入框不指定Width。回调在 `InputFormatDemo.h/.cpp` 中单独维护。

资源ID和加载方式不变。原始XAML、Resources/MainPackageInput/MainWindow.xaml和加密MainWindowPackage.zip一致，密码仍为 `LumaDemo#2026`。修改布局后重打包命令：

```bat
python Tools\PackResources.py Examples\LumaDemo\Resources\MainPackageInput ^
    Examples\LumaDemo\Resources\MainWindowPackage.zip --password "LumaDemo#2026"
```

## 9. 构建与测试边界

新增编译单元：LumaUI的InputFormatValidator.cpp、LumaDemo的InputFormatDemo.cpp。相关头文件、VCXPROJ、Filters已接入。使用完整新工程，从根LumaSln.sln执行Clean→Rebuild；不要把新头文件与旧lib混用。保留Release /MT、/GS-、/sdl-及最终EXE /NXCOMPAT:NO。

本次新增格式/编辑回归4920项：361项生产校验器断言、4356项与Python独立解析器对照的生成用例、133项生产TextBox编辑断言、70项通过TextBox提交的有效/无效Demo场景。新增测试执行了ASan/UBSan。另复跑现有5740项便携回归；1271项源码/工程/XAML/资源一致性检查通过。数字为本次实际测试输出，不代表穷举所有格式组合。

Win32、DirectWrite、鼠标宿主、真实剪贴板/输入法部分使用测试替身，未执行Windows SDK/MSBuild编译链接或Windows实机GUI验证。可运行：

```text
python Tests/InputFormatRegression/run.py --sanitize
python Tests/InputFormatRegression/run_editor.py --sanitize
python Tests/validate_v1197.py
```

## 10. 公开规则参考与本版选择

下面是设计参考，不是第三方对本实现的认证。凡本版只实现子集或采用更严格策略，上文均给出范围；业务需求不能仅靠这一层UI验证代替服务端约束。

- IPv6文本及前缀：RFC4291 §2.2–2.3，https://www.rfc-editor.org/rfc/rfc4291.html
- IPv6文本规范化参考：RFC5952，https://www.rfc-editor.org/rfc/rfc5952.html；本版混合地址输出差异见第5节。
- URI/IPv4语法参考：RFC3986，https://www.rfc-editor.org/rfc/rfc3986.html；Url仅采用上述协议白名单的ASCII子集。
- UUID标准文本：RFC9562，https://www.rfc-editor.org/rfc/rfc9562.html；本版加接收compact/braces，不验证版本/变体。
- 电话国家/地区差异背景：WHATWG HTML input tel，https://html.spec.whatwg.org/multipage/input.html#telephone-state-(type=tel)；Tel/E164是本版明确选定的不同本地策略，不声称等同浏览器tel验证。
- E.164：ITU资料入口，https://www.itu.int/rec/T-REC-E.164/en；本版只约束数字展示形式。
- 日期时间表示：RFC3339，https://www.rfc-editor.org/rfc/rfc3339.html；Time/DateTime不包含闰秒等完整标准范围。
- 语义化版本：SemVer2.0，https://semver.org/
- Base64：RFC4648，https://www.rfc-editor.org/rfc/rfc4648.html
