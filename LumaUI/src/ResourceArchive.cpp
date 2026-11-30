#include <LumaUI/Core/ResourceArchive.h>
#include <LumaKit/IO/File.h>
#include <LumaKit/Core/Types.h>
#include <wchar.h>

namespace
{
    unsigned short Read16(const unsigned char* p) noexcept
    {
        return static_cast<unsigned short>(p[0] | (static_cast<unsigned short>(p[1]) << 8));
    }

    unsigned int Read32(const unsigned char* p) noexcept
    {
        return static_cast<unsigned int>(p[0]) | (static_cast<unsigned int>(p[1]) << 8) |
               (static_cast<unsigned int>(p[2]) << 16) | (static_cast<unsigned int>(p[3]) << 24);
    }

    unsigned int Crc32Byte(unsigned int crc, unsigned char value) noexcept
    {
        crc ^= value;
        for (int i = 0; i < 8; ++i)
            crc = (crc >> 1) ^ ((crc & 1u) ? 0xEDB88320u : 0u);
        return crc;
    }

    unsigned int Crc32Buffer(const unsigned char* data, LKT::usize size) noexcept
    {
        unsigned int crc = 0xFFFFFFFFu;
        for (LKT::usize i = 0; i < size; ++i)
            crc = Crc32Byte(crc, data[i]);
        return crc ^ 0xFFFFFFFFu;
    }

    struct ZipCryptoKeys
    {
        unsigned int key0 = 0x12345678u;
        unsigned int key1 = 0x23456789u;
        unsigned int key2 = 0x34567890u;

        void Update(unsigned char value) noexcept
        {
            key0 = Crc32Byte(key0, value);
            key1 = (key1 + (key0 & 0xFFu)) * 134775813u + 1u;
            key2 = Crc32Byte(key2, static_cast<unsigned char>((key1 >> 24) & 0xFFu));
        }

        unsigned char Magic() const noexcept
        {
            const unsigned int value = key2 | 2u;
            return static_cast<unsigned char>(((value * (value ^ 1u)) >> 8) & 0xFFu);
        }
    };

    bool WideToUtf8(const LKT::String& value, LKT::ByteBuffer& bytes)
    {
        const int chars = static_cast<int>(value.Length());
        if (chars == 0)
        {
            bytes.Clear();
            return true;
        }
        const int required = ::WideCharToMultiByte(CP_UTF8, 0, value.CStr(), chars, nullptr, 0, nullptr, nullptr);
        if (required <= 0)
            return false;
        if (!bytes.Resize(static_cast<LKT::usize>(required)))
            return false;
        return ::WideCharToMultiByte(CP_UTF8,
                                     0,
                                     value.CStr(),
                                     chars,
                                     reinterpret_cast<char*>(bytes.Data()),
                                     required,
                                     nullptr,
                                     nullptr) == required;
    }

    bool ZipNameMatches(const unsigned char* name, unsigned short length, const LKT::String& requested)
    {
        LKT::ByteBuffer utf8;
        if (!WideToUtf8(requested, utf8) || utf8.Count() != length)
            return false;
        for (LKT::usize i = 0; i < utf8.Count(); ++i)
        {
            unsigned char a = name[i];
            unsigned char b = utf8[i];
            if (a == '\\')
                a = '/';
            if (b == '\\')
                b = '/';
            if (a != b)
                return false;
        }
        return true;
    }

    bool Utf8ToWide(const unsigned char* data, LKT::usize size, LKT::String& output)
    {
        if (size == 0)
        {
            output.Clear();
            return true;
        }
        const int required = ::MultiByteToWideChar(
            CP_UTF8, MB_ERR_INVALID_CHARS, reinterpret_cast<const char*>(data), static_cast<int>(size), nullptr, 0);
        if (required <= 0)
            return false;
        output.Resize(static_cast<LKT::usize>(required));
        return ::MultiByteToWideChar(CP_UTF8,
                                     MB_ERR_INVALID_CHARS,
                                     reinterpret_cast<const char*>(data),
                                     static_cast<int>(size),
                                     output.Data(),
                                     required) == required;
    }
}

