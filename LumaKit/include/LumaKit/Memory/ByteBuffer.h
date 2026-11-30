#pragma once

#include <LumaKit/Core/Types.h>

namespace LKT
{
    class ByteBuffer final
    {
    public:
        ByteBuffer() noexcept = default;

        explicit ByteBuffer(usize count)
        {
            Resize(count);
        }

        ~ByteBuffer()
        {
            delete[] m_data;
        }

        ByteBuffer(const ByteBuffer& other)
        {
            Assign(other);
        }

        ByteBuffer& operator=(const ByteBuffer& other)
        {
            if (this != &other)
                Assign(other);
            return *this;
        }

        usize Count() const noexcept
        {
            return m_count;
        }

        usize Size() const noexcept
        {
            return m_count;
        }

        bool IsEmpty() const noexcept
        {
            return m_count == 0;
        }

        u8* Data() noexcept
        {
            return m_data;
        }

        const u8* Data() const noexcept
        {
            return m_data;
        }

        u8& operator[](usize index) noexcept
        {
            return m_data[index];
        }

        const u8& operator[](usize index) const noexcept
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
                m_data[i] = 0;
            m_count = count;
            return true;
        }

        bool Reserve(usize capacity)
        {
            if (capacity <= m_capacity)
                return true;
            u8* next = new u8[capacity];
            if (!next)
                return false;
            for (usize i = 0; i < m_count; ++i)
                next[i] = m_data[i];
            delete[] m_data;
            m_data = next;
            m_capacity = capacity;
            return true;
        }

    private:
        void Assign(const ByteBuffer& other)
        {
            Resize(other.m_count);
            for (usize i = 0; i < other.m_count; ++i)
                m_data[i] = other.m_data[i];
        }

        u8* m_data = nullptr;
        usize m_count = 0;
        usize m_capacity = 0;
    };
}
