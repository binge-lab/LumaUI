#include <LumaUI/Core/MaskedInput.h>
#include <string.h>

namespace
{
    bool Digit(wchar_t c) noexcept
    {
        return c >= L'0' && c <= L'9';
    }

    bool Letter(wchar_t c) noexcept
    {
        return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z');
    }

    bool Hex(wchar_t c) noexcept
    {
        return Digit(c) || (c >= L'A' && c <= L'F') || (c >= L'a' && c <= L'f');
    }

    bool Token(wchar_t c) noexcept
    {
        return c == L'0' || c == L'A' || c == L'X' || c == L'H' || c == L'*';
    }
}

namespace LUI
{
    bool MaskedInput::ResolveMask(TextInputFormat f,
                                  const InputFormatOptions& o,
                                  LKT::String& pattern,
                                  InputMaskProfile& profile)
    {
        profile = InputMaskProfile::Fixed;
        pattern = o.mask;
        if (pattern.IsEmpty())
        {
            switch (f)
            {
                case TextInputFormat::IPv4:
                    pattern = L"000.000.000.000";
                    break;
                case TextInputFormat::IPv6:
                    pattern = L"HHHH:HHHH:HHHH:HHHH:HHHH:HHHH:HHHH:HHHH";
                    break;
                case TextInputFormat::Guid:
                    pattern = L"HHHHHHHH-HHHH-HHHH-HHHH-HHHHHHHHHHHH";
                    break;
                case TextInputFormat::MAC:
                    pattern = L"HH:HH:HH:HH:HH:HH";
                    break;
                case TextInputFormat::SerialNumber:
                    pattern = L"XXXXX-XXXXX-XXXXX-XXXXX";
                    break;
                case TextInputFormat::Date:
                    pattern = L"0000-00-00";
                    break;
                case TextInputFormat::OTP:
                {
                    const int count = o.exactLength > 0 ? o.exactLength : 6;
                    if (count > 256)
                        return false;
                    for (int i = 0; i < count; ++i)
                        pattern.Append(L'0');
                    break;
                }
                default:
                    return false;
            }
        }
        if (f == TextInputFormat::IPv4 && pattern == L"000.000.000.000")
            profile = InputMaskProfile::IPv4;
        else if (f == TextInputFormat::IPv6 && pattern == L"HHHH:HHHH:HHHH:HHHH:HHHH:HHHH:HHHH:HHHH")
            profile = InputMaskProfile::IPv6;
        return true;
    }

    bool MaskedInput::Configure(const LKT::String& pattern, InputMaskProfile profile, InputCharacterCase characterCase)
    {
        if (pattern.IsEmpty() || pattern.Length() > 512)
            return false;
        MaskedInput next;
        next.m_pattern = pattern;
        next.m_profile = profile;
        next.m_case = characterCase;
        for (LKT::usize i = 0; i < pattern.Length(); ++i)
        {
            wchar_t c = pattern[i];
            bool literal = !Token(c);
            if (c == L'\\')
            {
                if (++i == pattern.Length())
                    return false;
                c = pattern[i];
                literal = true;
            }
            if (c < 0x20 || c > 0x7e)
                return false;
            next.m_types.Append(literal ? L'L' : c);
            next.m_literals.Append(literal ? c : L' ');
            next.m_values.Append(static_cast<wchar_t>(0));
        }
        if (next.SlotCount() == 0 || next.Length() > 256)
            return false;
        *this = next;
        return true;
    }

    bool MaskedInput::IsSlot(LKT::usize i) const noexcept
    {
        return i < Length() && m_types[i] != L'L';
    }

    bool MaskedInput::IsFilled(LKT::usize i) const noexcept
    {
        return IsSlot(i) && m_values[i] != 0;
    }

    LKT::usize MaskedInput::SlotCount() const noexcept
    {
        LKT::usize n = 0;
        for (LKT::usize i = 0; i < Length(); ++i)
            if (IsSlot(i))
                ++n;
        return n;
    }

    LKT::usize MaskedInput::FilledCount() const noexcept
    {
        LKT::usize n = 0;
        for (LKT::usize i = 0; i < Length(); ++i)
            if (IsFilled(i))
                ++n;
        return n;
    }

    void MaskedInput::Clear() noexcept
    {
        for (LKT::usize i = 0; i < Length(); ++i)
            m_values[i] = 0;
    }

    LKT::usize MaskedInput::NextSlot(LKT::usize from) const noexcept
    {
        while (from < Length() && !IsSlot(from))
            ++from;
        return from < Length() ? from : Length();
    }

