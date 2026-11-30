#include <LumaUI/UI/TabItem.h>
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
    void TabItem::SetHeaderMenu(const LKT::String& value)
    {
        if (!CheckAccess())
            return;
        m_headerMenuItems.Clear();
        const LKT::StringArray parts = LKT::StringUtil::Split(value, L'|');
        for (LKT::usize i = 0; i < parts.Count(); ++i)
        {
            LKT::String item = LKT::StringUtil::Trim(parts[i]);
            if (!item.IsEmpty())
                m_headerMenuItems.Add(item);
        }
        InvalidateLayout();
        InvalidateVisual();
    }
}
