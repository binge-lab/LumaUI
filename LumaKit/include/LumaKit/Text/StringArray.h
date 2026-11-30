#pragma once

#include <LumaKit/Core/Types.h>
#include <LumaKit/Text/String.h>
#include <new>

namespace LKT
{
    class StringArray final
    {
    public:
        StringArray() noexcept = default;

        ~StringArray()
        {
            Clear();
            ::operator delete(m_data);
        }

        StringArray(const StringArray& other)
        {
            Assign(other);
        }

        StringArray& operator=(const StringArray& other)
        {
            if (this != &other)
                Assign(other);
            return *this;
        }

        usize Count() const noexcept
        {
            return m_count;
        }

        bool IsEmpty() const noexcept
        {
            return m_count == 0;
        }

        String& operator[](usize index) noexcept
        {
            return m_data[index];
        }

        const String& operator[](usize index) const noexcept
        {
            return m_data[index];
        }

        String& Back() noexcept
        {
            return m_data[m_count - 1];
        }

        const String& Back() const noexcept
        {
            return m_data[m_count - 1];
        }

        bool Add(const String& value)
        {
            return PushBack(value);
        }

        bool PushBack(const String& value)
        {
            if (m_count == m_capacity && !Reserve(GrowCapacity(m_count + 1)))
                return false;
            new (m_data + m_count) String(value);
            ++m_count;
            return true;
        }

        bool RemoveAt(usize index)
        {
            if (index >= m_count)
                return false;
            m_data[index].~String();
            for (usize i = index; i + 1 < m_count; ++i)
            {
                new (m_data + i) String(m_data[i + 1]);
                m_data[i + 1].~String();
            }
            --m_count;
            return true;
        }

        void Clear() noexcept
        {
            for (usize i = 0; i < m_count; ++i)
                m_data[i].~String();
            m_count = 0;
        }

        bool Reserve(usize capacity)
        {
            if (capacity <= m_capacity)
                return true;
            String* next = static_cast<String*>(::operator new(sizeof(String) * capacity));
            if (!next)
                return false;
            for (usize i = 0; i < m_count; ++i)
                new (next + i) String(m_data[i]);
            for (usize i = 0; i < m_count; ++i)
                m_data[i].~String();
            ::operator delete(m_data);
            m_data = next;
            m_capacity = capacity;
            return true;
        }

        void Swap(StringArray& other) noexcept
        {
            String* data = m_data;
            m_data = other.m_data;
            other.m_data = data;
            usize count = m_count;
            m_count = other.m_count;
            other.m_count = count;
            usize capacity = m_capacity;
            m_capacity = other.m_capacity;
            other.m_capacity = capacity;
        }

    private:
        void Assign(const StringArray& other)
        {
            Clear();
            Reserve(other.m_count);
            for (usize i = 0; i < other.m_count; ++i)
                PushBack(other.m_data[i]);
        }

        usize GrowCapacity(usize required) const noexcept
        {
            usize capacity = m_capacity == 0 ? 4 : m_capacity * 2;
            return capacity < required ? required : capacity;
        }

        String* m_data = nullptr;
        usize m_count = 0;
        usize m_capacity = 0;
    };
}
