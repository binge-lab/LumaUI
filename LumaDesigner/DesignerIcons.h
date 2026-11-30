#pragma once
#include <LumaKit/Text/String.h>
class DesignerIcons final
{
public:
    static const wchar_t* ForTag(const LKT::String& tag) noexcept;
    static const wchar_t* ForCategory(const LKT::String& category) noexcept;
};
