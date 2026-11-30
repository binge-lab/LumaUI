#include <LumaUI/Core/InputFormatValidator.h>
#include <wchar.h>

namespace
{
    using LKT::String;
    using LKT::usize;
    using LUI::TextInputFormat;

    bool Digit(wchar_t c)
    {
        return c >= L'0' && c <= L'9';
    }

    bool Alpha(wchar_t c)
    {
        return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z');
    }

    bool Alnum(wchar_t c)
    {
        return Alpha(c) || Digit(c);
    }

    bool Hex(wchar_t c)
    {
        return Digit(c) || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F');
    }

    bool Space(wchar_t c)
    {
        return c == L' ' || c == L'\t' || c == L'\r' || c == L'\n';
    }

    wchar_t Lower(wchar_t c)
    {
        return c >= L'A' && c <= L'Z' ? c + (L'a' - L'A') : c;
    }

    wchar_t Upper(wchar_t c)
    {
        return c >= L'a' && c <= L'z' ? c - (L'a' - L'A') : c;
    }

    bool OneOf(wchar_t c, const wchar_t* values)
    {
        return c != 0 && wcschr(values, c) != nullptr;
    }

    int HexValue(wchar_t c)
    {
        return Digit(c) ? c - L'0' : Lower(c) - L'a' + 10;
    }

    bool EqualsI(const String& a, const wchar_t* b)
    {
        const usize n = static_cast<usize>(wcslen(b));
        if (a.Length() != n)
            return false;
        for (usize i = 0; i < n; ++i)
            if (Lower(a[i]) != Lower(b[i]))
                return false;
        return true;
    }

    String Trim(const String& s)
    {
        usize a = 0, b = s.Length();
        while (a < b && Space(s[a]))
            ++a;
        while (b > a && Space(s[b - 1]))
            --b;
        return s.SubString(a, b - a);
    }

    bool UInt(const String& s, unsigned int maximum, unsigned int& out, bool leadingZero = true)
    {
        if (s.IsEmpty() || (!leadingZero && s.Length() > 1 && s[0] == L'0'))
            return false;
        unsigned int n = 0;
        for (usize i = 0; i < s.Length(); ++i)
        {
            if (!Digit(s[i]))
                return false;
            const unsigned int d = static_cast<unsigned int>(s[i] - L'0');
            if (d > maximum || n > (maximum - d) / 10u)
                return false;
            n = n * 10u + d;
        }
        out = n;
        return true;
    }

    usize Find(const String& s, wchar_t c, usize start = 0)
    {
        for (usize i = start; i < s.Length(); ++i)
            if (s[i] == c)
                return i;
        return s.Length();
    }

    bool IPv4(const String& s, unsigned char* bytes = nullptr)
    {
        usize start = 0;
        for (int i = 0; i < 4; ++i)
        {
            const usize end = Find(s, L'.', start);
            unsigned int n = 0;
            if (!UInt(s.SubString(start, end - start), 255, n, false))
                return false;
            if (bytes)
                bytes[i] = static_cast<unsigned char>(n);
            if (i < 3 && end == s.Length())
                return false;
            if (i == 3 && end != s.Length())
                return false;
            start = end + 1;
        }
        return true;
    }

    bool IPv6(const String& value, bool allowZone, unsigned short* words = nullptr)
    {
        String s = value;
        const usize zone = Find(s, L'%');
        if (zone < s.Length())
        {
            if (!allowZone || zone == 0 || zone + 1 == s.Length())
                return false;
            for (usize i = zone + 1; i < s.Length(); ++i)
                if (!Alnum(s[i]) && !OneOf(s[i], L"_.-"))
                    return false;
            s = s.SubString(0, zone);
        }
        if (s.IsEmpty())
            return false;
        unsigned short data[8]{};
        int count = 0, compression = -1;
        usize p = 0;
        if (s[0] == L':')
        {
            if (s.Length() < 2 || s[1] != L':')
                return false;
            compression = 0;
            p = 2;
        }
        while (p < s.Length())
        {
            if (count >= 8)
                return false;
            const usize end = Find(s, L':', p);
            const String part = s.SubString(p, end - p);
            if (part.IsEmpty())
                return false;
            if (Find(part, L'.') < part.Length())
            {
                unsigned char b[4]{};
                if (end != s.Length() || count > 6 || !IPv4(part, b))
                    return false;
                data[count++] = static_cast<unsigned short>((b[0] << 8) | b[1]);
                data[count++] = static_cast<unsigned short>((b[2] << 8) | b[3]);
                p = end;
                break;
            }
            if (part.Length() > 4)
                return false;
            unsigned int n = 0;
            for (usize j = 0; j < part.Length(); ++j)
            {
                if (!Hex(part[j]))
                    return false;
                n = n * 16 + HexValue(part[j]);
            }
            data[count++] = static_cast<unsigned short>(n);
            p = end;
            if (p == s.Length())
                break;
            ++p;
            if (p == s.Length())
                return false;
            if (s[p] == L':')
            {
                if (compression >= 0)
                    return false;
                compression = count;
                ++p;
            }
        }
        if (compression >= 0)
        {
            if (count >= 8)
                return false;
            const int zeros = 8 - count;
            for (int i = count - 1; i >= compression; --i)
                data[i + zeros] = data[i];
            for (int i = 0; i < zeros; ++i)
                data[compression + i] = 0;
        }
        else if (count != 8)
            return false;
        if (words)
            for (int i = 0; i < 8; ++i)
                words[i] = data[i];
        return true;
    }

