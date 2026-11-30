#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    class UIElement;

    struct PropertySetter
    {
        LKT::String property;
        LKT::String value;
    };

    class Style final
    {
    public:
        Style() = default;
        ~Style();

        void SetKey(const LKT::String& value)
        {
            m_key = value;
        }

        void SetTargetType(const LKT::String& value)
        {
            m_targetType = value;
        }

        void SetBasedOn(const LKT::String& value)
        {
            m_basedOn = value;
        }

        const LKT::String& Key() const noexcept
        {
            return m_key;
        }

        const LKT::String& TargetType() const noexcept
        {
            return m_targetType;
        }

        const LKT::String& BasedOn() const noexcept
        {
            return m_basedOn;
        }

        void AddSetter(const LKT::String& property, const LKT::String& value);

        LKT::usize SetterCount() const noexcept
        {
            return m_setters.Count();
        }

        const PropertySetter* SetterAt(LKT::usize index) const noexcept;

    private:
        LKT::String m_key;
        LKT::String m_targetType;
        LKT::String m_basedOn;
        LKT::PointerArray m_setters;
    };

    class ControlTemplate final
    {
    public:
        ControlTemplate() = default;
        ~ControlTemplate();

        void SetKey(const LKT::String& value)
        {
            m_key = value;
        }

        void SetTargetType(const LKT::String& value)
        {
            m_targetType = value;
        }

        const LKT::String& Key() const noexcept
        {
            return m_key;
        }

        const LKT::String& TargetType() const noexcept
        {
            return m_targetType;
        }

        void AddSetter(const LKT::String& property, const LKT::String& value);

        LKT::usize SetterCount() const noexcept
        {
            return m_setters.Count();
        }

        const PropertySetter* SetterAt(LKT::usize index) const noexcept;

    private:
        LKT::String m_key;
        LKT::String m_targetType;
        LKT::PointerArray m_setters;
    };

    struct ResourceValue
    {
        LKT::String key;
        LKT::String value;
    };

    class ResourceDictionary final
    {
    public:
        ResourceDictionary() = default;
        ~ResourceDictionary();
        ResourceDictionary(const ResourceDictionary&) = delete;
        ResourceDictionary& operator=(const ResourceDictionary&) = delete;

        void Clear();
        void Swap(ResourceDictionary& other) noexcept;
        void AddValue(const LKT::String& key, const LKT::String& value);
        // Takes ownership.
        void AddStyle(Style* style);
        // Takes ownership.
        void AddTemplate(ControlTemplate* controlTemplate);

        const LKT::String* FindValue(const LKT::String& key) const noexcept;
        const Style* FindStyle(const LKT::String& key) const noexcept;
        const Style* FindImplicitStyle(const LKT::String& targetType) const noexcept;
        const ControlTemplate* FindTemplate(const LKT::String& key) const noexcept;

        bool ResolveValue(const LKT::String& input, LKT::String& output) const;
        bool ApplyStyle(UIElement& element, const LKT::String& targetType, const LKT::String& styleKey) const;
        bool ApplyTemplate(UIElement& element, const LKT::String& targetType, const LKT::String& templateKey) const;

    private:
        bool ApplyStyleInternal(UIElement& element, const Style& style, int depth) const;

        LKT::PointerArray m_values;
        LKT::PointerArray m_styles;
        LKT::PointerArray m_templates;
    };
}