    LKT::usize MaskedInput::PreviousSlot(LKT::usize before) const noexcept
    {
        if (before > Length())
            before = Length();
        while (before > 0)
        {
            --before;
            if (IsSlot(before))
                return before;
        }
        return Length();
    }

    LKT::usize MaskedInput::FirstEmptySlot() const noexcept
    {
        for (LKT::usize i = 0; i < Length(); ++i)
            if (IsSlot(i) && !IsFilled(i))
                return i;
        return Length();
    }

    LKT::usize MaskedInput::GroupStart(LKT::usize p) const noexcept
    {
        if (p >= Length())
            p = PreviousSlot(Length());
        while (p > 0 && IsSlot(p - 1))
            --p;
        return p;
    }

    LKT::usize MaskedInput::GroupEnd(LKT::usize p) const noexcept
    {
        while (p < Length() && IsSlot(p))
            ++p;
        return p;
    }

    LKT::usize MaskedInput::NextGroup(LKT::usize p) const noexcept
    {
        return NextSlot(GroupEnd(NextSlot(p)));
    }

    LKT::usize MaskedInput::PreviousGroup(LKT::usize p) const noexcept
    {
        const LKT::usize start = GroupStart(p);
        if (start < p)
            return start;
        const LKT::usize prev = PreviousSlot(start);
        return prev < Length() ? GroupStart(prev) : NextSlot(0);
    }

    wchar_t MaskedInput::MapCase(wchar_t c) const noexcept
    {
        if (m_case == InputCharacterCase::Upper && c >= L'a' && c <= L'z')
            c -= L'a' - L'A';
        if (m_case == InputCharacterCase::Lower && c >= L'A' && c <= L'Z')
            c += L'a' - L'A';
        return c;
    }

    void MaskedInput::SetCharacterCase(InputCharacterCase value) noexcept
    {
        m_case = value;
        for (LKT::usize i = 0; i < Length(); ++i)
            if (IsFilled(i))
                m_values[i] = MapCase(m_values[i]);
    }

    bool MaskedInput::Accepts(LKT::usize p, wchar_t c) const noexcept
    {
        if (!IsSlot(p))
            return false;
        switch (m_types[p])
        {
            case L'0':
                return Digit(c);
            case L'A':
                return Letter(c);
            case L'X':
                return Letter(c) || Digit(c);
            case L'H':
                return Hex(c);
            case L'*':
                return c >= 0x21 && c <= 0x7e;
            default:
                return false;
        }
    }

    bool MaskedInput::CheckGroup(LKT::usize p, bool complete) const noexcept
    {
        if (m_profile == InputMaskProfile::Fixed)
            return true;
        const LKT::usize a = GroupStart(p), b = GroupEnd(a);
        bool gap = false, seen = false;
        unsigned int value = 0;
        LKT::usize digits = 0;
        for (LKT::usize i = a; i < b; ++i)
        {
            if (!IsFilled(i))
            {
                gap = true;
                continue;
            }
            if (complete && gap)
                return false;
            seen = true;
            ++digits;
            if (m_profile == InputMaskProfile::IPv4)
                value = value * 10 + static_cast<unsigned int>(m_values[i] - L'0');
        }
        if (m_profile == InputMaskProfile::IPv4)
        {
            if (value > 255)
                return false;
            // Never silently reinterpret zero-prefixed octets as decimal or octal.
            if (digits > 1 && IsFilled(a) && m_values[a] == L'0')
                return false;
        }
        return !complete || seen;
    }

    bool MaskedInput::IsComplete() const noexcept
    {
        if (!IsConfigured())
            return false;
        if (m_profile == InputMaskProfile::Fixed)
            return FilledCount() == SlotCount();
        for (LKT::usize p = NextSlot(0); p < Length(); p = NextGroup(p))
            if (!CheckGroup(p, true))
                return false;
        return true;
    }

    bool MaskedInput::SameSlots(const MaskedInput& b) const noexcept
    {
        return m_pattern == b.m_pattern && m_profile == b.m_profile && Length() == b.Length() &&
               (Length() == 0 || memcmp(m_values.Data(), b.m_values.Data(), Length() * sizeof(wchar_t)) == 0);
    }

    LKT::String MaskedInput::Display(wchar_t prompt, bool password) const
    {
        LKT::String result;
        result.Reserve(Length());
        for (LKT::usize i = 0; i < Length(); ++i)
            result.Append(!IsSlot(i) ? m_literals[i] : (!IsFilled(i) ? prompt : (password ? L'\x2022' : m_values[i])));
        return result;
    }

