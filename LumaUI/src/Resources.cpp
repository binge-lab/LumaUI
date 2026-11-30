#include <LumaUI/Core/Resources.h>
#include <LumaUI/Core/Property.h>
#include <LumaUI/UI/UIElement.h>
#include <LumaKit/Text/StringUtil.h>
#include <wchar.h>

namespace LUI
{
    Style::~Style()
    {
        for (LKT::usize i = 0; i < m_setters.Count(); ++i)
            delete static_cast<PropertySetter*>(m_setters.At(i));
        m_setters.Clear();
    }

    void Style::AddSetter(const LKT::String& property, const LKT::String& value)
    {
        PropertySetter* setter = new PropertySetter();
        setter->property = property;
        setter->value = value;
        if (!m_setters.Add(setter))
            delete setter;
    }

    const PropertySetter* Style::SetterAt(LKT::usize index) const noexcept
    {
        return index < m_setters.Count() ? static_cast<const PropertySetter*>(m_setters.At(index)) : nullptr;
    }

    ControlTemplate::~ControlTemplate()
    {
        for (LKT::usize i = 0; i < m_setters.Count(); ++i)
            delete static_cast<PropertySetter*>(m_setters.At(i));
        m_setters.Clear();
    }

    void ControlTemplate::AddSetter(const LKT::String& property, const LKT::String& value)
    {
        PropertySetter* setter = new PropertySetter();
        setter->property = property;
        setter->value = value;
        if (!m_setters.Add(setter))
            delete setter;
    }

    const PropertySetter* ControlTemplate::SetterAt(LKT::usize index) const noexcept
    {
        return index < m_setters.Count() ? static_cast<const PropertySetter*>(m_setters.At(index)) : nullptr;
    }

    ResourceDictionary::~ResourceDictionary()
    {
        Clear();
    }

    void ResourceDictionary::Clear()
    {
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
            delete static_cast<ResourceValue*>(m_values.At(i));
        for (LKT::usize i = 0; i < m_styles.Count(); ++i)
            delete static_cast<Style*>(m_styles.At(i));
        for (LKT::usize i = 0; i < m_templates.Count(); ++i)
            delete static_cast<ControlTemplate*>(m_templates.At(i));
        m_values.Clear();
        m_styles.Clear();
        m_templates.Clear();
    }

    void ResourceDictionary::Swap(ResourceDictionary& other) noexcept
    {
        m_values.Swap(other.m_values);
        m_styles.Swap(other.m_styles);
        m_templates.Swap(other.m_templates);
    }

    void ResourceDictionary::AddValue(const LKT::String& key, const LKT::String& value)
    {
        if (key.IsEmpty())
            return;
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
        {
            ResourceValue* item = static_cast<ResourceValue*>(m_values.At(i));
            if (item && item->key == key)
            {
                item->value = value;
                return;
            }
        }
        ResourceValue* item = new ResourceValue();
        item->key = key;
        item->value = value;
        if (!m_values.Add(item))
            delete item;
    }

    void ResourceDictionary::AddStyle(Style* style)
    {
        if (!style)
            return;
        for (LKT::usize i = 0; i < m_styles.Count(); ++i)
        {
            Style* current = static_cast<Style*>(m_styles.At(i));
            if (!current)
                continue;
            const bool sameExplicitKey = !style->Key().IsEmpty() && current->Key() == style->Key();
            const bool sameImplicitTarget =
                style->Key().IsEmpty() && current->Key().IsEmpty() &&
                LKT::StringUtil::EqualsIgnoreCase(current->TargetType(), style->TargetType());
            if (sameExplicitKey || sameImplicitTarget)
            {
                delete current;
                m_styles.SetAt(i, style);
                return;
            }
        }
        if (!m_styles.Add(style))
            delete style;
    }

    void ResourceDictionary::AddTemplate(ControlTemplate* controlTemplate)
    {
        if (!controlTemplate)
            return;
        for (LKT::usize i = 0; i < m_templates.Count(); ++i)
        {
            ControlTemplate* current = static_cast<ControlTemplate*>(m_templates.At(i));
            if (current && current->Key() == controlTemplate->Key())
            {
                delete current;
                m_templates.SetAt(i, controlTemplate);
                return;
            }
        }
        if (!m_templates.Add(controlTemplate))
            delete controlTemplate;
    }

    const LKT::String* ResourceDictionary::FindValue(const LKT::String& key) const noexcept
    {
        for (LKT::usize i = 0; i < m_values.Count(); ++i)
        {
            const ResourceValue* item = static_cast<const ResourceValue*>(m_values.At(i));
            if (item && item->key == key)
                return &item->value;
        }
        return nullptr;
    }