    bool Cidr(const String& s, int family, bool allowZone)
    {
        const usize slash = Find(s, L'/');
        if (slash == s.Length())
            return false;
        const String addr = s.SubString(0, slash);
        unsigned int prefix = 0;
        const bool v4 = family != 6 && IPv4(addr);
        const bool v6 = family != 4 && IPv6(addr, allowZone);
        return (v4 || v6) && UInt(s.SubString(slash + 1), v4 ? 32 : 128, prefix);
    }

    bool IPPort(const String& s, bool allowZone)
    {
        usize sep = 0;
        if (s.IsEmpty())
            return false;
        if (s[0] == L'[')
        {
            const usize end = Find(s, L']');
            if (end + 1 >= s.Length() || s[end + 1] != L':' || !IPv6(s.SubString(1, end - 1), allowZone))
                return false;
            sep = end + 1;
        }
        else
        {
            sep = Find(s, L':');
            if (sep == s.Length() || !IPv4(s.SubString(0, sep)))
                return false;
        }
        unsigned int port = 0;
        return UInt(s.SubString(sep + 1), 65535, port);
    }

    bool Domain(const String& s, bool singleLabel, bool trailingDot)
    {
        usize size = s.Length();
        if (trailingDot && size && s[size - 1] == L'.')
            --size;
        if (size == 0 || size > 253 || !Alnum(s[size - 1]))
            return false;
        int labels = 0;
        usize p = 0;
        while (p < size)
        {
            usize end = Find(s, L'.', p);
            if (end > size)
                end = size;
            if (end == p || end - p > 63 || !Alnum(s[p]) || !Alnum(s[end - 1]))
                return false;
            for (usize i = p; i < end; ++i)
                if (!Alnum(s[i]) && s[i] != L'-')
                    return false;
            ++labels;
            p = end + 1;
        }
        return singleLabel || labels >= 2;
    }

    bool Email(const String& s)
    {
        const usize at = Find(s, L'@');
        if (at == 0 || at == s.Length() || at > 64 || s.Length() > 254)
            return false;
        // Deliberately practical dot-atom mailbox, not quoted/SMTPUTF8 syntax.
        if (s[0] == L'.' || s[at - 1] == L'.')
            return false;
        for (usize i = 0; i < at; ++i)
        {
            if (!Alnum(s[i]) && !OneOf(s[i], L".!#$%&'*+/=?^_`{|}~-"))
                return false;
            if (s[i] == L'.' && i > 0 && s[i - 1] == L'.')
                return false;
        }
        return Domain(s.SubString(at + 1), true, false);
    }

    bool Telephone(const String& s, bool e164)
    {
        if (e164)
        {
            if (s.Length() < 3 || s.Length() > 16 || s[0] != L'+' || s[1] < L'1' || s[1] > L'9')
                return false;
            for (usize i = 2; i < s.Length(); ++i)
                if (!Digit(s[i]))
                    return false;
            return true;
        }
        // Presentation syntax only; no country allocation or reachability lookup.
        int digits = 0, extDigits = 0, depth = 0, groupDigits = 0;
        bool extension = false;
        for (usize i = 0; i < s.Length(); ++i)
        {
            const wchar_t c = s[i];
            if (Digit(c))
            {
                if (extension)
                    ++extDigits;
                else
                {
                    ++digits;
                    if (depth)
                        ++groupDigits;
                }
                continue;
            }
            if (extension)
            {
                if (c != L' ')
                    return false;
                continue;
            }
            if (c == L'+' && i == 0)
                continue;
            if (c == L' ' || c == L'-' || c == L'.')
                continue;
            if (c == L'(')
            {
                if (depth)
                    return false;
                depth = 1;
                groupDigits = 0;
                continue;
            }
            if (c == L')')
            {
                if (!depth || !groupDigits)
                    return false;
                depth = 0;
                continue;
            }
            if ((c == L'x' || c == L'X' || c == L'#') && digits >= 3 && !depth)
            {
                extension = true;
                continue;
            }
            return false;
        }
        return !depth && digits >= 3 && digits <= 15 && (!extension || (extDigits >= 1 && extDigits <= 10));
    }