namespace LUI
{
    void ResourceArchive::Clear() noexcept
    {
        m_zip.Clear();
        m_password.Clear();
    }

    bool ResourceArchive::LoadZipFromFile(const LKT::String& filePath, const LKT::String& password)
    {
        Clear();
        LKT::ByteBuffer bytes;
        if (!LKT::File::ReadAllBytes(filePath, bytes))
            return false;
        return LoadZipFromMemory(bytes.Data(), bytes.Count(), password);
    }

    bool ResourceArchive::LoadZipFromMemory(const void* data, LKT::usize size, const LKT::String& password)
    {
        Clear();
        if (!data || size < 22)
            return false;
        if (!m_zip.Resize(size))
            return false;
        const unsigned char* source = static_cast<const unsigned char*>(data);
        for (LKT::usize i = 0; i < size; ++i)
            m_zip[i] = source[i];
        m_password = password;

        // Validate by finding EOCD. This also rejects arbitrary RCDATA early.
        const unsigned char* bytes = m_zip.Data();
        const LKT::usize minimum = size > 65557 ? size - 65557 : 0;
        for (LKT::usize i = size - 22;; --i)
        {
            if (Read32(bytes + i) == 0x06054B50u)
                return true;
            if (i == minimum)
                break;
        }
        Clear();
        return false;
    }

    bool ResourceArchive::LoadZipFromResource(HMODULE module,
                                              int resourceId,
                                              const LKT::String& password,
                                              const wchar_t* resourceType)
    {
        Clear();
        if (!module)
            module = ::GetModuleHandleW(nullptr);
        if (!module || resourceId <= 0 || !resourceType)
            return false;
        HRSRC resource = ::FindResourceW(module, MAKEINTRESOURCEW(resourceId), resourceType);
        if (!resource)
            return false;
        HGLOBAL loaded = ::LoadResource(module, resource);
        if (!loaded)
            return false;
        const DWORD size = ::SizeofResource(module, resource);
        const void* data = ::LockResource(loaded);
        return data && size > 0 && LoadZipFromMemory(data, static_cast<LKT::usize>(size), password);
    }

    bool ResourceArchive::FindEntry(const LKT::String& path, EntryInfo& entry) const noexcept
    {
        if (m_zip.Count() < 22 || path.IsEmpty())
            return false;
        const unsigned char* bytes = m_zip.Data();
        const LKT::usize size = m_zip.Count();
        const LKT::usize minimum = size > 65557 ? size - 65557 : 0;
        LKT::usize eocd = static_cast<LKT::usize>(-1);
        for (LKT::usize i = size - 22;; --i)
        {
            if (Read32(bytes + i) == 0x06054B50u)
            {
                eocd = i;
                break;
            }
            if (i == minimum)
                break;
        }
        if (eocd == static_cast<LKT::usize>(-1) || eocd + 22 > size)
            return false;

        const unsigned int centralSize = Read32(bytes + eocd + 12);
        const unsigned int centralOffset = Read32(bytes + eocd + 16);
        if (static_cast<unsigned long long>(centralOffset) + centralSize > size)
            return false;

        LKT::usize cursor = centralOffset;
        const LKT::usize end = static_cast<LKT::usize>(centralOffset) + centralSize;
        while (cursor + 46 <= end && cursor + 46 <= size)
        {
            if (Read32(bytes + cursor) != 0x02014B50u)
                return false;
            const unsigned short nameLength = Read16(bytes + cursor + 28);
            const unsigned short extraLength = Read16(bytes + cursor + 30);
            const unsigned short commentLength = Read16(bytes + cursor + 32);
            const LKT::usize next = cursor + 46u + nameLength + extraLength + commentLength;
            if (next > end || next > size)
                return false;

            if (ZipNameMatches(bytes + cursor + 46, nameLength, path))
            {
                entry.flags = Read16(bytes + cursor + 8);
                entry.method = Read16(bytes + cursor + 10);
                entry.crc32 = Read32(bytes + cursor + 16);
                entry.compressedSize = Read32(bytes + cursor + 20);
                entry.uncompressedSize = Read32(bytes + cursor + 24);
                entry.localHeaderOffset = Read32(bytes + cursor + 42);
                return true;
            }
            cursor = next;
        }
        return false;
    }

