#include <LumaUI/Core/Binding.h>
#include <LumaUI/Core/Property.h>
#include <LumaUI/UI/UIElement.h>
#include <LumaUI/Window/Window.h>
#include <LumaKit/Text/StringUtil.h>

namespace
{
    bool InTree(LUI::UIElement* element, LUI::UIElement* root)
    {
        for (; element; element = element->Parent())
        {
            if (element == root)
                return true;
        }
        return false;
    }
}

namespace LUI
{
    struct BindingManager::PendingChange
    {
        UIElement* source = nullptr;
        LKT::String property;
    };

    BindingManager::~BindingManager()
    {
        Clear();
    }

    void BindingManager::ClearPending()
    {
        for (LKT::usize i = 0; i < m_pending.Count(); ++i)
            delete static_cast<PendingChange*>(m_pending.At(i));
        m_pending.Clear();
    }

    void BindingManager::Clear()
    {
        for (LKT::usize i = 0; i < m_bindings.Count(); ++i)
            delete static_cast<ActiveBinding*>(m_bindings.At(i));
        m_bindings.Clear();
        ClearPending();
        ClearDiagnostics();
        // Do not release an active drain guard from a re-entrant callback.
    }

    void BindingManager::ClearDiagnostics()
    {
        m_lastError.Clear();
        m_failedTransfers = 0;
    }

    void BindingManager::Fail(const LKT::String& message)
    {
        m_lastError = message;
        ++m_failedTransfers;
    }

    LKT::usize BindingManager::UnresolvedCount() const noexcept
    {
        LKT::usize count = 0;
        for (LKT::usize i = 0; i < m_bindings.Count(); ++i)
        {
            const ActiveBinding* binding = static_cast<const ActiveBinding*>(m_bindings.At(i));
            if (binding && !binding->source)
                ++count;
        }
        return count;
    }

    bool BindingManager::Resolve(ActiveBinding& binding)
    {
        if (!binding.source && m_owner && !binding.sourceName.IsEmpty())
            binding.source = m_owner->FindName(binding.sourceName);
        return binding.source != nullptr;
    }

    bool BindingManager::Register(UIElement* target, const BindingSpec& spec)
    {
        if (!target || !m_owner || spec.targetProperty.IsEmpty() || spec.sourceProperty.IsEmpty() ||
            (!spec.directSource && spec.elementName.IsEmpty()))
        {
            Fail(L"Binding requires an owner, target, source and two property names.");
            return false;
        }
        for (LKT::usize i = 0; i < m_bindings.Count(); ++i)
        {
            ActiveBinding* item = static_cast<ActiveBinding*>(m_bindings.At(i));
            if (item && item->target == target && item->targetProperty == spec.targetProperty)
            {
                if (item->sourceProperty == spec.sourceProperty && item->mode == spec.mode &&
                    ((spec.directSource && item->source == spec.directSource) ||
                     (!spec.directSource && item->sourceName == spec.elementName)))
                    return true;
                Fail(L"Only one binding can write a given target property; remove the old binding first.");
                return false;
            }
        }
        ActiveBinding* binding = new ActiveBinding();
        binding->target = target;
        binding->source = spec.directSource;
        binding->sourceName = spec.directSource ? LKT::String() : spec.elementName;
        binding->targetProperty = spec.targetProperty;
        binding->sourceProperty = spec.sourceProperty;
        binding->mode = spec.mode;
        if (!m_bindings.Add(binding))
        {
            delete binding;
            Fail(L"Unable to allocate binding registration.");
            return false;
        }
        // Forward ElementName references are retained. RefreshAll() resolves them
        // after the full root/FloatPanel collection has been attached.
        const bool wasTransferring = m_transferring;
        m_transferring = true;
        if (Resolve(*binding))
            Transfer(*binding, true);
        m_transferring = wasTransferring;
        if (!m_transferring)
            Drain();
        return true;
    }

