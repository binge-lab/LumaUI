# 开始使用

## 构建与输出

基线声明 Windows 10+，VS2022/v143，C++17。没有 Windows SDK/MSBuild 的环境只能执行便携测试，不能生成经过验证的发布二进制。先从新目录打开根 `LumaSln.sln`，不要混用旧 `.obj/.lib/.res`。

解决方案包含 LumaKit、LumaUI、LumaDesigner、LumaDemo、NativeReleaseSmoke。各项目的输出是自身 `.bin/<Platform>/<Configuration>/`，中间文件是 `.build/...`。LumaDemo 已在根解决方案中。

LumaDemo 默认从 EXE 的 RCDATA 加密 ZIP 加载布局。因此仅改磁盘 MainWindow.xaml 不足以修改该运行方式。按资源文档重打包并重新编译 `.rc`。独立 Demo 解决方案仍保留。

## 最小程序

```cpp
#include <LumaUI/LumaUI.h>

int WINAPI wWinMain(HINSTANCE, HINSTANCE, PWSTR, int showCommand)
{
    LUI::Application application;
    if (!application.Initialize())
        return 1;

    LUI::Window window;
    LUI::XamlWindowLoadOptions options{};
    options.strictAttributes = true;
    LUI::XamlDiagnostic diagnostic;
    options.diagnostic = &diagnostic;
    LKT::String error;
    if (!LUI::XamlReader::LoadWindow(L"MainWindow.xaml", window, options, &error))
    {
        ::MessageBoxW(nullptr, error.CStr(), L"Layout error", MB_ICONERROR);
        return 2;
    }

    // FindName 返回借用指针；窗口/树销毁后不可继续使用。
    LUI::TextBox* input = dynamic_cast<LUI::TextBox*>(window.FindName(L"input"));
    if (!input)
        return 3;
    input->SetText(L"Hello LumaUI");
    window.Show(showCommand);
    return application.Run();
}
```

```xml
<Window Title="Example" Width="800" Height="500" Theme="Light">
  <StackPanel Padding="20" Spacing="12">
    <TextBox Name="input" Height="38" />
    <TextBlock Text="{Binding ElementName=input, Path=Text}" />
  </StackPanel>
</Window>
```

未设置宽度的 Stretch 元素使用父布局提供的内容区；Padding 和 Margin 分层扣除。布局协议是 UIElement.Measure/Arrange；Panel 管理多子控件，ScrollViewer 为单内容分支；WrapPanel 是当前的紧凑/瀑布流实现，不是旧版按行最高项排列。

## 所有权与生命周期

Window.SetContent、Panel.AddChild 等接受原始指针的接口有各自的所有权约定，请读对应声明，不要把栈对象交给拥有子树的容器。FindName/ChildAt 返回的对象通常为借用。回调 context 也是借用；销毁 context 前解除回调。数据源默认借用；takeOwnership=true 才由控件删除，不能再自行 delete。

UI 对象属于创建 Window 的线程。后台任务只处理业务数据，完成后通过 Dispatcher.Post/Invoke 回 UI 线程更新。停止后台任务/取消回调应先于销毁窗口，不能仅依靠裸指针判断是否还活着。不要在事件回调中同步 delete 正在分发事件的自身或祖先；需要结构性销毁时延后到 Dispatcher。
