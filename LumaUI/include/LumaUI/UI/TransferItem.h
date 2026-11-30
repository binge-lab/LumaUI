#pragma once
#include <LumaKit/Text/String.h>

namespace LUI
{
    // Stable data key, independent of visible row and search result position.
    struct TransferItem
    {
        LKT::String key;
        LKT::String title;
        LKT::String description;
        bool disabled = false;
        bool target = false;
        bool selected = false;
    };
}