    bool MaskedInput::BuildExample(const LKT::String& value, LKT::String& display) const
    {
        if (!IsConfigured() || value.IsEmpty())
            return false;
        // Parse on a detached model. A hint must never fill this editor's slots,
        // change completeness, emit events, or enter its undo/clipboard history.
        MaskedInput sample = *this;
        sample.Clear();
        if (!sample.Assign(value) || !sample.IsComplete())
            return false;
        display = sample.Display(L' ');
        return true;
    }

    LKT::String MaskedInput::DefaultExample(TextInputFormat format) const
    {
        if (!IsConfigured())
            return LKT::String();
        const wchar_t* value = nullptr;
        switch (format)
        {
            case TextInputFormat::IPv4:
                value = L"192.168.100.100";
                break;
            case TextInputFormat::IPv6:
                value = L"2001:0db8:0000:0000:0000:0000:0000:0001";
                break;
            case TextInputFormat::Guid:
                value = L"f81d4fae-7dec-11d0-a765-00a0c91e6bf6";
                break;
            case TextInputFormat::MAC:
                value = L"00:1A:2B:3C:4D:5E";
                break;
            case TextInputFormat::SerialNumber:
                value = L"ABCDE-12345-FGHIJ-67890";
                break;
            case TextInputFormat::Date:
                value = L"2026-01-23";
                break;
            case TextInputFormat::Time:
                value = L"12:30:45";
                break;
            case TextInputFormat::DateTime:
                value = L"2026-01-23T12:30:45";
                break;
            case TextInputFormat::Tel:
                value = L"010-12345678";
                break;
            default:
                break;
        }
        LKT::String display;
        if (value && BuildExample(LKT::String(value), display))
            return display;

        // An explicit business mask can differ from the preset. Generate a sample
        // per token without truncating a mismatched preset or replacing literals.
        unsigned int digit = 0, letter = 0, hex = 0;
        display.Reserve(Length());
        for (LKT::usize i = 0; i < Length(); ++i)
        {
            wchar_t c = m_literals[i];
            if (IsSlot(i))
            {
                switch (m_types[i])
                {
                    case L'0':
                        c = L"1234567890"[digit++ % 10];
                        break;
                    case L'H':
                        c = L"0123456789ABCDEF"[hex++ % 16];
                        break;
                    default:
                        c = static_cast<wchar_t>(L'A' + letter++ % 26);
                        break;
                }
                c = MapCase(c);
            }
            display.Append(c);
        }
        return display;
    }

    LKT::String MaskedInput::DisplayExample(const LKT::String& example, bool password) const
    {
        LKT::String result;
        result.Reserve(Length());
        LKT::usize groupEnd = 0, lastFilledEnd = 0;
        for (LKT::usize i = 0; i < Length(); ++i)
        {
            if (!IsSlot(i))
            {
                result.Append(m_literals[i]);
                continue;
            }
            if (m_profile != InputMaskProfile::Fixed && i >= groupEnd)
            {
                groupEnd = GroupEnd(i);
                lastFilledEnd = i;
                for (LKT::usize j = i; j < groupEnd; ++j)
                    if (IsFilled(j))
                        lastFilledEnd = j + 1;
                // i means an entirely empty group; keep its whole example visible.
                if (lastFilledEnd == i)
                    lastFilledEnd = groupEnd;
            }
            if (IsFilled(i))
                result.Append(password ? L'\x2022' : m_values[i]);
            else if (m_profile != InputMaskProfile::Fixed && i >= lastFilledEnd)
                result.Append(L' ');
            else
                result.Append(example.Length() == Length() ? example[i] : L' ');
        }
        return result;
    }

    LKT::String MaskedInput::Value() const
    {
        // Editable Text excludes prompts. Consumers must check completeness and
        // final validation before treating this possibly partial value as data.
        LKT::usize last = 0;
        for (LKT::usize i = 0; i < Length(); ++i)
            if (IsFilled(i))
                last = i + 1;
        LKT::String result;
        result.Reserve(last);
        for (LKT::usize i = 0; i < last; ++i)
        {
            if (!IsSlot(i))
                result.Append(m_literals[i]);
            else if (IsFilled(i))
                result.Append(m_values[i]);
        }
        // Retain a trailing literal in a fully completed fixed mask.
        if (IsComplete())
            for (LKT::usize i = last; i < Length(); ++i)
                if (!IsSlot(i))
                    result.Append(m_literals[i]);
        return result;
    }

    LKT::String MaskedInput::RawValue() const
    {
        LKT::String result;
        for (LKT::usize i = 0; i < Length(); ++i)
            if (IsFilled(i))
                result.Append(m_values[i]);
        return result;
    }

    bool MaskedInput::Erase(LKT::usize start, LKT::usize length)
    {
        if (start >= Length())
            return false;
        if (length > Length() - start)
            length = Length() - start;
        bool changed = false;
        for (LKT::usize i = start; i < start + length; ++i)
            if (IsFilled(i))
            {
                m_values[i] = 0;
                changed = true;
            }
        return changed;
    }

