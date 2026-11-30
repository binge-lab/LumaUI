#include <LumaUI/UI/SplitterPanel.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    Size SplitterPanel::MeasureOverride(const Size& availableSize)
    {
        return Grid::MeasureOverride(availableSize);
    }

    void SplitterPanel::ArrangeOverride(const Size& finalSize)
    {
        Grid::ArrangeOverride(finalSize);
    }
}
