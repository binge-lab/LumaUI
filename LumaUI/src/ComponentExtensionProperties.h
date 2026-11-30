#pragma once
#include <LumaKit/Text/String.h>

namespace LUI
{
    class UIElement;
    bool SetComponentExtensionProperty(UIElement& element, const LKT::String& property, const LKT::String& value);
    bool GetComponentExtensionProperty(const UIElement& element, const LKT::String& property, LKT::String& value);
}
