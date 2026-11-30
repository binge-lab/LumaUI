#pragma once
#include <LumaUI/Xaml/XamlReader.h>
#include <objidl.h>

namespace LUI
{
    IStream* CreateXamlTextStream(const LKT::String& text, LKT::String* error);
    bool ValidateXamlStream(IStream* stream, LKT::String* error, XamlDiagnostic* diagnostic);
}
