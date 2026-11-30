#include <LumaUI/Core/Dispatcher.h>
#include <Windows.h>

namespace LUI
{
    Dispatcher::~Dispatcher()
    {
        Shutdown();
    }

    bool Dispatcher::InitializeOnCurrentThread()
    {
        if (m_threadId != 0)
            return CheckAccess();
        m_threadId = ::GetCurrentThreadId();
        MSG message{};
        ::PeekMessageW(&message, nullptr, WM_USER, WM_USER, PM_NOREMOVE);
        return true;
    }

    bool Dispatcher::CheckAccess() const noexcept
    {
        return m_threadId != 0 && m_threadId == ::GetCurrentThreadId();
    }

    bool Dispatcher::Post(Callback callback, void* context)
    {
        if (!callback || m_threadId == 0)
            return false;
        WorkItem* item = new WorkItem();
        item->callback = callback;
        item->context = context;
        {
            LKT::MutexGuard guard(m_lock);
            if (m_shutdown || !m_queue.Add(item))
            {
                delete item;
                return false;
            }
        }
        return ::PostThreadMessageW(m_threadId, WakeMessage, 0, 0) != FALSE;
    }

    bool Dispatcher::Invoke(Callback callback, void* context, unsigned long timeoutMilliseconds)
    {
        if (!callback || m_threadId == 0)
            return false;
        if (CheckAccess())
        {
            callback(context);
            return true;
        }

        InvokeState* state = new InvokeState();
        state->eventHandle = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
        if (!state->eventHandle)
        {
            delete state;
            return false;
        }
        WorkItem* item = new WorkItem();
        item->callback = callback;
        item->context = context;
        item->invokeState = state;

        {
            LKT::MutexGuard guard(m_lock);
            if (m_shutdown || !m_queue.Add(item))
            {
                delete item;
                ReleaseInvokeState(state);
                ReleaseInvokeState(state);
                return false;
            }
        }

        const bool wakePosted = ::PostThreadMessageW(m_threadId, WakeMessage, 0, 0) != FALSE;
        DWORD waitResult = WAIT_FAILED;
        if (wakePosted)
            waitResult = ::WaitForSingleObject(state->eventHandle, timeoutMilliseconds);

        ReleaseInvokeState(state);
        return wakePosted && waitResult == WAIT_OBJECT_0;
    }

    void Dispatcher::ProcessPending()
    {
        if (!CheckAccess())
            return;
        LKT::PointerArray local;
        {
            LKT::MutexGuard guard(m_lock);
            local.Swap(m_queue);
        }
        for (LKT::usize i = 0; i < local.Count(); ++i)
        {
            WorkItem* item = static_cast<WorkItem*>(local.At(i));
            if (!item)
                continue;
            if (item->callback)
                item->callback(item->context);
            if (item->invokeState)
            {
                ::SetEvent(item->invokeState->eventHandle);
                ReleaseInvokeState(item->invokeState);
            }
            delete item;
        }
        local.Clear();
    }

    void Dispatcher::Shutdown()
    {
        LKT::PointerArray pending;
        {
            LKT::MutexGuard guard(m_lock);
            if (m_shutdown)
                return;
            m_shutdown = true;
            pending.Swap(m_queue);
        }
        DeleteWorkItems(pending, true);
    }

    void Dispatcher::DeleteWorkItems(LKT::PointerArray& items, bool signalInvoke) noexcept
    {
        for (LKT::usize i = 0; i < items.Count(); ++i)
        {
            WorkItem* item = static_cast<WorkItem*>(items.At(i));
            if (!item)
                continue;
            if (item->invokeState)
            {
                if (signalInvoke)
                    ::SetEvent(item->invokeState->eventHandle);
                ReleaseInvokeState(item->invokeState);
            }
            delete item;
        }
        items.Clear();
    }

    void Dispatcher::ReleaseInvokeState(InvokeState* state) noexcept
    {
        if (!state)
            return;
        if (state->references.Decrement() == 0)
        {
            if (state->eventHandle)
                ::CloseHandle(state->eventHandle);
            delete state;
        }
    }
}