    bool Guid(const String& value)
    {
        String s = value;
        if (s.Length() == 38 && s[0] == L'{' && s[37] == L'}')
            s = s.SubString(1, 36);
        if (s.Length() == 32)
        {
            for (usize i = 0; i < 32; ++i)
                if (!Hex(s[i]))
                    return false;
            return true;
        }
        if (s.Length() != 36)
            return false;
        for (usize i = 0; i < 36; ++i)
            if (i == 8 || i == 13 || i == 18 || i == 23)
            {
                if (s[i] != L'-')
                    return false;
            }
            else if (!Hex(s[i]))
                return false;
        return true;
    }

    bool Mac(const String& s)
    {
        if (s.Length() == 12)
        {
            for (usize i = 0; i < 12; ++i)
                if (!Hex(s[i]))
                    return false;
            return true;
        }
        const int stride = s.Length() == 17 ? 3 : (s.Length() == 14 ? 5 : 0);
        if (!stride)
            return false;
        const wchar_t sep = s[stride - 1];
        if (stride == 3 && sep != L':' && sep != L'-')
            return false;
        if (stride == 5 && sep != L'.')
            return false;
        for (usize i = 0; i < s.Length(); ++i)
            if ((i + 1) % stride == 0)
            {
                if (s[i] != sep)
                    return false;
            }
            else if (!Hex(s[i]))
                return false;
        return true;
    }

    bool Slot(wchar_t c)
    {
        return OneOf(c, L"0AXH*");
    }

    bool SlotAccepts(wchar_t slot, wchar_t c)
    {
        switch (slot)
        {
            case L'0':
                return Digit(c);
            case L'A':
                return Alpha(c);
            case L'X':
                return Alnum(c);
            case L'H':
                return Hex(c);
            case L'*':
                return c >= 33 && c <= 126;
            default:
                return false;
        }
    }

    bool Mask(const String& text, const String& mask, bool fillLiterals, String* formatted = nullptr)
    {
        if (!LUI::InputFormatValidator::IsMaskValid(mask))
            return false;
        String next;
        usize p = 0;
        for (usize i = 0; i < mask.Length(); ++i)
        {
            wchar_t c = mask[i];
            bool literal = false;
            if (c == L'\\')
            {
                c = mask[++i];
                literal = true;
            }
            if (!literal && Slot(c))
            {
                if (p >= text.Length() || !SlotAccepts(c, text[p]))
                    return false;
                next.Append(text[p++]);
            }
            else
            {
                if (p < text.Length() && text[p] == c)
                    ++p;
                else if (!fillLiterals)
                    return false;
                next.Append(c);
            }
        }
        if (p != text.Length())
            return false;
        if (formatted)
            *formatted = next;
        return true;
    }

    bool Serial(const String& s)
    {
        if (s.IsEmpty() || !Alnum(s[0]) || !Alnum(s.Back()))
            return false;
        bool lastSeparator = false;
        for (usize i = 0; i < s.Length(); ++i)
        {
            if (Alnum(s[i]))
            {
                lastSeparator = false;
                continue;
            }
            if (!OneOf(s[i], L"-_") || lastSeparator)
                return false;
            lastSeparator = true;
        }
        return true;
    }

    bool Numeric(const String& s, bool sign, bool decimal)
    {
        usize p = 0;
        bool digit = false, dot = false;
        if (sign && p < s.Length() && OneOf(s[p], L"+-"))
            ++p;
        for (; p < s.Length(); ++p)
        {
            if (Digit(s[p]))
            {
                digit = true;
                continue;
            }
            if (decimal && !dot && s[p] == L'.')
            {
                dot = true;
                continue;
            }
            return false;
        }
        return digit;
    }

    bool Date(const String& s)
    {
        if (s.Length() != 10 || s[4] != L'-' || s[7] != L'-')
            return false;
        unsigned int y, m, d;
        if (!UInt(s.SubString(0, 4), 9999, y) || !y || !UInt(s.SubString(5, 2), 12, m) || !m ||
            !UInt(s.SubString(8, 2), 31, d) || !d)
            return false;
        const unsigned int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        const bool leap = y % 4 == 0 && (y % 100 != 0 || y % 400 == 0);
        return d <= days[m - 1] + ((m == 2 && leap) ? 1u : 0u);
    }

    bool Time(const String& s, bool requireSeconds = false)
    {
        if (s.Length() < 5 || s[2] != L':')
            return false;
        unsigned int h, m, sec;
        if (!UInt(s.SubString(0, 2), 23, h) || !UInt(s.SubString(3, 2), 59, m))
            return false;
        if (s.Length() == 5)
            return !requireSeconds;
        if (s.Length() < 8 || s[5] != L':' || !UInt(s.SubString(6, 2), 59, sec))
            return false;
        if (s.Length() == 8)
            return true;
        if (s[8] != L'.' || s.Length() == 9)
            return false;
        for (usize i = 9; i < s.Length(); ++i)
            if (!Digit(s[i]))
                return false;
        return true;
    }

