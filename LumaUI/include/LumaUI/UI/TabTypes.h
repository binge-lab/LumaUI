#pragma once

#include <LumaUI/Graphics/Color.h>

namespace LUI
{
    enum class TabType
    {
        Line,
        Card
    };
    enum class TabPlacement
    {
        Top,
        Bottom,
        Left,
        Right
    };
    enum class TabSize
    {
        Small,
        Middle,
        Large
    };
    // Icon and MenuIcon retain their numeric values for source compatibility.
    // Header hit testing no longer emits them: identity artwork belongs to Header.
    enum class TabHeaderPart
    {
        None,
        Header,
        Icon,
        MenuIcon,
        Menu,
        Close,
        ScrollBackward,
        ScrollForward,
        Add
    };

    struct TabHeaderHit
    {
        TabHeaderPart part = TabHeaderPart::None;
        int index = -1;

        bool operator==(const TabHeaderHit& other) const noexcept
        {
            return part == other.part && index == other.index;
        }

        bool operator!=(const TabHeaderHit& other) const noexcept
        {
            return !(*this == other);
        }
    };

    struct TabHeaderAppearance
    {
        Color hoverBack{};
        Color hoverText{};
        Color hoverBorder{};
        Color pressedBack{};
        Color pressedText{};
        Color pressedBorder{};
        bool hasHoverBack = false;
        bool hasHoverText = false;
        bool hasHoverBorder = false;
        bool hasPressedBack = false;
        bool hasPressedText = false;
        bool hasPressedBorder = false;
    };
}
