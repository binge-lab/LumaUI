#pragma once
#include <LumaKit/Text/String.h>

// File operations do not alter the current document until they succeed.
class DesignerDocument final
{
public:
    static bool Read(const LKT::String& path, LKT::String& text, LKT::String& error);
    static bool WriteAtomic(const LKT::String& path, const LKT::String& text, LKT::String& error);
    static LKT::String ExecutableDirectory();
};