    bool DateTime(const String& s)
    {
        if (s.Length() < 16 || !Date(s.SubString(0, 10)) || !OneOf(s[10], L"Tt "))
            return false;
        String t = s.SubString(11);
        if (OneOf(t.Back(), L"Zz"))
            return Time(t.SubString(0, t.Length() - 1), true);
        usize pos = Find(t, L'+');
        if (pos == t.Length())
            pos = Find(t, L'-');
        if (pos < t.Length())
        {
            if (t.Length() - pos != 6 || t[pos + 3] != L':')
                return false;
            unsigned int h, m;
            return UInt(t.SubString(pos + 1, 2), 23, h) && UInt(t.SubString(pos + 4, 2), 59, m) &&
                   Time(t.SubString(0, pos), true);
        }
        return Time(t);
    }

    bool SemVer(const String& s)
    {
        usize p = 0;
        for (int k = 0; k < 3; ++k)
        {
            usize a = p;
            while (p < s.Length() && Digit(s[p]))
                ++p;
            if (p == a || (p - a > 1 && s[a] == L'0'))
                return false;
            if (k < 2)
            {
                if (p == s.Length() || s[p++] != L'.')
                    return false;
            }
        }
        if (p == s.Length())
            return true;
        for (int stage = 0; stage < 2; ++stage)
        {
            const wchar_t expected = stage == 0 ? L'-' : L'+';
            if (p == s.Length())
                return true;
            if (s[p] != expected)
            {
                if (stage == 0)
                    continue;
                return false;
            }
            ++p;
            for (;;)
            {
                usize a = p;
                bool numeric = true;
                while (p < s.Length() && (Alnum(s[p]) || s[p] == L'-'))
                {
                    if (!Digit(s[p]))
                        numeric = false;
                    ++p;
                }
                if (a == p || (stage == 0 && numeric && p - a > 1 && s[a] == L'0'))
                    return false;
                if (p == s.Length() || s[p] != L'.')
                    break;
                ++p;
            }
        }
        return p == s.Length();
    }

    int Base64Value(wchar_t c, bool url)
    {
        if (c >= L'A' && c <= L'Z')
            return c - L'A';
        if (c >= L'a' && c <= L'z')
            return c - L'a' + 26;
        if (Digit(c))
            return c - L'0' + 52;
        if (c == (url ? L'-' : L'+'))
            return 62;
        if (c == (url ? L'_' : L'/'))
            return 63;
        return -1;
    }

    bool Base64(const String& s, bool url)
    {
        usize end = s.Length();
        while (end > 0 && s[end - 1] == L'=')
            --end;
        const usize pad = s.Length() - end;
        if (pad > 2 || (pad && s.Length() % 4 != 0) || (!url && s.Length() % 4 != 0) || end % 4 == 1)
            return false;
        for (usize i = 0; i < end; ++i)
            if (Base64Value(s[i], url) < 0)
                return false;
        if (pad && ((pad == 1 && end % 4 != 3) || (pad == 2 && end % 4 != 2)))
            return false;
        if (end % 4 == 2 && (Base64Value(s[end - 1], url) & 15))
            return false;
        if (end % 4 == 3 && (Base64Value(s[end - 1], url) & 3))
            return false;
        return end > 0;
    }

    bool Url(const String& s)
    {
        const usize colon = Find(s, L':');
        if (colon == 0 || colon + 3 > s.Length() || s[colon + 1] != L'/' || s[colon + 2] != L'/')
            return false;
        const String scheme = s.SubString(0, colon);
        if (!EqualsI(scheme, L"http") && !EqualsI(scheme, L"https") && !EqualsI(scheme, L"ftp") &&
            !EqualsI(scheme, L"ws") && !EqualsI(scheme, L"wss"))
            return false;
        usize end = colon + 3;
        while (end < s.Length() && !OneOf(s[end], L"/?#"))
            ++end;
        String host = s.SubString(colon + 3, end - colon - 3);
        if (host.IsEmpty() || Find(host, L'@') < host.Length())
            return false;
        if (host[0] == L'[')
        {
            usize bracket = Find(host, L']');
            if (bracket == host.Length() || !IPv6(host.SubString(1, bracket - 1), false))
                return false;
            if (bracket + 1 < host.Length())
            {
                unsigned int port = 0;
                if (host[bracket + 1] != L':' || !UInt(host.SubString(bracket + 2), 65535, port))
                    return false;
            }
        }
        else
        {
            usize portAt = Find(host, L':');
            if (portAt < host.Length())
            {
                unsigned int port = 0;
                if (!UInt(host.SubString(portAt + 1), 65535, port))
                    return false;
                host = host.SubString(0, portAt);
            }
            bool onlyNumeric = true;
            for (usize i = 0; i < host.Length(); ++i)
                if (!Digit(host[i]) && host[i] != L'.')
                    onlyNumeric = false;
            if (onlyNumeric ? !IPv4(host) : !Domain(host, true, true))
                return false;
        }
        bool fragment = false;
        for (usize i = end; i < s.Length(); ++i)
        {
            const wchar_t c = s[i];
            if (c == L'#')
            {
                if (fragment)
                    return false;
                fragment = true;
                continue;
            }
            if (c == L'%')
            {
                if (i + 2 >= s.Length() || !Hex(s[i + 1]) || !Hex(s[i + 2]))
                    return false;
                i += 2;
                continue;
            }
            if (!Alnum(c) && !OneOf(c, L"-._~!$&'()*+,;=:@/?"))
                return false;
        }
        return true;
    }

