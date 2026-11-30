#pragma once

#include <LumaKit/Core/NonCopyable.h>
#include <Windows.h>

namespace LKT
{
    class Mutex final : private NonCopyable
    {
    public:
        Mutex() noexcept
        {
            ::InitializeCriticalSection(&m_section);
        }

        ~Mutex()
        {
            ::DeleteCriticalSection(&m_section);
        }

        void Lock() noexcept
        {
            ::EnterCriticalSection(&m_section);
        }

        bool TryLock() noexcept
        {
            return ::TryEnterCriticalSection(&m_section) != FALSE;
        }

        void Unlock() noexcept
        {
            ::LeaveCriticalSection(&m_section);
        }

    private:
        CRITICAL_SECTION m_section{};
    };

    class MutexGuard final : private NonCopyable
    {
    public:
        explicit MutexGuard(Mutex& mutex) noexcept : m_mutex(mutex)
        {
            m_mutex.Lock();
        }

        ~MutexGuard()
        {
            m_mutex.Unlock();
        }

    private:
        Mutex& m_mutex;
    };

    class ReadWriteLock final : private NonCopyable
    {
    public:
        ReadWriteLock() noexcept
        {
            ::InitializeSRWLock(&m_lock);
        }

        void LockRead() noexcept
        {
            ::AcquireSRWLockShared(&m_lock);
        }

        void UnlockRead() noexcept
        {
            ::ReleaseSRWLockShared(&m_lock);
        }

        void LockWrite() noexcept
        {
            ::AcquireSRWLockExclusive(&m_lock);
        }

        void UnlockWrite() noexcept
        {
            ::ReleaseSRWLockExclusive(&m_lock);
        }

    private:
        SRWLOCK m_lock = SRWLOCK_INIT;
    };

    class ReadLockGuard final : private NonCopyable
    {
    public:
        explicit ReadLockGuard(ReadWriteLock& lock) noexcept : m_lock(lock)
        {
            m_lock.LockRead();
        }

        ~ReadLockGuard()
        {
            m_lock.UnlockRead();
        }

    private:
        ReadWriteLock& m_lock;
    };

    class WriteLockGuard final : private NonCopyable
    {
    public:
        explicit WriteLockGuard(ReadWriteLock& lock) noexcept : m_lock(lock)
        {
            m_lock.LockWrite();
        }

        ~WriteLockGuard()
        {
            m_lock.UnlockWrite();
        }

    private:
        ReadWriteLock& m_lock;
    };

    class Event final : private NonCopyable
    {
    public:
        Event(bool manualReset = false, bool initialState = false) noexcept
        {
            m_handle = ::CreateEventW(nullptr, manualReset ? TRUE : FALSE, initialState ? TRUE : FALSE, nullptr);
        }

        ~Event()
        {
            if (m_handle)
                ::CloseHandle(m_handle);
        }

        bool IsValid() const noexcept
        {
            return m_handle != nullptr;
        }

        void Set() noexcept
        {
            if (m_handle)
                ::SetEvent(m_handle);
        }

        void Reset() noexcept
        {
            if (m_handle)
                ::ResetEvent(m_handle);
        }

        bool Wait(unsigned long milliseconds = INFINITE) noexcept
        {
            return m_handle && ::WaitForSingleObject(m_handle, milliseconds) == WAIT_OBJECT_0;
        }

        HANDLE Handle() const noexcept
        {
            return m_handle;
        }

    private:
        HANDLE m_handle = nullptr;
    };

    class AtomicInt32 final : private NonCopyable
    {
    public:
        explicit AtomicInt32(long value = 0) noexcept : m_value(value)
        {
        }

        long Load() const noexcept
        {
            return ::InterlockedCompareExchange(&m_value, 0, 0);
        }

        void Store(long value) noexcept
        {
            ::InterlockedExchange(&m_value, value);
        }

        long Increment() noexcept
        {
            return ::InterlockedIncrement(&m_value);
        }

        long Decrement() noexcept
        {
            return ::InterlockedDecrement(&m_value);
        }

        long Exchange(long value) noexcept
        {
            return ::InterlockedExchange(&m_value, value);
        }

    private:
        mutable volatile long m_value = 0;
    };

    inline unsigned long CurrentThreadId() noexcept
    {
        return ::GetCurrentThreadId();
    }
}
