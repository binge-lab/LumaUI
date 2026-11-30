#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Memory/ByteBuffer.h>

namespace LKT
{
    class File final
    {
    public:
        static bool Exists(const String& path);
        static bool ReadAllBytes(const String& path, ByteBuffer& data);
        static bool WriteAllBytes(const String& path, const ByteBuffer& data);
        static bool ReadAllTextUtf8(const String& path, String& text);
        static bool WriteAllTextUtf8(const String& path, const String& text);
    };
}
