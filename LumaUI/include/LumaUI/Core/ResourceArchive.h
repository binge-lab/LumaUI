#pragma once

#include <LumaKit/Text/String.h>
#include <LumaKit/Memory/ByteBuffer.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace LUI
{
    // Lightweight resource package reader intended for DuiLib-style deployment:
    // application assets are packed into one standard ZIP, optionally protected by
    // traditional PKZIP/ZipCrypto password encryption, then embedded as RCDATA or
    // loaded from a sidecar file. The bundled packer deliberately uses STORE entries
    // so the runtime has no external zlib dependency.
    class ResourceArchive final
    {
    public:
        ResourceArchive() = default;
        ~ResourceArchive() = default;
        ResourceArchive(const ResourceArchive&) = delete;
        ResourceArchive& operator=(const ResourceArchive&) = delete;

        void Clear() noexcept;
        bool LoadZipFromFile(const LKT::String& filePath, const LKT::String& password = LKT::String());
        bool LoadZipFromMemory(const void* data, LKT::usize size, const LKT::String& password = LKT::String());
        bool LoadZipFromResource(HMODULE module,
                                 int resourceId,
                                 const LKT::String& password = LKT::String(),
                                 const wchar_t* resourceType = RT_RCDATA);

        bool IsLoaded() const noexcept
        {
            return !m_zip.IsEmpty();
        }

        bool Contains(const LKT::String& path) const noexcept;
        bool GetBytes(const LKT::String& path, LKT::ByteBuffer& output) const;
        bool GetTextUtf8(const LKT::String& path, LKT::String& output) const;

        const LKT::String& Password() const noexcept
        {
            return m_password;
        }

    private:
        struct EntryInfo
        {
            unsigned short flags = 0;
            unsigned short method = 0;
            unsigned int crc32 = 0;
            unsigned int compressedSize = 0;
            unsigned int uncompressedSize = 0;
            unsigned int localHeaderOffset = 0;
        };

        bool FindEntry(const LKT::String& path, EntryInfo& entry) const noexcept;
        bool ExtractStoredEntry(const EntryInfo& entry, LKT::ByteBuffer& output) const;

        LKT::ByteBuffer m_zip;
        LKT::String m_password;
    };
}