    bool MaskedInput::Write(LKT::usize start, const LKT::String& text, LKT::usize& caret, wchar_t prompt, bool typed)
    {
        LKT::usize p = start < Length() ? start : Length();
        // An explicitly typed separator after an automatic group advance is a
        // navigation keystroke, not a request to skip the still-empty next group.
        if (typed && text.Length() == 1 && p > 0 && p < Length() && !IsSlot(p - 1) && m_literals[p - 1] == text[0])
        {
            caret = NextSlot(p);
            return true;
        }
        for (LKT::usize k = 0; k < text.Length(); ++k)
        {
            const wchar_t c = text[k];
            bool matchedLiteral = false;
            while (p < Length() && !IsSlot(p))
            {
                if (m_literals[p++] == c)
                {
                    matchedLiteral = true;
                    break;
                }
            }
            if (matchedLiteral)
                continue;
            if (p >= Length())
                return false;
            if (m_profile != InputMaskProfile::Fixed && c == (m_profile == InputMaskProfile::IPv4 ? L'.' : L':'))
            {
                if (!CheckGroup(p, true))
                    return false;
                const LKT::usize end = GroupEnd(p);
                if (end == Length())
                    return false;
                p = NextSlot(end);
                continue;
            }
            if (!typed && c == prompt)
                m_values[p] = 0;
            else
            {
                if (c == prompt || !Accepts(p, c))
                    return false;
                m_values[p] = MapCase(c);
                if (!CheckGroup(p, false))
                    return false;
            }
            ++p;
        }
        caret = NextSlot(p);
        return true;
    }

    bool MaskedInput::Assign(const LKT::String& text, wchar_t prompt)
    {
        if (!IsConfigured())
            return false;
        MaskedInput next = *this;
        next.Clear();
        if (text.IsEmpty())
        {
            *this = next;
            return true;
        }
        // Exact snapshots preserve holes and do not reinterpret their positions.
        bool snapshot = text.Length() == Length();
        if (snapshot)
        {
            for (LKT::usize i = 0; i < Length(); ++i)
            {
                if (!IsSlot(i))
                {
                    if (text[i] != m_literals[i])
                    {
                        snapshot = false;
                        break;
                    }
                }
                else if (text[i] != prompt && !Accepts(i, text[i]))
                {
                    snapshot = false;
                    break;
                }
            }
            if (snapshot)
            {
                for (LKT::usize i = 0; i < Length(); ++i)
                    if (IsSlot(i) && text[i] != prompt)
                        next.m_values[i] = next.MapCase(text[i]);
                for (LKT::usize p = NextSlot(0); p < Length(); p = NextGroup(p))
                    if (!next.CheckGroup(p, false))
                        return false;
                *this = next;
                return true;
            }
        }
        LKT::String input = text;
        if (m_profile == InputMaskProfile::IPv6)
        {
            LKT::String expanded;
            if (InputFormatValidator::ExpandIPv6(text, expanded))
                input = expanded;
            else if (wcsstr(text.CStr(), L"::"))
                return false;
        }
        else if (m_pattern == L"HHHHHHHH-HHHH-HHHH-HHHH-HHHHHHHHHHHH")
        {
            InputFormatOptions o;
            LKT::String normalized;
            if (InputFormatValidator::Normalize(text, TextInputFormat::Guid, o, normalized))
                input = normalized;
        }
        else if (m_pattern == L"HH:HH:HH:HH:HH:HH")
        {
            InputFormatOptions o;
            LKT::String normalized;
            if (InputFormatValidator::Normalize(text, TextInputFormat::MAC, o, normalized))
                input = normalized;
        }
        LKT::usize caret = 0;
        if (!next.Write(0, input, caret, prompt, false))
            return false;
        *this = next;
        return true;
    }

    bool MaskedInput::Replace(
        LKT::usize start, LKT::usize length, const LKT::String& text, LKT::usize& caret, wchar_t prompt, bool typed)
    {
        if (!IsConfigured() || start > Length())
            return false;
        MaskedInput next = *this;
        next.Erase(start, length);
        LKT::usize position = start;
        if (!typed && (start == 0 || start == NextSlot(0)) && (length >= Length() || next.FilledCount() == 0))
        {
            if (!next.Assign(text, prompt))
                return false;
            position = next.IsComplete() ? next.Length() : next.FirstEmptySlot();
        }
        else if (!next.Write(start, text, position, prompt, typed))
            return false;
        *this = next;
        caret = position;
        return true;
    }
}
