#include <LumaUI/UI/ImageControl.h>
#include <Shlwapi.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Memory/ByteBuffer.h>
#include <LumaUI/Window/Window.h>
#include <wchar.h>

#include <Windows.h>
#include <wincodec.h>
#include <d2d1.h>
#include <d2d1helper.h>

#pragma comment(lib, "windowscodecs.lib")

namespace LUI
{
    ImageControl::ImageControl()
    {
        SetClipToBounds(true);
    }

    ImageControl::~ImageControl()
    {
        ReleaseDeviceBitmap();
        if (m_wicSource)
        {
            m_wicSource->Release();
            m_wicSource = nullptr;
        }
    }

    void ImageControl::ReleaseDeviceBitmap() noexcept
    {
        if (m_bitmap)
        {
            m_bitmap->Release();
            m_bitmap = nullptr;
        }
        m_bitmapTarget = nullptr;
    }

    void ImageControl::ClearSource()
    {
        if (!CheckAccess())
            return;
        ReleaseDeviceBitmap();
        if (m_wicSource)
        {
            m_wicSource->Release();
            m_wicSource = nullptr;
        }
        m_source.Clear();
        m_pixelWidth = 0;
        m_pixelHeight = 0;
        NotifyPropertyChanged(L"Source");
        InvalidateLayout();
        InvalidateVisual();
    }

    bool ImageControl::DecodeSource(const LKT::String& source)
    {
        IWICImagingFactory* factory = nullptr;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICFormatConverter* converter = nullptr;

        HRESULT hr = ::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        if (SUCCEEDED(hr))
            hr = factory->CreateDecoderFromFilename(
                source.CStr(), nullptr, GENERIC_READ, WICDecodeMetadataCacheOnLoad, &decoder);
        if (SUCCEEDED(hr))
            hr = decoder->GetFrame(0, &frame);
        if (SUCCEEDED(hr))
            hr = factory->CreateFormatConverter(&converter);
        if (SUCCEEDED(hr))
            hr = converter->Initialize(frame,
                                       GUID_WICPixelFormat32bppPBGRA,
                                       WICBitmapDitherTypeNone,
                                       nullptr,
                                       0.0,
                                       WICBitmapPaletteTypeCustom);

        UINT width = 0, height = 0;
        if (SUCCEEDED(hr))
            hr = converter->GetSize(&width, &height);

        if (frame)
            frame->Release();
        if (decoder)
            decoder->Release();
        if (factory)
            factory->Release();

        if (FAILED(hr) || !converter || width == 0 || height == 0)
        {
            if (converter)
                converter->Release();
            return false;
        }

        if (m_wicSource)
            m_wicSource->Release();
        m_wicSource = converter;
        m_pixelWidth = width;
        m_pixelHeight = height;
        return true;
    }

