#pragma once

#include <LumaKit/Core/Types.h>

namespace LKT
{
    class FloatArray final
    {
    public:
        FloatArray() noexcept = default;

        explicit FloatArray(usize count)
        {
            Resize(count);
        }

        ~FloatArray()
        {
            delete[] m_data;
        }

        FloatArray(const FloatArray& other)
        {
            Assign(other);
        }

        FloatArray& operator=(const FloatArray& other)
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

        float& operator[](usize index) noexcept
        {
            return m_data[index];
        }

        const float& operator[](usize index) const noexcept
        {
            return m_data[index];
        }

        void Clear() noexcept
        {
            m_count = 0;
        }

        bool Resize(usize count)
        {
            if (count > m_capacity && !Reserve(count))
                return false;
            for (usize i = m_count; i < count; ++i)
                m_data[i] = 0.0f;
            m_count = count;
            return true;
        }

        bool Add(float value)
        {
            if (m_count == m_capacity && !Reserve(m_capacity == 0 ? 4 : m_capacity * 2))
                return false;
            m_data[m_count++] = value;
            return true;
        }

        bool Reserve(usize capacity)
        {
            if (capacity <= m_capacity)
                return true;
            float* next = new float[capacity];
            if (!next)
                return false;
            for (usize i = 0; i < m_count; ++i)
                next[i] = m_data[i];
            delete[] m_data;
            m_data = next;
            m_capacity = capacity;
            return true;
        }

        void Swap(FloatArray& other) noexcept
        {
            float* data = m_data;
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
        void Assign(const FloatArray& other)
        {
            Resize(other.m_count);
            for (usize i = 0; i < other.m_count; ++i)
                m_data[i] = other.m_data[i];
        }

        float* m_data = nullptr;
        usize m_count = 0;
        usize m_capacity = 0;
    };
}