    bool ResourceArchive::Contains(const LKT::String& path) const noexcept
    {
        EntryInfo entry{};
        return FindEntry(path, entry);
    }

    bool ResourceArchive::ExtractStoredEntry(const EntryInfo& entry, LKT::ByteBuffer& output) const
    {
        output.Clear();
        // STORE only: the accompanying packer intentionally emits method 0 so LumaUI
        // stays self-contained and does not acquire zlib/third-party runtime baggage.
        if (entry.method != 0)
            return false;
        const unsigned char* bytes = m_zip.Data();
        const LKT::usize size = m_zip.Count();
        const LKT::usize local = entry.localHeaderOffset;
        if (local + 30 > size || Read32(bytes + local) != 0x04034B50u)
            return false;
        const unsigned short nameLength = Read16(bytes + local + 26);
        const unsigned short extraLength = Read16(bytes + local + 28);
        const LKT::usize dataOffset = local + 30u + nameLength + extraLength;
        if (dataOffset > size || static_cast<unsigned long long>(dataOffset) + entry.compressedSize > size)
            return false;

        const bool encrypted = (entry.flags & 0x0001u) != 0;
        if (!encrypted)
        {
            if (entry.compressedSize != entry.uncompressedSize)
                return false;
            if (!output.Resize(entry.uncompressedSize))
                return false;
            for (LKT::usize i = 0; i < entry.uncompressedSize; ++i)
                output[i] = bytes[dataOffset + i];
            return Crc32Buffer(output.Data(), output.Count()) == entry.crc32;
        }

        if (m_password.IsEmpty() || entry.compressedSize < 12u || entry.compressedSize - 12u != entry.uncompressedSize)
            return false;

        LKT::ByteBuffer passwordBytes;
        if (!WideToUtf8(m_password, passwordBytes))
            return false;
        ZipCryptoKeys keys{};
        for (LKT::usize i = 0; i < passwordBytes.Count(); ++i)
            keys.Update(passwordBytes[i]);

        unsigned char header[12]{};
        for (int i = 0; i < 12; ++i)
        {
            const unsigned char plain = static_cast<unsigned char>(bytes[dataOffset + i] ^ keys.Magic());
            keys.Update(plain);
            header[i] = plain;
        }
        // We emit ZIPs without data descriptors, so byte 11 authenticates against CRC high byte.
        if (header[11] != static_cast<unsigned char>((entry.crc32 >> 24) & 0xFFu))
            return false;

        if (!output.Resize(entry.uncompressedSize))
            return false;
        for (LKT::usize i = 0; i < entry.uncompressedSize; ++i)
        {
            const unsigned char plain = static_cast<unsigned char>(bytes[dataOffset + 12u + i] ^ keys.Magic());
            keys.Update(plain);
            output[i] = plain;
        }
        return Crc32Buffer(output.Data(), output.Count()) == entry.crc32;
    }

    bool ResourceArchive::GetBytes(const LKT::String& path, LKT::ByteBuffer& output) const
    {
        EntryInfo entry{};
        return FindEntry(path, entry) && ExtractStoredEntry(entry, output);
    }

    bool ResourceArchive::GetTextUtf8(const LKT::String& path, LKT::String& output) const
    {
        LKT::ByteBuffer bytes;
        if (!GetBytes(path, bytes))
            return false;
        LKT::usize offset = 0;
        if (bytes.Count() >= 3 && bytes[0] == 0xEF && bytes[1] == 0xBB && bytes[2] == 0xBF)
            offset = 3;
        if (bytes.Count() == offset)
        {
            output.Clear();
            return true;
        }
        return Utf8ToWide(bytes.Data() + offset, bytes.Count() - offset, output);
    }
}