    bool Complete(const String& s, TextInputFormat f, const LUI::InputFormatOptions& o)
    {
        switch (f)
        {
            case TextInputFormat::None:
            case TextInputFormat::Custom:
                return true;
            case TextInputFormat::IPv4:
                return IPv4(s);
            case TextInputFormat::IPv6:
                return IPv6(s, o.allowIPv6ZoneId);
            case TextInputFormat::IPAddress:
                return IPv4(s) || IPv6(s, o.allowIPv6ZoneId);
            case TextInputFormat::IPv4CIDR:
                return Cidr(s, 4, false);
            case TextInputFormat::IPv6CIDR:
                return Cidr(s, 6, false);
            case TextInputFormat::CIDR:
                return Cidr(s, 0, false);
            case TextInputFormat::IPPort:
                return IPPort(s, o.allowIPv6ZoneId);
            case TextInputFormat::Port:
            {
                unsigned int port = 0;
                return UInt(s, 65535, port);
            }
            case TextInputFormat::MAC:
                return Mac(s);
            case TextInputFormat::Email:
                return Email(s);
            case TextInputFormat::Tel:
                return Telephone(s, false);
            case TextInputFormat::E164:
                return Telephone(s, true);
            case TextInputFormat::Guid:
                return Guid(s);
            case TextInputFormat::SerialNumber:
                return o.mask.IsEmpty() ? Serial(s) : Mask(s, o.mask, false);
            case TextInputFormat::Mask:
                return Mask(s, o.mask, false);
            case TextInputFormat::Digits:
            case TextInputFormat::UnsignedInteger:
                return Numeric(s, false, false);
            case TextInputFormat::Integer:
                return Numeric(s, true, false);
            case TextInputFormat::Decimal:
                return Numeric(s, true, true);
            case TextInputFormat::Hex:
            {
                usize p = (s.Length() > 1 && s[0] == L'0' && Lower(s[1]) == L'x') ? 2 : 0;
                if (p == s.Length())
                    return false;
                for (; p < s.Length(); ++p)
                    if (!Hex(s[p]))
                        return false;
                return true;
            }
            case TextInputFormat::OTP:
                return s.Length() == static_cast<usize>(o.exactLength > 0 ? o.exactLength : 6) &&
                       Numeric(s, false, false);
            case TextInputFormat::Date:
                return Date(s);
            case TextInputFormat::Time:
                return Time(s);
            case TextInputFormat::DateTime:
                return DateTime(s);
            case TextInputFormat::Domain:
                return Domain(s, false, true);
            case TextInputFormat::Hostname:
                return Domain(s, true, true);
            case TextInputFormat::Url:
                return Url(s);
            case TextInputFormat::ColorHex:
            {
                if (s.Length() != 7 && s.Length() != 9)
                    return false;
                if (s[0] != L'#')
                    return false;
                for (usize i = 1; i < s.Length(); ++i)
                    if (!Hex(s[i]))
                        return false;
                return true;
            }
            case TextInputFormat::SemVer:
                return SemVer(s);
            case TextInputFormat::Base64:
                return Base64(s, false);
            case TextInputFormat::Base64Url:
                return Base64(s, true);
        }
        return false;
    }

    void AppendNumber(String& s, unsigned int n, unsigned int base = 10)
    {
        wchar_t digits[16]{};
        int count = 0;
        do
        {
            digits[count++] = L"0123456789abcdef"[n % base];
            n /= base;
        } while (n);
        while (count)
            s.Append(digits[--count]);
    }

