# XAML 来源、资源与诊断

保留四种布局来源：磁盘 XAML、磁盘 ZIP（可有密码）、RCDATA XAML、RCDATA ZIP；本版增加 UTF-16 LKT::String 的 **LoadWindowFromText**，统一走 XmlLite 解析，不写临时布局文件。

```cpp
LUI::XamlWindowLoadOptions options{};
options.quitOnClose = false;       // 辅助预览窗口不会退出主应用
options.strictAttributes = true; // 开发时尽量及早暴露未识别属性
options.assetBaseDirectory = L"C:\MyApp\Layouts";
options.assetZipPath = L"C:\MyApp\Assets.zip"; // 可选，供 res:// 使用
options.zipPassword = L"password";
LUI::XamlDiagnostic diagnostic;
options.diagnostic = &diagnostic;
LKT::String error;
LUI::Window preview; // 每次使用新、未创建的 Window
bool ok = LUI::XamlReader::LoadWindowFromText(xmlText, preview, options, &error);
```

XamlDiagnostic 包含 message、line/column（能确定时从1开始，否则0）和 XML HRESULT。完整 XML 预检禁止 DTD，限制元素深度128，拒绝不完整文档、错误根和重复 Name。内存入口限制16M UTF-16 code units；这是防误用上限，不是安全处理任意不可信资源的沙箱。

`ValidateWindowText` 仅验证 XML/根/名称，不创建控件、不全面验证属性；真正的类型、属性、绑定和资源验证使用 LoadWindowFromText/LoadWindow。严格模式检查 Window 和通用控件未消费属性、未解析或失败的绑定；并非 XSD，不保证每个特殊子语法/资源 Setter 的取值都有穷尽验证。旧加载入口默认 strictAttributes=false，保持兼容；Designer 显式开启。

失败时不留下可用的半成品 HWND，也不向主程序投递 WM_QUIT。使用失败的 Window 应销毁并新建，不在同一个对象上反复拼接旧内容。错误发生时 Designer 保留之前成功的 preview。

## 图片与路径

磁盘 XAML 的相对图片路径默认相对 XAML 所在目录，不依赖进程 CWD。内存布局可显式设置 assetBaseDirectory；Designer 使用正在编辑文件的目录，未保存文档使用 EXE 所在目录。Window.ResolveAssetPath 只解析普通相对路径；`res://` 使用 Window.AssetResources()。

有资源 ZIP 的根布局仍优先使用同一个 ZIP；通过 assetZipPath 选入的包为内存预览提供资源。ImageControl 先保留未附着的相对路径，附着后解码。新增 IsSourceLoaded() 可查询是否已解码；缺失图片不等于 XML 语法错误，业务应检查加载结果。

ZIP 字节缓冲在函数返回后即释放。本版将 WIC 转换结果在缓冲有效期内缓存为 IWICBitmap 像素，避免仅保留懒转换器而间接读失效内存。普通文件图片保留现有解码策略。

## 打包与密码

```bat
python Tools\PackResources.py Examples\LumaDemo\Resources\MainPackageInput Examples\LumaDemo\Resources\MainWindowPackage.zip --password "LumaDemo#2026"
```

先将磁盘 MainWindow.xaml 同步到 MainPackageInput，再打包，再 Rebuild 资源。运行时读取器仍只支持现有 STORE ZIP/传统 ZipCrypto，不是 AES 强加密；密码和资源可能从程序中获得，不能存放服务密钥/长期凭据。资源路径、大小和来源仍应由应用控制，不将第三方任意 ZIP/XAML 当作可信程序配置。
