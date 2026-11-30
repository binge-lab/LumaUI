#pragma once

#include <LumaKit/Core/NonCopyable.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/System/Threading.h>

namespace LUI
{
    class Dispatcher final : private LKT::NonCopyable
    {
    public:
        typedef void (*Callback)(void* context);
        static const unsigned int WakeMessage = 0x8000u + 0x31u;

        Dispatcher() = default;
        ~Dispatcher();

        bool InitializeOnCurrentThread();
        bool CheckAccess() const noexcept;

        unsigned long ThreadId() const noexcept
        {
            return m_threadId;
        }

        bool Post(Callback callback, void* context = nullptr);
        bool Invoke(Callback callback, void* context = nullptr, unsigned long timeoutMilliseconds = 0xFFFFFFFFu);
        void ProcessPending();
        void Shutdown();

    private:
        struct InvokeState
        {
            InvokeState() : references(2)
            {
            }

            HANDLE eventHandle = nullptr;
            LKT::AtomicInt32 references;
        };

        struct WorkItem
        {
            Callback callback = nullptr;
            void* context = nullptr;
            InvokeState* invokeState = nullptr;
        };

        static void ReleaseInvokeState(InvokeState* state) noexcept;
        static void DeleteWorkItems(LKT::PointerArray& items, bool signalInvoke) noexcept;

        unsigned long m_threadId = 0;
        LKT::Mutex m_lock;
        LKT::PointerArray m_queue;
        bool m_shutdown = false;
    };
}
