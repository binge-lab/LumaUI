#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    class UIElement;
    class Window;

    enum class BindingMode
    {
        OneWay,
        TwoWay,
        OneTime
    };

    struct BindingSpec
    {
        LKT::String targetProperty;
        LKT::String elementName;
        LKT::String sourceProperty;
        BindingMode mode = BindingMode::OneWay;
        UIElement* directSource = nullptr;
    };

    struct ActiveBinding
    {
        UIElement* target = nullptr;
        UIElement* source = nullptr;
        LKT::String targetProperty;
        LKT::String sourceProperty;
        BindingMode mode = BindingMode::OneWay;
        LKT::String sourceName;
        bool initialized = false;
    };

    class BindingManager final
    {
    public:
        BindingManager() = default;
        ~BindingManager();

        void SetOwner(Window* owner) noexcept
        {
            m_owner = owner;
        }

        void Clear();
        bool Register(UIElement* target, const BindingSpec& spec);
        void NotifyPropertyChanged(UIElement* source, const LKT::String& property);
        void RefreshAll();
        void RemoveForTree(UIElement* root);

        // Diagnostics describe actual registrations/transfers, not a promise that
        // every C++ setter is also an observable binding property.
        LKT::usize Count() const noexcept
        {
            return m_bindings.Count();
        }
        LKT::usize UnresolvedCount() const noexcept;
        unsigned int FailedTransferCount() const noexcept
        {
            return m_failedTransfers;
        }
        const LKT::String& LastError() const noexcept
        {
            return m_lastError;
        }
        void ClearDiagnostics();

    private:
        struct PendingChange;
        bool Transfer(ActiveBinding& binding, bool sourceToTarget);
        bool Resolve(ActiveBinding& binding);
        void Enqueue(UIElement* source, const LKT::String& property);
        void Drain();
        void ClearPending();
        void Fail(const LKT::String& message);

        Window* m_owner = nullptr;
        LKT::PointerArray m_bindings;
        bool m_transferring = false;
        LKT::PointerArray m_pending;
        LKT::String m_lastError;
        unsigned int m_failedTransfers = 0;
    };
}