    bool BindingManager::Transfer(ActiveBinding& binding, bool sourceToTarget)
    {
        if (sourceToTarget && binding.mode == BindingMode::OneTime && binding.initialized)
            return true;
        UIElement* source = sourceToTarget ? binding.source : binding.target;
        UIElement* target = sourceToTarget ? binding.target : binding.source;
        const LKT::String sourceProperty = sourceToTarget ? binding.sourceProperty : binding.targetProperty;
        const LKT::String targetProperty = sourceToTarget ? binding.targetProperty : binding.sourceProperty;
        if (!source || !target || !m_owner)
            return false;
        LKT::String value;
        if (!PropertyEngine::Get(*source, sourceProperty, value))
        {
            Fail(LKT::String(L"Binding cannot read property: ") + sourceProperty);
            return false;
        }
        LKT::String previous;
        const bool unchanged = PropertyEngine::Get(*target, targetProperty, previous) && previous == value;
        // Mark before calling a user-visible setter; its notifications are queued.
        const bool wasInitialized = binding.initialized;
        binding.initialized = true;
        if (!unchanged && !PropertyEngine::Set(*target, targetProperty, value, &m_owner->Resources()))
        {
            // Setters must not synchronously destroy their own control. Binding
            // registrations may be cleared, however: verify membership before use.
            for (LKT::usize i = 0; i < m_bindings.Count(); ++i)
            {
                if (m_bindings.At(i) == &binding)
                {
                    binding.initialized = wasInitialized;
                    break;
                }
            }
            Fail(LKT::String(L"Binding cannot write property/value: ") + targetProperty);
            return false;
        }
        return true;
    }

    void BindingManager::Enqueue(UIElement* source, const LKT::String& property)
    {
        for (LKT::usize i = 0; i < m_pending.Count(); ++i)
        {
            PendingChange* item = static_cast<PendingChange*>(m_pending.At(i));
            if (item && item->source == source && LKT::StringUtil::EqualsIgnoreCase(item->property, property))
                return;
        }
        if (m_pending.Count() >= 4096)
        {
            Fail(L"Binding notification queue limit exceeded; inspect cyclic updates.");
            return;
        }
        PendingChange* item = new PendingChange();
        item->source = source;
        item->property = property;
        if (!m_pending.Add(item))
        {
            delete item;
            Fail(L"Unable to queue binding notification.");
        }
    }

    void BindingManager::Drain()
    {
        if (m_transferring)
            return;
        m_transferring = true;
        unsigned int processed = 0;
        while (!m_pending.IsEmpty())
        {
            if (++processed > 4096)
            {
                Fail(L"Binding propagation limit exceeded; inspect a non-converging cycle.");
                ClearPending();
                break;
            }
            PendingChange* item = static_cast<PendingChange*>(m_pending.At(0));
            m_pending.RemoveAt(0);
            UIElement* source = item->source;
            const LKT::String property = item->property;
            delete item;
            LKT::usize index = 0;
            while (index < m_bindings.Count())
            {
                ActiveBinding* binding = static_cast<ActiveBinding*>(m_bindings.At(index));
                if (binding && Resolve(*binding))
                {
                    if (binding->source == source &&
                        LKT::StringUtil::EqualsIgnoreCase(binding->sourceProperty, property) &&
                        binding->mode != BindingMode::OneTime)
                        Transfer(*binding, true);
                    else if (binding->target == source &&
                             LKT::StringUtil::EqualsIgnoreCase(binding->targetProperty, property) &&
                             binding->mode == BindingMode::TwoWay)
                        Transfer(*binding, false);
                }
                if (index < m_bindings.Count() && m_bindings.At(index) == binding)
                    ++index;
            }
        }
        m_transferring = false;
    }

    void BindingManager::NotifyPropertyChanged(UIElement* source, const LKT::String& property)
    {
        if (!source || property.IsEmpty())
            return;
        Enqueue(source, property);
        Drain();
    }

    void BindingManager::RemoveForTree(UIElement* root)
    {
        if (!root)
            return;
        for (LKT::usize i = m_pending.Count(); i > 0; --i)
        {
            PendingChange* item = static_cast<PendingChange*>(m_pending.At(i - 1));
            if (item && InTree(item->source, root))
            {
                delete item;
                m_pending.RemoveAt(i - 1);
            }
        }
        for (LKT::usize i = m_bindings.Count(); i > 0; --i)
        {
            ActiveBinding* binding = static_cast<ActiveBinding*>(m_bindings.At(i - 1));
            if (!binding)
                continue;
            const bool targetRemoved = InTree(binding->target, root);
            const bool sourceRemoved = InTree(binding->source, root);
            if (targetRemoved || (sourceRemoved && binding->sourceName.IsEmpty()))
            {
                delete binding;
                m_bindings.RemoveAt(i - 1);
            }
            else if (sourceRemoved)
            {
                binding->source = nullptr;
                // A OneTime transfer stays one-time across source replacement.
            }
        }
    }

    void BindingManager::RefreshAll()
    {
        if (m_transferring)
            return;
        m_transferring = true;
        for (LKT::usize i = 0; i < m_bindings.Count(); ++i)
        {
            ActiveBinding* binding = static_cast<ActiveBinding*>(m_bindings.At(i));
            if (binding && Resolve(*binding))
                Transfer(*binding, true);
        }
        m_transferring = false;
        Drain();
    }
}