    String NormalizeIPv6(const String& s, bool allowZone)
    {
        unsigned short words[8]{};
        if (!IPv6(s, allowZone, words))
            return s;
        int best = -1, len = 0;
        for (int i = 0; i < 8;)
        {
            if (words[i])
            {
                ++i;
                continue;
            }
            const int a = i;
            while (i < 8 && !words[i])
                ++i;
            if (i - a > len)
            {
                best = a;
                len = i - a;
            }
        }
        if (len < 2)
            best = -1;
        String out;
        for (int i = 0; i < 8;)
        {
            if (i == best)
            {
                out.Append(L"::");
                i += len;
                continue;
            }
            if (!out.IsEmpty() && out.Back() != L':')
                out.Append(L':');
            AppendNumber(out, words[i++], 16);
        }
        const usize zone = Find(s, L'%');
        if (zone < s.Length())
            out.Append(s.SubString(zone));
        return out;
    }
}

namespace LUI
{
    const wchar_t* InputFormatValidator::FormatName(TextInputFormat f) noexcept
    {
        switch (f)
        {
#define LUI_FORMAT_NAME(name)                                                                                          \
    case TextInputFormat::name:                                                                                        \
        return L## #name;
            LUI_FORMAT_NAME(None)
            LUI_FORMAT_NAME(IPv4)
            LUI_FORMAT_NAME(IPv6)
            LUI_FORMAT_NAME(IPAddress)
            LUI_FORMAT_NAME(IPv4CIDR)
            LUI_FORMAT_NAME(IPv6CIDR)
            LUI_FORMAT_NAME(CIDR)
            LUI_FORMAT_NAME(IPPort)
            LUI_FORMAT_NAME(Port)
            LUI_FORMAT_NAME(MAC)
            LUI_FORMAT_NAME(Email)
            LUI_FORMAT_NAME(Tel)
            LUI_FORMAT_NAME(E164)
            LUI_FORMAT_NAME(Guid)
            LUI_FORMAT_NAME(SerialNumber)
            LUI_FORMAT_NAME(Digits)
            LUI_FORMAT_NAME(Integer)
            LUI_FORMAT_NAME(UnsignedInteger)
            LUI_FORMAT_NAME(Decimal)
            LUI_FORMAT_NAME(Hex)
            LUI_FORMAT_NAME(OTP)
            LUI_FORMAT_NAME(Date)
            LUI_FORMAT_NAME(Time)
            LUI_FORMAT_NAME(DateTime)
            LUI_FORMAT_NAME(Domain)
            LUI_FORMAT_NAME(Hostname)
            LUI_FORMAT_NAME(Url)
            LUI_FORMAT_NAME(ColorHex)
            LUI_FORMAT_NAME(SemVer)
            LUI_FORMAT_NAME(Base64)
            LUI_FORMAT_NAME(Base64Url)
            LUI_FORMAT_NAME(Mask)
            LUI_FORMAT_NAME(Custom)
#undef LUI_FORMAT_NAME
        }
        return L"None";
    }

    bool InputFormatValidator::TryParseFormat(const LKT::String& name, TextInputFormat& format) noexcept
    {
        for (int i = 0; i <= static_cast<int>(TextInputFormat::Custom); ++i)
            if (EqualsI(name, FormatName(static_cast<TextInputFormat>(i))))
            {
                format = static_cast<TextInputFormat>(i);
                return true;
            }
        if (EqualsI(name, L"UUID"))
        {
            format = TextInputFormat::Guid;
            return true;
        }
        if (EqualsI(name, L"Serial"))
        {
            format = TextInputFormat::SerialNumber;
            return true;
        }
        if (EqualsI(name, L"Phone"))
        {
            format = TextInputFormat::Tel;
            return true;
        }
        if (EqualsI(name, L"IP"))
        {
            format = TextInputFormat::IPAddress;
            return true;
        }
        if (EqualsI(name, L"Text"))
        {
            format = TextInputFormat::None;
            return true;
        }
        return false;
    }

    const wchar_t* InputFormatValidator::StateName(InputValidationState s) noexcept
    {
        switch (s)
        {
            case InputValidationState::Empty:
                return L"Empty";
            case InputValidationState::Incomplete:
                return L"Incomplete";
            case InputValidationState::Valid:
                return L"Valid";
            case InputValidationState::Invalid:
                return L"Invalid";
            default:
                return L"Unchecked";
        }
    }

    bool InputFormatValidator::ExpandIPv6(const LKT::String& text, LKT::String& output)
    {
        unsigned short words[8]{};
        if (!IPv6(text, false, words))
            return false;
        const wchar_t* digits = L"0123456789abcdef";
        LKT::String result;
        for (int i = 0; i < 8; ++i)
        {
            if (i)
                result.Append(L':');
            for (int shift = 12; shift >= 0; shift -= 4)
                result.Append(digits[(words[i] >> shift) & 15]);
        }
        output = result;
        return true;
    }

