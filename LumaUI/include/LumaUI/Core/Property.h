#pragma once

#include <LumaKit/Text/String.h>

namespace LUI
{
    class UIElement;
    class ResourceDictionary;

    class PropertyEngine final
    {
    public:
        static bool Set(UIElement& element,
                        const LKT::String& property,
                        const LKT::String& value,
                        const ResourceDictionary* resources = nullptr);
        static bool Get(const UIElement& element, const LKT::String& property, LKT::String& value);
        static bool SetDouble(UIElement& element, const LKT::String& property, double value);
        static bool GetDouble(const UIElement& element, const LKT::String& property, double& value);
        static bool ParseBinding(const LKT::String& text,
                                 LKT::String& elementName,
                                 LKT::String& sourceProperty,
                                 int& mode);
        static bool ParseStaticResource(const LKT::String& text, LKT::String& key);
        static LKT::String TypeName(const UIElement& element);
    };
}
