#pragma once
#include <LumaKit/Text/String.h>

namespace LUI
{
    class FloatPanel;
    bool SetFloatPanelPresentationProperty(FloatPanel&, const LKT::String&, const LKT::String&);
    bool GetFloatPanelPresentationProperty(const FloatPanel&, const LKT::String&, LKT::String&);
}
