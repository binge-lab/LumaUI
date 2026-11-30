#pragma once

#include <LumaKit/Core/Types.h>
#include <LumaKit/Text/String.h>

namespace LKT
{
    class Time final
    {
    public:
        static u64 MonotonicMilliseconds();
        static String LocalTimestamp();
    };
}
