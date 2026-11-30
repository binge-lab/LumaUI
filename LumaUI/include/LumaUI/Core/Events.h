#pragma once

#include <LumaUI/Graphics/Geometry.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class UIElement;

    // Direct notifications from the Window input router. These are observational:
    // use the control's semantic callbacks (Click, Submit, SelectionChanged, etc.)
    // for business actions. This is not a WPF-style routed-event subscription API.
    enum class InputEventKind
    {
        MouseEnter,
        MouseLeave,
        MouseMove,
        MouseDown,
        MouseUp,
        MouseDoubleClick,
        MouseWheel,
        ContextMenu,
        KeyDown,
        KeyUp,
        TextInput,
        GotFocus,
        LostFocus
    };

    struct RoutedEventArgs
    {
        UIElement* source = nullptr;
        bool handled = false;
    };

    struct MouseEventArgs : RoutedEventArgs
    {
        Point position{};
        bool leftButtonDown = false;
    };

    struct MouseWheelEventArgs : MouseEventArgs
    {
        int delta = 0;
    };

    struct ContextMenuEventArgs : RoutedEventArgs
    {
        Point position{}; // Window client DIPs, not screen pixels.
        bool keyboard = false;
    };

    struct KeyEventArgs : RoutedEventArgs
    {
        unsigned int virtualKey = 0;
        bool shift = false;
        bool control = false;
        bool alt = false;
        bool repeat = false;
    };

    struct TextInputEventArgs : RoutedEventArgs
    {
        wchar_t character = 0;
    };

    struct ImeCompositionEventArgs : RoutedEventArgs
    {
        LKT::String text;
        bool committed = false;
    };

    struct FocusEventArgs : RoutedEventArgs
    {
        UIElement* relatedElement = nullptr;
    };
}
