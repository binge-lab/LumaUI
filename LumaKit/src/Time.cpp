#include <LumaKit/System/Time.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <Windows.h>
#include <wchar.h>

namespace LKT
{
    u64 Time::MonotonicMilliseconds()
    {
        return static_cast<u64>(::GetTickCount64());
    }

    String Time::LocalTimestamp()
    {
        SYSTEMTIME time{};
        ::GetLocalTime(&time);
        wchar_t buffer[32]{};
        swprintf_s(buffer,
                   32,
                   L"%04u-%02u-%02uT%02u:%02u:%02u",
                   time.wYear,
                   time.wMonth,
                   time.wDay,
                   time.wHour,
                   time.wMinute,
                   time.wSecond);
        return String(buffer);
    }
}