    bool InputFormatValidator::IsMaskValid(const LKT::String& mask) noexcept
    {
        if (mask.IsEmpty() || mask.Length() > 1024)
            return false;
        bool slot = false;
        for (usize i = 0; i < mask.Length(); ++i)
        {
            if (mask[i] < 32 || mask[i] > 126)
                return false;
            if (mask[i] == L'\\')
            {
                if (++i >= mask.Length() || mask[i] < 32 || mask[i] > 126)
                    return false;
            }
            else if (Slot(mask[i]))
                slot = true;
        }
        return slot;
    }

    bool InputFormatValidator::AllowsInput(const LKT::String& value, TextInputFormat f, const InputFormatOptions& o)
    {
        if (f == TextInputFormat::None || f == TextInputFormat::Custom)
            return true;
        const String s = o.trim ? Trim(value) : value;
        for (usize i = 0; i < s.Length(); ++i)
        {
            const wchar_t c = s[i];
            bool ok = false;
            switch (f)
            {
                case TextInputFormat::IPv4:
                    ok = Digit(c) || c == L'.';
                    break;
                case TextInputFormat::IPv4CIDR:
                    ok = Digit(c) || OneOf(c, L"./");
                    break;
                case TextInputFormat::IPv6:
                case TextInputFormat::IPAddress:
                case TextInputFormat::IPPort:
                    ok = Hex(c) || OneOf(c, L":.") || (f == TextInputFormat::IPPort && OneOf(c, L"[]")) ||
                         (o.allowIPv6ZoneId && (c == L'%' || (Find(s, L'%') < i && (Alnum(c) || OneOf(c, L"_-")))));
                    break;
                case TextInputFormat::IPv6CIDR:
                case TextInputFormat::CIDR:
                    ok = Hex(c) || OneOf(c, L":./");
                    break;
                case TextInputFormat::MAC:
                    ok = Hex(c) || OneOf(c, L":-.");
                    break;
                case TextInputFormat::Guid:
                    ok = Hex(c) || OneOf(c, L"{}-");
                    break;
                case TextInputFormat::Email:
                    ok = Alnum(c) || OneOf(c, L".!#$%&'*+/=?^_`{|}~@-");
                    break;
                case TextInputFormat::Tel:
                    ok = Digit(c) || OneOf(c, L"+(). -xX#");
                    break;
                case TextInputFormat::E164:
                    ok = Digit(c) || c == L'+';
                    break;
                case TextInputFormat::SerialNumber:
                case TextInputFormat::Mask:
                    if (f == TextInputFormat::SerialNumber && o.mask.IsEmpty())
                    {
                        ok = Alnum(c) || OneOf(c, L"-_");
                        break;
                    }
                    for (usize j = 0; j < o.mask.Length() && !ok; ++j)
                        if (o.mask[j] == L'\\')
                        {
                            if (++j < o.mask.Length())
                                ok = c == o.mask[j];
                        }
                        else
                            ok = Slot(o.mask[j]) ? SlotAccepts(o.mask[j], c) : c == o.mask[j];
                    break;
                case TextInputFormat::Port:
                case TextInputFormat::Digits:
                case TextInputFormat::UnsignedInteger:
                case TextInputFormat::OTP:
                    ok = Digit(c);
                    break;
                case TextInputFormat::Integer:
                    ok = Digit(c) || OneOf(c, L"+-");
                    break;
                case TextInputFormat::Decimal:
                    ok = Digit(c) || OneOf(c, L"+.-");
                    break;
                case TextInputFormat::Hex:
                    ok = Hex(c) || OneOf(c, L"xX");
                    break;
                case TextInputFormat::Date:
                    ok = Digit(c) || c == L'-';
                    break;
                case TextInputFormat::Time:
                    ok = Digit(c) || OneOf(c, L":.");
                    break;
                case TextInputFormat::DateTime:
                    ok = Digit(c) || OneOf(c, L"TtZz :.+-");
                    break;
                case TextInputFormat::Domain:
                case TextInputFormat::Hostname:
                    ok = Alnum(c) || OneOf(c, L".-");
                    break;
                case TextInputFormat::Url:
                    ok = Alnum(c) || OneOf(c, L":/?#[]@!$&'()*+,;=%-._~");
                    break;
                case TextInputFormat::ColorHex:
                    ok = Hex(c) || c == L'#';
                    break;
                case TextInputFormat::SemVer:
                    ok = Alnum(c) || OneOf(c, L".+-");
                    break;
                case TextInputFormat::Base64:
                    ok = Alnum(c) || OneOf(c, L"+/=");
                    break;
                case TextInputFormat::Base64Url:
                    ok = Alnum(c) || OneOf(c, L"-_=");
                    break;
                default:
                    break;
            }
            if (!ok)
                return false;
        }
        return true;
    }

