#pragma once

#include <Windows.h>
#include <objbase.h>
#include <UIAutomation.h>

namespace LUI
{
    class Window;
    LRESULT HandleAutomationGetObject(Window* window, WPARAM wParam, LPARAM lParam);
}