    const Style* ResourceDictionary::FindStyle(const LKT::String& key) const noexcept
    {
        for (LKT::usize i = 0; i < m_styles.Count(); ++i)
        {
            const Style* style = static_cast<const Style*>(m_styles.At(i));
            if (style && !style->Key().IsEmpty() && style->Key() == key)
                return style;
        }
        return nullptr;
    }

    const Style* ResourceDictionary::FindImplicitStyle(const LKT::String& targetType) const noexcept
    {
        for (LKT::usize i = 0; i < m_styles.Count(); ++i)
        {
            const Style* style = static_cast<const Style*>(m_styles.At(i));
            if (style && style->Key().IsEmpty() && LKT::StringUtil::EqualsIgnoreCase(style->TargetType(), targetType))
                return style;
        }
        return nullptr;
    }

    const ControlTemplate* ResourceDictionary::FindTemplate(const LKT::String& key) const noexcept
    {
        for (LKT::usize i = 0; i < m_templates.Count(); ++i)
        {
            const ControlTemplate* controlTemplate = static_cast<const ControlTemplate*>(m_templates.At(i));
            if (controlTemplate && controlTemplate->Key() == key)
                return controlTemplate;
        }
        return nullptr;
    }

    bool ResourceDictionary::ResolveValue(const LKT::String& input, LKT::String& output) const
    {
        output = input;
        for (int depth = 0; depth < 16; ++depth)
        {
            LKT::String key;
            if (!PropertyEngine::ParseStaticResource(output, key))
                return true;
            const LKT::String* resource = FindValue(key);
            if (!resource)
                return false;
            output = *resource;
        }
        return false;
    }

    bool ResourceDictionary::ApplyStyleInternal(UIElement& element, const Style& style, int depth) const
    {
        if (depth > 16)
            return false;
        if (!style.BasedOn().IsEmpty())
        {
            LKT::String basedKey = style.BasedOn();
            LKT::String parsed;
            if (PropertyEngine::ParseStaticResource(basedKey, parsed))
                basedKey = parsed;
            if (const Style* based = FindStyle(basedKey))
                ApplyStyleInternal(element, *based, depth + 1);
        }
        for (LKT::usize i = 0; i < style.SetterCount(); ++i)
        {
            const PropertySetter* setter = style.SetterAt(i);
            if (setter)
                PropertyEngine::Set(element, setter->property, setter->value, this);
        }
        return true;
    }

    bool ResourceDictionary::ApplyStyle(UIElement& element,
                                        const LKT::String& targetType,
                                        const LKT::String& styleKey) const
    {
        const Style* style = nullptr;
        if (!styleKey.IsEmpty())
        {
            LKT::String key = styleKey;
            LKT::String parsed;
            if (PropertyEngine::ParseStaticResource(key, parsed))
                key = parsed;
            style = FindStyle(key);
        }
        else
            style = FindImplicitStyle(targetType);
        if (!style)
            return false;
        if (!style->TargetType().IsEmpty() && !LKT::StringUtil::EqualsIgnoreCase(style->TargetType(), targetType))
            return false;
        return ApplyStyleInternal(element, *style, 0);
    }

    bool ResourceDictionary::ApplyTemplate(UIElement& element,
                                           const LKT::String& targetType,
                                           const LKT::String& templateKey) const
    {
        LKT::String key = templateKey;
        LKT::String parsed;
        if (PropertyEngine::ParseStaticResource(key, parsed))
            key = parsed;
        const ControlTemplate* controlTemplate = FindTemplate(key);
        if (!controlTemplate)
            return false;
        if (!controlTemplate->TargetType().IsEmpty() &&
            !LKT::StringUtil::EqualsIgnoreCase(controlTemplate->TargetType(), targetType))
            return false;
        for (LKT::usize i = 0; i < controlTemplate->SetterCount(); ++i)
        {
            const PropertySetter* setter = controlTemplate->SetterAt(i);
            if (!setter)
                continue;
            LKT::String value = setter->value;
            const wchar_t* prefix = L"{TemplateBinding ";
            const LKT::usize prefixLength = static_cast<LKT::usize>(wcslen(prefix));
            if (value.Length() > prefixLength + 1 && wcsncmp(value.CStr(), prefix, prefixLength) == 0 &&
                value.Back() == L'}')
            {
                LKT::String sourceProperty =
                    LKT::StringUtil::Trim(value.SubString(prefixLength, value.Length() - prefixLength - 1));
                LKT::String current;
                if (PropertyEngine::Get(element, sourceProperty, current))
                    value = current;
            }
            PropertyEngine::Set(element, setter->property, value, this);
        }
        return true;
    }
}
