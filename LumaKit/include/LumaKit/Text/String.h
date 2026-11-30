#pragma once

#include <LumaKit/Core/Types.h>
#include <wchar.h>
#include <string.h>

namespace LKT
{
    class String
    {
    public:
        String()
        {
            Allocate(0);
        }

        String(const wchar_t* value)
        {
            Assign(value);
        }

        String(const wchar_t* value, usize length)
        {
            Assign(value, length);
        }

        String(const String& other)
        {
            Assign(other.m_data, other.m_length);
        }

        String(String&& other) noexcept : m_data(other.m_data), m_length(other.m_length), m_capacity(other.m_capacity)
        {
            other.m_data = nullptr;
            other.m_length = 0;
            other.m_capacity = 0;
        }

        ~String()
        {
            delete[] m_data;
        }

        String& operator=(const String& other)
        {
            if (this != &other)
                Assign(other.m_data, other.m_length);
            return *this;
        }

        String& operator=(String&& other) noexcept
        {
            if (this == &other)
                return *this;
            delete[] m_data;
            m_data = other.m_data;
            m_length = other.m_length;
            m_capacity = other.m_capacity;
            other.m_data = nullptr;
            other.m_length = 0;
            other.m_capacity = 0;
            return *this;
        }

        String& operator=(const wchar_t* value)
        {
            Assign(value);
            return *this;
        }

        const wchar_t* CStr() const noexcept
        {
            return m_data ? m_data : L"";
        }

        wchar_t* Data() noexcept
        {
            EnsureStorage();
            return m_data;
        }

        const wchar_t* Data() const noexcept
        {
            return CStr();
        }

        usize Length() const noexcept
        {
            return m_length;
        }

        usize Count() const noexcept
        {
            return m_length;
        }

        bool IsEmpty() const noexcept
        {
            return m_length == 0;
        }

        wchar_t& operator[](usize index) noexcept
        {
            return m_data[index];
        }

        const wchar_t& operator[](usize index) const noexcept
        {
            return CStr()[index];
        }

        wchar_t Back() const noexcept
        {
            return m_length ? CStr()[m_length - 1] : 0;
        }

        void Clear()
        {
            EnsureStorage();
            m_length = 0;
            m_data[0] = 0;
        }

        void Reserve(usize capacity)
        {
            if (capacity <= m_capacity)
                return;
            wchar_t* next = new wchar_t[capacity + 1];
            if (m_data && m_length)
                memcpy(next, m_data, m_length * sizeof(wchar_t));
            next[m_length] = 0;
            delete[] m_data;
            m_data = next;
            m_capacity = capacity;
        }

        void Resize(usize length)
        {
            Reserve(length);
            if (length > m_length)
            {
                for (usize i = m_length; i < length; ++i)
                    m_data[i] = 0;
            }
            m_length = length;
            m_data[m_length] = 0;
        }

        void Assign(const wchar_t* value)
        {
            Assign(value, value ? static_cast<usize>(wcslen(value)) : 0);
        }

        void Assign(const wchar_t* value, usize length)
        {
            if (!value || length == 0)
            {
                ClearAfterAllocate();
                return;
            }
            Reserve(length);
            memcpy(m_data, value, length * sizeof(wchar_t));
            m_length = length;
            m_data[m_length] = 0;
        }

        void Append(const wchar_t* value)
        {
            if (!value)
                return;
            Append(value, static_cast<usize>(wcslen(value)));
        }

        void Append(const String& value)
        {
            Append(value.CStr(), value.Length());
        }

        void Append(const wchar_t* value, usize length)
        {
            if (!value || length == 0)
                return;
            const usize oldLength = m_length;
            Reserve(m_length + length);
            memcpy(m_data + oldLength, value, length * sizeof(wchar_t));
            m_length += length;
            m_data[m_length] = 0;
        }

        void Append(wchar_t value)
        {
            Reserve(m_length + 1);
            m_data[m_length++] = value;
            m_data[m_length] = 0;
        }

        String SubString(usize start, usize length = static_cast<usize>(-1)) const
        {
            if (start >= m_length)
                return String();
            const usize remaining = m_length - start;
            if (length > remaining)
                length = remaining;
            return String(CStr() + start, length);
        }

        int Compare(const String& other) const noexcept
        {
            return wcscmp(CStr(), other.CStr());
        }

        bool Equals(const wchar_t* value) const noexcept
        {
            return wcscmp(CStr(), value ? value : L"") == 0;
        }

        bool StartsWith(const String& prefix) const noexcept
        {
            if (prefix.m_length > m_length)
                return false;
            return wcsncmp(CStr(), prefix.CStr(), prefix.m_length) == 0;
        }

        bool EndsWith(wchar_t character) const noexcept
        {
            return m_length > 0 && m_data[m_length - 1] == character;
        }

        friend bool operator==(const String& left, const String& right) noexcept
        {
            return left.Compare(right) == 0;
        }

        friend bool operator!=(const String& left, const String& right) noexcept
        {
            return !(left == right);
        }

        friend bool operator==(const String& left, const wchar_t* right) noexcept
        {
            return left.Equals(right);
        }

        friend bool operator!=(const String& left, const wchar_t* right) noexcept
        {
            return !left.Equals(right);
        }

    private:
        void EnsureStorage()
        {
            if (!m_data)
                Allocate(0);
        }

        void Allocate(usize capacity)
        {
            m_data = new wchar_t[capacity + 1];
            m_data[0] = 0;
            m_length = 0;
            m_capacity = capacity;
        }

        void ClearAfterAllocate()
        {
            EnsureStorage();
            m_length = 0;
            m_data[0] = 0;
        }

        wchar_t* m_data = nullptr;
        usize m_length = 0;
        usize m_capacity = 0;
    };

    inline String operator+(const String& left, const String& right)
    {
        String result(left);
        result.Append(right);
        return result;
    }

    inline String operator+(const String& left, const wchar_t* right)
    {
        String result(left);
        result.Append(right);
        return result;
    }

    inline String operator+(const wchar_t* left, const String& right)
    {
        String result(left);
        result.Append(right);
        return result;
    }
}