    bool ImageControl::DecodeBytes(const unsigned char* data, LKT::usize size)
    {
        if (!data || size == 0 || size > 0xFFFFFFFFu)
            return false;
        IWICImagingFactory* factory = nullptr;
        IWICStream* stream = nullptr;
        IWICBitmapDecoder* decoder = nullptr;
        IWICBitmapFrameDecode* frame = nullptr;
        IWICFormatConverter* converter = nullptr;
        IWICBitmap* decodedPixels = nullptr;
        HRESULT hr = ::CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory));
        if (SUCCEEDED(hr))
            hr = factory->CreateStream(&stream);
        if (SUCCEEDED(hr))
            hr = stream->InitializeFromMemory(const_cast<BYTE*>(reinterpret_cast<const BYTE*>(data)),
                                              static_cast<DWORD>(size));
        if (SUCCEEDED(hr))
            hr = factory->CreateDecoderFromStream(stream, nullptr, WICDecodeMetadataCacheOnLoad, &decoder);
        if (SUCCEEDED(hr))
            hr = decoder->GetFrame(0, &frame);
        if (SUCCEEDED(hr))
            hr = factory->CreateFormatConverter(&converter);
        if (SUCCEEDED(hr))
            hr = converter->Initialize(frame,
                                       GUID_WICPixelFormat32bppPBGRA,
                                       WICBitmapDitherTypeNone,
                                       nullptr,
                                       0.0,
                                       WICBitmapPaletteTypeCustom);
        UINT width = 0, height = 0;
        if (SUCCEEDED(hr))
            hr = converter->GetSize(&width, &height);
        if (SUCCEEDED(hr) && width != 0 && height != 0)
        {
            // InitializeFromMemory borrows the ZIP entry buffer. Materialize pixels
            // while it is still alive; a retained converter/decoder alone is lazy.
            hr = factory->CreateBitmapFromSource(converter, WICBitmapCacheOnLoad, &decodedPixels);
        }
        if (converter)
            converter->Release();
        if (frame)
            frame->Release();
        if (decoder)
            decoder->Release();
        if (stream)
            stream->Release();
        if (factory)
            factory->Release();
        if (FAILED(hr) || !decodedPixels || width == 0 || height == 0)
        {
            if (decodedPixels)
                decodedPixels->Release();
            return false;
        }
        if (m_wicSource)
            m_wicSource->Release();
        m_wicSource = decodedPixels;
        m_pixelWidth = width;
        m_pixelHeight = height;
        return true;
    }

    bool ImageControl::DecodeResourceUri(const LKT::String& source)
    {
        const wchar_t* prefix = L"res://";
        const LKT::usize prefixLength = 6;
        if (source.Length() <= prefixLength || wcsncmp(source.CStr(), prefix, prefixLength) != 0)
            return false;
        Window* window = OwningWindow();
        if (!window || !window->AssetResources().IsLoaded())
            return false;
        LKT::ByteBuffer bytes;
        if (!window->AssetResources().GetBytes(source.SubString(prefixLength), bytes))
            return false;
        return DecodeBytes(bytes.Data(), bytes.Count());
    }

    void ImageControl::AttachToWindow(Window* window)
    {
        Control::AttachToWindow(window);
        if (window && !m_source.IsEmpty() && !m_wicSource)
        {
            const bool resourceUri = m_source.Length() > 6 && wcsncmp(m_source.CStr(), L"res://", 6) == 0;
            if (resourceUri ? DecodeResourceUri(m_source) : DecodeSource(window->ResolveAssetPath(m_source)))
            {
                InvalidateLayout();
                InvalidateVisual();
            }
        }
    }

    bool ImageControl::SetSource(const LKT::String& source)
    {
        if (!CheckAccess())
            return false;
        if (source.IsEmpty())
        {
            ClearSource();
            return true;
        }

        ReleaseDeviceBitmap();
        IWICBitmapSource* oldSource = m_wicSource;
        m_wicSource = nullptr;
        const unsigned int oldWidth = m_pixelWidth;
        const unsigned int oldHeight = m_pixelHeight;
        m_pixelWidth = 0;
        m_pixelHeight = 0;

        const bool isResourceUri = source.Length() > 6 && wcsncmp(source.CStr(), L"res://", 6) == 0;
        const bool deferred = !OwningWindow() && (isResourceUri || ::PathIsRelativeW(source.CStr()));
        const bool decoded = !deferred && (isResourceUri ? DecodeResourceUri(source) :
            DecodeSource(OwningWindow() ? OwningWindow()->ResolveAssetPath(source) : source));
        if (!decoded)
        {
            if (deferred)
            {
                // XAML builds the visual tree before it is attached to Window. Keep the
                // URI/path as pending and resolve it from Window::AssetResources or
                // Window::AssetBaseDirectory during AttachToWindow(). A pending replacement must not keep drawing
                // the previous decoded image.
                if (oldSource)
                    oldSource->Release();
                m_source = source;
                m_wicSource = nullptr;
                m_pixelWidth = 0;
                m_pixelHeight = 0;
                NotifyPropertyChanged(L"Source");
                InvalidateLayout();
                InvalidateVisual();
                return true;
            }
            m_wicSource = oldSource;
            m_pixelWidth = oldWidth;
            m_pixelHeight = oldHeight;
            return false;
        }
        if (oldSource)
            oldSource->Release();
        m_source = source;
        NotifyPropertyChanged(L"Source");
        InvalidateLayout();
        InvalidateVisual();
        return true;
    }

    bool ImageControl::EnsureDeviceBitmap(RenderContext& context)
    {
        ID2D1RenderTarget* target = context.NativeTarget();
        if (!target || !m_wicSource)
            return false;
        if (m_bitmap && m_bitmapTarget == target)
            return true;

        ReleaseDeviceBitmap();
        if (FAILED(target->CreateBitmapFromWicBitmap(m_wicSource, nullptr, &m_bitmap)) || !m_bitmap)
            return false;
        m_bitmapTarget = target;
        return true;
    }

    Size ImageControl::MeasureOverride(const Size& availableSize)
    {
        float width = m_pixelWidth > 0 ? static_cast<float>(m_pixelWidth) : 120.0f;
        float height = m_pixelHeight > 0 ? static_cast<float>(m_pixelHeight) : 80.0f;
        if (availableSize.width > 0.0f)
            width = LKT::Min(width, availableSize.width);
        if (availableSize.height > 0.0f)
            height = LKT::Min(height, availableSize.height);
        return {width, height};
    }

    Rect ImageControl::CalculateImageRect() const noexcept
    {
        const Rect bounds = Bounds();
        if (m_pixelWidth == 0 || m_pixelHeight == 0 || bounds.width <= 0.0f || bounds.height <= 0.0f)
            return bounds;

        const float sourceW = static_cast<float>(m_pixelWidth);
        const float sourceH = static_cast<float>(m_pixelHeight);
        float width = sourceW;
        float height = sourceH;

        if (m_stretch == ImageStretch::Fill)
        {
            width = bounds.width;
            height = bounds.height;
        }
        else if (m_stretch == ImageStretch::Uniform || m_stretch == ImageStretch::UniformToFill)
        {
            const float sx = bounds.width / sourceW;
            const float sy = bounds.height / sourceH;
            const float scale = m_stretch == ImageStretch::Uniform ? LKT::Min(sx, sy) : LKT::Max(sx, sy);
            width = sourceW * scale;
            height = sourceH * scale;
        }

        float x = bounds.x;
        float y = bounds.y;
        if (m_alignmentX == ImageAlignmentX::Center)
            x += (bounds.width - width) * 0.5f;
        else if (m_alignmentX == ImageAlignmentX::Right)
            x += bounds.width - width;
        if (m_alignmentY == ImageAlignmentY::Center)
            y += (bounds.height - height) * 0.5f;
        else if (m_alignmentY == ImageAlignmentY::Bottom)
            y += bounds.height - height;
        return {x, y, width, height};
    }

    void ImageControl::OnRender(RenderContext& context)
    {
        if (!EnsureDeviceBitmap(context) || !m_bitmap)
            return;
        const Rect destination = CalculateImageRect();
        const D2D1_RECT_F nativeDestination = D2D1::RectF(
            destination.x, destination.y, destination.x + destination.width, destination.y + destination.height);
        const D2D1_BITMAP_INTERPOLATION_MODE mode = m_interpolation == ImageInterpolation::NearestNeighbor
                                                        ? D2D1_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR
                                                        : D2D1_BITMAP_INTERPOLATION_MODE_LINEAR;
        context.NativeTarget()->DrawBitmap(m_bitmap, nativeDestination, m_imageOpacity, mode, nullptr);
    }
}