    InputValidationResult InputFormatValidator::Validate(const LKT::String& text,
                                                         TextInputFormat f,
                                                         const InputFormatOptions& o,
                                                         bool finalValidation)
    {
        InputValidationResult r;
        const String s = o.trim ? Trim(text) : text;
        if ((f == TextInputFormat::Mask || (f == TextInputFormat::SerialNumber && !o.mask.IsEmpty())) &&
            !IsMaskValid(o.mask))
        {
            r.state = InputValidationState::Invalid;
            r.error = InputValidationError::InvalidMask;
            r.message = L"Invalid or empty input mask.";
            return r;
        }
        if (s.IsEmpty())
        {
            r.state = InputValidationState::Empty;
            r.error = o.required ? InputValidationError::Required : InputValidationError::None;
            if (o.required)
                r.message = L"A value is required.";
            return r;
        }
        r.state = finalValidation ? InputValidationState::Invalid : InputValidationState::Incomplete;
        if (o.maxLength > 0 && s.Length() > static_cast<usize>(o.maxLength))
        {
            r.state = InputValidationState::Invalid;
            r.error = InputValidationError::TooLong;
            r.message = L"The value is too long.";
            return r;
        }
        if (o.minLength > 0 && s.Length() < static_cast<usize>(o.minLength))
        {
            r.error = InputValidationError::TooShort;
            r.message = L"The value is too short.";
            return r;
        }
        if (o.exactLength > 0 && s.Length() != static_cast<usize>(o.exactLength))
        {
            r.error = InputValidationError::LengthMismatch;
            r.message = L"The value does not have the required length.";
            return r;
        }
        if (!AllowsInput(s, f, o))
        {
            r.state = InputValidationState::Invalid;
            r.error = InputValidationError::InvalidCharacter;
            r.message = L"The value contains a character not allowed by this format.";
            return r;
        }
        if (!Complete(s, f, o))
        {
            r.error = InputValidationError::FormatMismatch;
            r.message = L"Expected format: ";
            r.message.Append(FormatName(f));
            return r;
        }
        r.state = InputValidationState::Valid;
        return r;
    }

    bool InputFormatValidator::Normalize(const LKT::String& text,
                                         TextInputFormat f,
                                         const InputFormatOptions& o,
                                         LKT::String& output)
    {
        String s = o.trim ? Trim(text) : text;
        if (s.IsEmpty())
        {
            output = s;
            return true;
        }
        if (f == TextInputFormat::Mask || (f == TextInputFormat::SerialNumber && !o.mask.IsEmpty()))
        {
            String formatted;
            if (!Mask(s, o.mask, true, &formatted))
                return false;
            s = formatted;
        }
        else if (f == TextInputFormat::Guid && Guid(s))
        {
            String raw;
            for (usize i = 0; i < s.Length(); ++i)
                if (Hex(s[i]))
                    raw.Append(Lower(s[i]));
            s.Clear();
            for (usize i = 0; i < raw.Length(); ++i)
            {
                if (i == 8 || i == 12 || i == 16 || i == 20)
                    s.Append(L'-');
                s.Append(raw[i]);
            }
        }
        else if (f == TextInputFormat::MAC && Mac(s))
        {
            String raw;
            for (usize i = 0; i < s.Length(); ++i)
                if (Hex(s[i]))
                    raw.Append(Upper(s[i]));
            s.Clear();
            for (usize i = 0; i < raw.Length(); ++i)
            {
                if (i > 0 && i % 2 == 0)
                    s.Append(L':');
                s.Append(raw[i]);
            }
        }
        else if ((f == TextInputFormat::IPv6 || f == TextInputFormat::IPAddress) && IPv6(s, o.allowIPv6ZoneId))
            s = NormalizeIPv6(s, o.allowIPv6ZoneId);
        else if (f == TextInputFormat::IPv6CIDR || f == TextInputFormat::CIDR)
        {
            const usize pos = Find(s, L'/');
            if (pos < s.Length() && IPv6(s.SubString(0, pos), false))
            {
                String suffix = s.SubString(pos);
                s = NormalizeIPv6(s.SubString(0, pos), false);
                s.Append(suffix);
            }
        }
        else if (f == TextInputFormat::Email)
        {
            const usize at = Find(s, L'@');
            for (usize i = at < s.Length() ? at + 1 : s.Length(); i < s.Length(); ++i)
                s[i] = Lower(s[i]);
        }
        else if (f == TextInputFormat::Domain || f == TextInputFormat::Hostname)
        {
            for (usize i = 0; i < s.Length(); ++i)
                s[i] = Lower(s[i]);
        }
        if (o.characterCase != InputCharacterCase::Preserve)
            for (usize i = 0; i < s.Length(); ++i)
                s[i] = o.characterCase == InputCharacterCase::Upper ? Upper(s[i]) : Lower(s[i]);
        if (!Validate(s, f, o, true).Accepted())
            return false;
        output = s;
        return true;
    }
}
