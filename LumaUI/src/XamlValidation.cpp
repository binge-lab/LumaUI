#include "XamlValidation.h"
#include <LumaKit/Memory/ByteBuffer.h>
#include <LumaKit/Text/StringArray.h>
#include <LumaKit/Text/StringUtil.h>
#include <Shlwapi.h>
#include <XmlLite.h>
#include <wchar.h>

#pragma comment(lib, "xmllite.lib")
#pragma comment(lib, "shlwapi.lib")

namespace LUI
{
    IStream* CreateXamlTextStream(const LKT::String& text, LKT::String* error)
    {
        if (text.IsEmpty() || text.Length() > 16u * 1024u * 1024u)
        {
            if (error)
                *error = L"XAML text is empty or exceeds 16 million UTF-16 code units.";
            return nullptr;
        }
        const int length = static_cast<int>(text.Length());
        const int count = ::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
                                               text.CStr(), length, nullptr, 0, nullptr, nullptr);
        LKT::ByteBuffer bytes;
        if (count <= 0 || !bytes.Resize(static_cast<LKT::usize>(count)))
        {
            if (error)
                *error = L"Unable to encode XAML as UTF-8; check surrogate pairs.";
            return nullptr;
        }
        if (::WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.CStr(), length,
                                 reinterpret_cast<char*>(bytes.Data()), count, nullptr, nullptr) != count)
        {
            if (error)
                *error = L"XAML UTF-8 conversion failed.";
            return nullptr;
        }
        // SHCreateMemStream copies the supplied bytes.
        IStream* stream = ::SHCreateMemStream(bytes.Data(), static_cast<UINT>(bytes.Count()));
        if (!stream && error)
            *error = L"Unable to allocate XAML memory stream.";
        return stream;
    }

    bool ValidateXamlStream(IStream* stream, LKT::String* error, XamlDiagnostic* diagnostic)
    {
        if (diagnostic)
            diagnostic->Clear();
        if (error)
            error->Clear();
        if (!stream)
        {
            if (error)
                *error = L"XAML stream is null.";
            return false;
        }
        LARGE_INTEGER zero{};
        ULARGE_INTEGER origin{};
        if (FAILED(stream->Seek(zero, STREAM_SEEK_CUR, &origin)))
        {
            if (error)
                *error = L"XAML source must be seekable.";
            return false;
        }
        IXmlReader* reader = nullptr;
        HRESULT hr = ::CreateXmlReader(__uuidof(IXmlReader), reinterpret_cast<void**>(&reader), nullptr);
        LKT::String message;
        unsigned int line = 0, column = 0;
        if (SUCCEEDED(hr))
            hr = reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit);
        if (SUCCEEDED(hr))
            hr = reader->SetProperty(XmlReaderProperty_MaxElementDepth, 128);
        if (SUCCEEDED(hr))
            hr = reader->SetProperty(XmlReaderProperty_ConformanceLevel, XmlConformanceLevel_Document);
        if (SUCCEEDED(hr))
            hr = reader->SetInput(stream);
        bool sawRoot = false;
        LKT::StringArray names;
        XmlNodeType type = XmlNodeType_None;
        if (SUCCEEDED(hr))
        {
            while ((hr = reader->Read(&type)) == S_OK)
            {
                if (type != XmlNodeType_Element)
                    continue;
                const wchar_t* local = nullptr;
                reader->GetLocalName(&local, nullptr);
                if (!sawRoot)
                {
                    sawRoot = true;
                    if (!local || !LKT::StringUtil::EqualsIgnoreCase(LKT::String(local), L"Window"))
                    {
                        hr = E_INVALIDARG;
                        message = L"The XAML root element must be Window.";
                        break;
                    }
                }
                if (reader->MoveToFirstAttribute() == S_OK)
                {
                    do
                    {
                        const wchar_t* attribute = nullptr;
                        const wchar_t* value = nullptr;
                        reader->GetLocalName(&attribute, nullptr);
                        reader->GetValue(&value, nullptr);
                        const wchar_t* namespaceUri = nullptr;
                        reader->GetNamespaceUri(&namespaceUri, nullptr);
                        if (namespaceUri && wcscmp(namespaceUri, L"http://www.w3.org/2000/xmlns/") == 0)
                            continue;
                        if (!attribute || !value ||
                            !LKT::StringUtil::EqualsIgnoreCase(LKT::String(attribute), L"Name"))
                            continue;
                        for (LKT::usize i = 0; i < names.Count(); ++i)
                        {
                            if (names[i] == value)
                            {
                                hr = E_INVALIDARG;
                                message = LKT::String(L"Duplicate control Name: ") + value;
                                break;
                            }
                        }
                        if (FAILED(hr))
                            break;
                        if (*value)
                            names.Add(LKT::String(value));
                    } while (reader->MoveToNextAttribute() == S_OK);
                    reader->MoveToElement();
                    if (FAILED(hr))
                        break;
                }
            }
        }
        const bool valid = hr == S_FALSE && sawRoot;
        if (!valid)
        {
            if (reader)
            {
                reader->GetLineNumber(&line);
                reader->GetLinePosition(&column);
            }
            if (message.IsEmpty())
            {
                wchar_t detail[128]{};
                swprintf_s(detail, 128, L"Invalid or incomplete XML (HRESULT 0x%08X).",
                           static_cast<unsigned int>(hr));
                message = detail;
            }
            if (error)
                *error = message;
            if (diagnostic)
            {
                diagnostic->line = line;
                diagnostic->column = column;
                diagnostic->errorCode = hr;
                diagnostic->message = message;
            }
        }
        if (reader)
            reader->Release();
        LARGE_INTEGER restore{};
        restore.QuadPart = static_cast<LONGLONG>(origin.QuadPart);
        if (FAILED(stream->Seek(restore, STREAM_SEEK_SET, nullptr)))
        {
            if (error)
                *error = L"Unable to rewind XAML stream.";
            return false;
        }
        return valid;
    }

    bool XamlReader::ValidateWindowText(const LKT::String& text, XamlDiagnostic* diagnostic)
    {
        if (diagnostic)
            diagnostic->Clear();
        LKT::String error;
        IStream* stream = CreateXamlTextStream(text, &error);
        if (!stream)
        {
            if (diagnostic)
                diagnostic->message = error;
            return false;
        }
        const bool result = ValidateXamlStream(stream, &error, diagnostic);
        stream->Release();
        return result;
    }
}
