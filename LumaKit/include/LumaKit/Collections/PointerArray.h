#pragma once

#include <LumaKit/Core/Types.h>

namespace LKT
{
    // A non-owning dynamically sized array of raw pointers.
    // Ownership is intentionally decided by the class using the array.
    class PointerArray final
    {
    public:
        PointerArray() noexcept = default;

        ~PointerArray()
        {
            delete[] m_data;
        }

        PointerArray(const PointerArray&) = delete;
        PointerArray& operator=(const PointerArray&) = delete;

        usize Count() const noexcept
        {
            return m_count;
        }

        usize Capacity() const noexcept
        {
            return m_capacity;
        }

        bool IsEmpty() const noexcept
        {
            return m_count == 0;
        }

        void* At(usize index) const noexcept
        {
            return index < m_count ? m_data[index] : nullptr;
        }

        void* operator[](usize index) const noexcept
        {
            return At(index);
        }

        bool Add(void* value)
        {
            if (m_count == m_capacity && !Reserve(GrowCapacity(m_count + 1)))
                return false;
            m_data[m_count++] = value;
            return true;
        }

        bool SetAt(usize index, void* value) noexcept
        {
            if (index >= m_count)
                return false;
            m_data[index] = value;
            return true;
        }

        bool RemoveAt(usize index) noexcept
        {
            if (index >= m_count)
                return false;
            for (usize i = index; i + 1 < m_count; ++i)
                m_data[i] = m_data[i + 1];
            --m_count;
            if (m_data)
                m_data[m_count] = nullptr;
            return true;
        }

        void Clear() noexcept
        {
            for (usize i = 0; i < m_count; ++i)
                m_data[i] = nullptr;
            m_count = 0;
        }

        bool Reserve(usize capacity)
        {
            if (capacity <= m_capacity)
                return true;
            void** next = new void*[capacity];
            if (!next)
                return false;
            for (usize i = 0; i < capacity; ++i)
                next[i] = i < m_count ? m_data[i] : nullptr;
            delete[] m_data;
            m_data = next;
            m_capacity = capacity;
            return true;
        }

        void Swap(PointerArray& other) noexcept
        {
            void** data = m_data;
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
        usize GrowCapacity(usize required) const noexcept
        {
            usize capacity = m_capacity == 0 ? 4 : m_capacity * 2;
            return capacity < required ? required : capacity;
        }

        void** m_data = nullptr;
        usize m_count = 0;
        usize m_capacity = 0;
    };
}
