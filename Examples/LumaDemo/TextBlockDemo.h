#pragma once

namespace LUI
{
    class Window;
}

namespace LumaDemo
{
    // Bind callbacks after the root layout is loaded, regardless of its resource source.
    void WireTextBlockDemo(LUI::Window& window);
}
