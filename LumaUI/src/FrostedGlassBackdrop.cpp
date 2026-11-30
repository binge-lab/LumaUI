#include "FrostedGlassBackdrop.h"
#include <LumaKit/Core/Utility.h>
#include <d2d1helper.h>
#include <d2d1effects.h>
#include <math.h>
#include <string.h>

#pragma comment(lib, "d2d1.lib")
#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "dxguid.lib")

namespace
{
    bool PointInsideRect(long x, long y, const RECT& r) noexcept
    {
        return x >= r.left && x < r.right && y >= r.top && y < r.bottom;
    }

    bool RectsOverlap(const RECT& a, const RECT& b) noexcept
    {
        return a.left < b.right && a.right > b.left && a.top < b.bottom && a.bottom > b.top;
    }

    bool RectContainsRect(const RECT& outer, const RECT& inner) noexcept
    {
        return inner.left >= outer.left && inner.top >= outer.top && inner.right <= outer.right &&
               inner.bottom <= outer.bottom;
    }

    long ClampLong(long value, long minimum, long maximum) noexcept
    {
        if (value < minimum)
            return minimum;
        if (value > maximum)
            return maximum;
        return value;
    }

    unsigned int ScaledDimension(int value, float scale) noexcept
    {
        if (value <= 0)
            return 0;
        const float scaled = static_cast<float>(value) * scale;
        const unsigned int result = static_cast<unsigned int>(scaled + 0.5f);
        return result < 1u ? 1u : result;
    }

}

namespace LUI
{
    FrostedGlassBackdrop::~FrostedGlassBackdrop()
    {
        Clear();
        ReleaseCaptureObjects();
    }

    void FrostedGlassBackdrop::DiscardDeviceBitmap() noexcept
    {
        if (m_bitmap)
        {
            m_bitmap->Release();
            m_bitmap = nullptr;
        }
        m_bitmapTarget = nullptr;
    }

    void FrostedGlassBackdrop::ReleaseCapturePipeline() noexcept
    {
        ReleaseCaptureObjects();
    }

    void FrostedGlassBackdrop::SwapBackdropData(FrostedGlassBackdrop& other) noexcept
    {
        if (&other == this)
            return;
        // Device bitmaps belong to the render target/thread that created them and are
        // never moved to the worker. Only CPU-side blurred pixels and their placement
        // metadata are exchanged.
        DiscardDeviceBitmap();
        other.DiscardDeviceBitmap();

        RECT captureRect = m_captureRect;
        m_captureRect = other.m_captureRect;
        other.m_captureRect = captureRect;

        float scaleX = m_scaleX;
        m_scaleX = other.m_scaleX;
        other.m_scaleX = scaleX;
        float scaleY = m_scaleY;
        m_scaleY = other.m_scaleY;
        other.m_scaleY = scaleY;
        bool usedGpu = m_lastCaptureUsedGpu;
        m_lastCaptureUsedGpu = other.m_lastCaptureUsedGpu;
        other.m_lastCaptureUsedGpu = usedGpu;

        unsigned int width = m_width;
        m_width = other.m_width;
        other.m_width = width;
        unsigned int height = m_height;
        m_height = other.m_height;
        other.m_height = height;
        unsigned int stride = m_stride;
        m_stride = other.m_stride;
        other.m_stride = stride;
        unsigned char* pixels = m_pixels;
        m_pixels = other.m_pixels;
        other.m_pixels = pixels;
    }

    void FrostedGlassBackdrop::InvalidateBackdrop() noexcept
    {
        DiscardDeviceBitmap();
        delete[] m_pixels;
        m_pixels = nullptr;
        m_width = 0;
        m_height = 0;
        m_stride = 0;
        m_scaleX = 1.0f;
        m_scaleY = 1.0f;
        m_lastCaptureUsedGpu = false;
        ::SetRectEmpty(&m_captureRect);
    }

    void FrostedGlassBackdrop::ReleaseFrameStorage() noexcept
    {
        delete[] m_framePixels;
        m_framePixels = nullptr;
        m_frameWidth = 0;
        m_frameHeight = 0;
        m_frameStride = 0;
        m_haveDesktopFrame = false;
    }

    void FrostedGlassBackdrop::ReleaseGpuEffects() noexcept
    {
        if (m_effectContext)
        {
            m_effectContext->SetTarget(nullptr);
            m_effectContext->Release();
            m_effectContext = nullptr;
        }
        if (m_effectDevice)
        {
            m_effectDevice->Release();
            m_effectDevice = nullptr;
        }
        if (m_effectFactory)
        {
            m_effectFactory->Release();
            m_effectFactory = nullptr;
        }
    }

    void FrostedGlassBackdrop::ReleaseCaptureObjects() noexcept
    {
        ReleaseGpuEffects();
        if (m_staging)
        {
            m_staging->Release();
            m_staging = nullptr;
        }
        if (m_desktopTexture)
        {
            m_desktopTexture->Release();
            m_desktopTexture = nullptr;
        }
        if (m_duplication)
        {
            m_duplication->Release();
            m_duplication = nullptr;
        }
        if (m_context)
        {
            m_context->Release();
            m_context = nullptr;
        }
        if (m_device)
        {
            m_device->Release();
            m_device = nullptr;
        }
        ReleaseFrameStorage();
        ::SetRectEmpty(&m_outputRect);
        m_rotation = DXGI_MODE_ROTATION_IDENTITY;
    }

    void FrostedGlassBackdrop::Clear() noexcept
    {
        InvalidateBackdrop();
    }

    bool FrostedGlassBackdrop::AllocateFramePixels(unsigned int width, unsigned int height)
    {
        if (width == 0 || height == 0)
            return false;
        const unsigned int stride = width * 4u;
        if (m_framePixels && m_frameWidth == width && m_frameHeight == height && m_frameStride == stride)
            return true;
        delete[] m_framePixels;
        m_framePixels = new unsigned char[static_cast<size_t>(stride) * height];
        if (!m_framePixels)
        {
            m_frameWidth = m_frameHeight = m_frameStride = 0;
            return false;
        }
        m_frameWidth = width;
        m_frameHeight = height;
        m_frameStride = stride;
        return true;
    }

    bool FrostedGlassBackdrop::AllocateBackdropPixels(unsigned int width, unsigned int height)
    {
        if (width == 0 || height == 0)
            return false;
        const unsigned int stride = width * 4u;
        if (m_pixels && m_width == width && m_height == height && m_stride == stride)
        {
            DiscardDeviceBitmap();
            return true;
        }
        DiscardDeviceBitmap();
        delete[] m_pixels;
        m_pixels = new unsigned char[static_cast<size_t>(stride) * height];
        if (!m_pixels)
        {
            m_width = m_height = m_stride = 0;
            return false;
        }
        m_width = width;
        m_height = height;
        m_stride = stride;
        return true;
    }

    bool FrostedGlassBackdrop::InitializeOutput(IDXGIAdapter1* adapter,
                                                IDXGIOutput* output,
                                                const DXGI_OUTPUT_DESC& desc)
    {
        if (!adapter || !output)
            return false;
        ReleaseCaptureObjects();

        static const D3D_FEATURE_LEVEL levels[] = {
            D3D_FEATURE_LEVEL_11_1, D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
        D3D_FEATURE_LEVEL actual = D3D_FEATURE_LEVEL_10_0;
        HRESULT hr = ::D3D11CreateDevice(adapter,
                                         D3D_DRIVER_TYPE_UNKNOWN,
                                         nullptr,
                                         D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                         levels,
                                         static_cast<UINT>(sizeof(levels) / sizeof(levels[0])),
                                         D3D11_SDK_VERSION,
                                         &m_device,
                                         &actual,
                                         &m_context);
        if (hr == E_INVALIDARG)
        {
            // Windows installations with the older 11.0 runtime reject 11_1 in the list.
            hr = ::D3D11CreateDevice(adapter,
                                     D3D_DRIVER_TYPE_UNKNOWN,
                                     nullptr,
                                     D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                     levels + 1,
                                     static_cast<UINT>(sizeof(levels) / sizeof(levels[0])) - 1u,
                                     D3D11_SDK_VERSION,
                                     &m_device,
                                     &actual,
                                     &m_context);
        }
        if (FAILED(hr) || !m_device || !m_context)
        {
            ReleaseCaptureObjects();
            return false;
        }

        IDXGIOutput1* output1 = nullptr;
        hr = output->QueryInterface(__uuidof(IDXGIOutput1), reinterpret_cast<void**>(&output1));
        if (FAILED(hr) || !output1)
        {
            ReleaseCaptureObjects();
            return false;
        }
        hr = output1->DuplicateOutput(m_device, &m_duplication);
        output1->Release();
        if (FAILED(hr) || !m_duplication)
        {
            ReleaseCaptureObjects();
            return false;
        }

        m_outputRect = desc.DesktopCoordinates;
        m_rotation = desc.Rotation;
        m_haveDesktopFrame = false;
        return true;
    }

    bool FrostedGlassBackdrop::EnsureOutputForRect(const RECT& screenRect)
    {
        const long centerX = screenRect.left + (screenRect.right - screenRect.left) / 2;
        const long centerY = screenRect.top + (screenRect.bottom - screenRect.top) / 2;
        if (m_duplication && PointInsideRect(centerX, centerY, m_outputRect))
            return true;

        IDXGIFactory1* factory = nullptr;
        if (FAILED(::CreateDXGIFactory1(__uuidof(IDXGIFactory1), reinterpret_cast<void**>(&factory))) || !factory)
            return false;

        IDXGIAdapter1* bestAdapter = nullptr;
        IDXGIOutput* bestOutput = nullptr;
        DXGI_OUTPUT_DESC bestDesc{};
        bool found = false;
        bool foundCenter = false;

        for (UINT ai = 0;; ++ai)
        {
            IDXGIAdapter1* adapter = nullptr;
            if (factory->EnumAdapters1(ai, &adapter) == DXGI_ERROR_NOT_FOUND)
                break;
            if (!adapter)
                continue;
            for (UINT oi = 0;; ++oi)
            {
                IDXGIOutput* output = nullptr;
                if (adapter->EnumOutputs(oi, &output) == DXGI_ERROR_NOT_FOUND)
                    break;
                if (!output)
                    continue;
                DXGI_OUTPUT_DESC outputDesc{};
                if (SUCCEEDED(output->GetDesc(&outputDesc)) && outputDesc.AttachedToDesktop)
                {
                    const bool containsCenter = PointInsideRect(centerX, centerY, outputDesc.DesktopCoordinates);
                    const bool overlaps = RectsOverlap(screenRect, outputDesc.DesktopCoordinates);
                    if (containsCenter || (!found && overlaps))
                    {
                        if (bestOutput)
                            bestOutput->Release();
                        if (bestAdapter)
                            bestAdapter->Release();
                        bestAdapter = adapter;
                        bestAdapter->AddRef();
                        bestOutput = output;
                        bestOutput->AddRef();
                        bestDesc = outputDesc;
                        found = true;
                        foundCenter = containsCenter;
                    }
                }
                output->Release();
                if (foundCenter)
                    break;
            }
            adapter->Release();
            if (foundCenter)
                break;
        }
        factory->Release();

        bool ok = false;
        if (found && bestAdapter && bestOutput)
            ok = InitializeOutput(bestAdapter, bestOutput, bestDesc);
        if (bestOutput)
            bestOutput->Release();
        if (bestAdapter)
            bestAdapter->Release();
        return ok;
    }

    bool FrostedGlassBackdrop::RefreshDesktopFrame(unsigned int timeoutMs)
    {
        if (!m_duplication || !m_context || !m_device)
            return false;
        DXGI_OUTDUPL_FRAME_INFO info{};
        IDXGIResource* resource = nullptr;
        HRESULT hr = m_duplication->AcquireNextFrame(timeoutMs, &info, &resource);
        if (hr == DXGI_ERROR_WAIT_TIMEOUT)
            return m_haveDesktopFrame;
        if (hr == DXGI_ERROR_ACCESS_LOST)
        {
            ReleaseCaptureObjects();
            return false;
        }
        if (FAILED(hr) || !resource)
            return m_haveDesktopFrame;

        ID3D11Texture2D* texture = nullptr;
        hr = resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture));
        resource->Release();
        if (FAILED(hr) || !texture)
        {
            m_duplication->ReleaseFrame();
            return m_haveDesktopFrame;
        }

        D3D11_TEXTURE2D_DESC desc{};
        texture->GetDesc(&desc);
        bool recreate = m_desktopTexture == nullptr || m_frameWidth != desc.Width || m_frameHeight != desc.Height;
        if (!recreate && m_desktopTexture)
        {
            D3D11_TEXTURE2D_DESC existing{};
            m_desktopTexture->GetDesc(&existing);
            recreate = existing.Format != desc.Format;
        }
        if (recreate)
        {
            if (m_desktopTexture)
            {
                m_desktopTexture->Release();
                m_desktopTexture = nullptr;
            }
            if (m_staging)
            {
                m_staging->Release();
                m_staging = nullptr;
            }
            ReleaseFrameStorage();

            D3D11_TEXTURE2D_DESC copyDesc = desc;
            copyDesc.Usage = D3D11_USAGE_DEFAULT;
            copyDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
            copyDesc.CPUAccessFlags = 0;
            copyDesc.MiscFlags = 0;
            copyDesc.MipLevels = 1;
            copyDesc.ArraySize = 1;
            if (FAILED(m_device->CreateTexture2D(&copyDesc, nullptr, &m_desktopTexture)) || !m_desktopTexture)
            {
                texture->Release();
                m_duplication->ReleaseFrame();
                return m_haveDesktopFrame;
            }
            m_frameWidth = desc.Width;
            m_frameHeight = desc.Height;
            m_frameStride = desc.Width * 4u;
        }

        m_context->CopyResource(m_desktopTexture, texture);
        m_context->Flush();
        m_haveDesktopFrame = true;

        texture->Release();
        m_duplication->ReleaseFrame();
        return true;
    }

    bool FrostedGlassBackdrop::EnsureCpuFrame()
    {
        if (!m_device || !m_context || !m_desktopTexture || !m_haveDesktopFrame)
            return false;
        D3D11_TEXTURE2D_DESC desc{};
        m_desktopTexture->GetDesc(&desc);
        if (!m_staging)
        {
            D3D11_TEXTURE2D_DESC stagingDesc = desc;
            stagingDesc.Usage = D3D11_USAGE_STAGING;
            stagingDesc.BindFlags = 0;
            stagingDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            stagingDesc.MiscFlags = 0;
            stagingDesc.MipLevels = 1;
            stagingDesc.ArraySize = 1;
            if (FAILED(m_device->CreateTexture2D(&stagingDesc, nullptr, &m_staging)) || !m_staging)
                return false;
        }
        if (!AllocateFramePixels(desc.Width, desc.Height))
            return false;

        m_context->CopyResource(m_staging, m_desktopTexture);
        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (FAILED(m_context->Map(m_staging, 0, D3D11_MAP_READ, 0, &mapped)))
            return false;
        for (unsigned int y = 0; y < desc.Height; ++y)
        {
            const unsigned char* source =
                static_cast<const unsigned char*>(mapped.pData) + static_cast<size_t>(mapped.RowPitch) * y;
            unsigned char* destination = m_framePixels + static_cast<size_t>(m_frameStride) * y;
            ::memcpy(destination, source, m_frameStride);
        }
        m_context->Unmap(m_staging, 0);
        return true;
    }

    bool FrostedGlassBackdrop::EnsureGpuEffectContext()
    {
        if (m_effectContext)
            return true;
        if (!m_device)
            return false;

        D2D1_FACTORY_OPTIONS options{};
        if (FAILED(::D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,
                                       __uuidof(ID2D1Factory1),
                                       &options,
                                       reinterpret_cast<void**>(&m_effectFactory))) ||
            !m_effectFactory)
            return false;

        IDXGIDevice* dxgiDevice = nullptr;
        if (FAILED(m_device->QueryInterface(__uuidof(IDXGIDevice), reinterpret_cast<void**>(&dxgiDevice))) ||
            !dxgiDevice)
        {
            ReleaseGpuEffects();
            return false;
        }
        HRESULT hr = m_effectFactory->CreateDevice(dxgiDevice, &m_effectDevice);
        dxgiDevice->Release();
        if (FAILED(hr) || !m_effectDevice)
        {
            ReleaseGpuEffects();
            return false;
        }
        hr = m_effectDevice->CreateDeviceContext(D2D1_DEVICE_CONTEXT_OPTIONS_NONE, &m_effectContext);
        if (FAILED(hr) || !m_effectContext)
        {
            ReleaseGpuEffects();
            return false;
        }
        m_effectContext->SetDpi(96.0f, 96.0f);
        return true;
    }

    void FrostedGlassBackdrop::ReadDesktopPixel(int localX, int localY, unsigned char* bgra) const noexcept
    {
        if (!bgra || !m_framePixels || m_frameWidth == 0 || m_frameHeight == 0)
            return;
        int sx = localX;
        int sy = localY;
        switch (m_rotation)
        {
            case DXGI_MODE_ROTATION_ROTATE90:
                sx = localY;
                sy = static_cast<int>(m_frameHeight) - 1 - localX;
                break;
            case DXGI_MODE_ROTATION_ROTATE180:
                sx = static_cast<int>(m_frameWidth) - 1 - localX;
                sy = static_cast<int>(m_frameHeight) - 1 - localY;
                break;
            case DXGI_MODE_ROTATION_ROTATE270:
                sx = static_cast<int>(m_frameWidth) - 1 - localY;
                sy = localX;
                break;
            default:
                break;
        }
        if (sx < 0)
            sx = 0;
        if (sy < 0)
            sy = 0;
        if (sx >= static_cast<int>(m_frameWidth))
            sx = static_cast<int>(m_frameWidth) - 1;
        if (sy >= static_cast<int>(m_frameHeight))
            sy = static_cast<int>(m_frameHeight) - 1;
        const unsigned char* source =
            m_framePixels + static_cast<size_t>(sy) * m_frameStride + static_cast<size_t>(sx) * 4u;
        bgra[0] = source[0];
        bgra[1] = source[1];
        bgra[2] = source[2];
        bgra[3] = 255;
    }

    RECT FrostedGlassBackdrop::BuildCaptureRect(const RECT& screenRect,
                                                int blurRadiusPixels,
                                                int cacheMarginPixels) const noexcept
    {
        RECT result = screenRect;
        const int blurGuard = LKT::Max(0, blurRadiusPixels * 2);
        const int margin = LKT::Max(0, cacheMarginPixels) + blurGuard;
        result.left -= margin;
        result.top -= margin;
        result.right += margin;
        result.bottom += margin;
        if (!::IsRectEmpty(&m_outputRect))
        {
            result.left = ClampLong(result.left, m_outputRect.left, m_outputRect.right);
            result.top = ClampLong(result.top, m_outputRect.top, m_outputRect.bottom);
            result.right = ClampLong(result.right, m_outputRect.left, m_outputRect.right);
            result.bottom = ClampLong(result.bottom, m_outputRect.top, m_outputRect.bottom);
        }
        return result;
    }

    bool FrostedGlassBackdrop::ApplyGpuBlur(const RECT& captureRect, int blurRadiusPixels, float scale)
    {
        if (!m_desktopTexture || !m_context || !m_device || m_rotation != DXGI_MODE_ROTATION_IDENTITY)
            return false;
        if (!EnsureGpuEffectContext())
            return false;

        const int captureWidth = captureRect.right - captureRect.left;
        const int captureHeight = captureRect.bottom - captureRect.top;
        if (captureWidth <= 0 || captureHeight <= 0)
            return false;
        const unsigned int outputWidth = ScaledDimension(captureWidth, scale);
        const unsigned int outputHeight = ScaledDimension(captureHeight, scale);
        if (outputWidth == 0 || outputHeight == 0)
            return false;

        ID3D11Texture2D* regionTexture = nullptr;
        ID3D11Texture2D* smallTextureA = nullptr;
        ID3D11Texture2D* smallTextureB = nullptr;
        ID3D11Texture2D* readback = nullptr;
        IDXGISurface* regionSurface = nullptr;
        IDXGISurface* smallSurfaceA = nullptr;
        IDXGISurface* smallSurfaceB = nullptr;
        ID2D1Bitmap1* sourceBitmap = nullptr;
        ID2D1Bitmap1* targetBitmapA = nullptr;
        ID2D1Bitmap1* targetBitmapB = nullptr;
        ID2D1Effect* blurEffect = nullptr;
        ID2D1Effect* cropEffect = nullptr;
        bool success = false;
        D3D11_TEXTURE2D_DESC desktopDesc{};
        D3D11_TEXTURE2D_DESC regionDesc{};
        D3D11_TEXTURE2D_DESC smallDesc{};
        D3D11_TEXTURE2D_DESC readbackDesc{};
        D3D11_BOX sourceBox{};
        D2D1_BITMAP_PROPERTIES1 sourceProperties{};
        D2D1_BITMAP_PROPERTIES1 targetProperties{};
        D2D1_VECTOR_4F cropRect{};
        D3D11_MAPPED_SUBRESOURCE mapped{};
        float scaledRadius = 0.0f;
        float sigma = 0.0f;

        m_desktopTexture->GetDesc(&desktopDesc);
        regionDesc.Width = static_cast<UINT>(captureWidth);
        regionDesc.Height = static_cast<UINT>(captureHeight);
        regionDesc.MipLevels = 1;
        regionDesc.ArraySize = 1;
        regionDesc.Format = desktopDesc.Format;
        regionDesc.SampleDesc.Count = 1;
        regionDesc.Usage = D3D11_USAGE_DEFAULT;
        regionDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        if (FAILED(m_device->CreateTexture2D(&regionDesc, nullptr, &regionTexture)) || !regionTexture)
            goto cleanup;

        sourceBox.left = static_cast<UINT>(captureRect.left - m_outputRect.left);
        sourceBox.top = static_cast<UINT>(captureRect.top - m_outputRect.top);
        sourceBox.front = 0;
        sourceBox.right = sourceBox.left + regionDesc.Width;
        sourceBox.bottom = sourceBox.top + regionDesc.Height;
        sourceBox.back = 1;
        m_context->CopySubresourceRegion(regionTexture, 0, 0, 0, 0, m_desktopTexture, 0, &sourceBox);

        smallDesc = regionDesc;
        smallDesc.Width = outputWidth;
        smallDesc.Height = outputHeight;
        if (FAILED(m_device->CreateTexture2D(&smallDesc, nullptr, &smallTextureA)) || !smallTextureA)
            goto cleanup;
        if (FAILED(m_device->CreateTexture2D(&smallDesc, nullptr, &smallTextureB)) || !smallTextureB)
            goto cleanup;

        if (FAILED(regionTexture->QueryInterface(__uuidof(IDXGISurface), reinterpret_cast<void**>(&regionSurface))) ||
            !regionSurface)
            goto cleanup;
        if (FAILED(smallTextureA->QueryInterface(__uuidof(IDXGISurface), reinterpret_cast<void**>(&smallSurfaceA))) ||
            !smallSurfaceA)
            goto cleanup;
        if (FAILED(smallTextureB->QueryInterface(__uuidof(IDXGISurface), reinterpret_cast<void**>(&smallSurfaceB))) ||
            !smallSurfaceB)
            goto cleanup;

        sourceProperties.pixelFormat.format = desktopDesc.Format;
        sourceProperties.pixelFormat.alphaMode = D2D1_ALPHA_MODE_IGNORE;
        sourceProperties.dpiX = 96.0f;
        sourceProperties.dpiY = 96.0f;
        sourceProperties.bitmapOptions = D2D1_BITMAP_OPTIONS_NONE;
        if (FAILED(m_effectContext->CreateBitmapFromDxgiSurface(regionSurface, &sourceProperties, &sourceBitmap)) ||
            !sourceBitmap)
            goto cleanup;

        targetProperties = sourceProperties;
        targetProperties.bitmapOptions = D2D1_BITMAP_OPTIONS_TARGET;
        if (FAILED(m_effectContext->CreateBitmapFromDxgiSurface(smallSurfaceA, &targetProperties, &targetBitmapA)) ||
            !targetBitmapA)
            goto cleanup;
        if (FAILED(m_effectContext->CreateBitmapFromDxgiSurface(smallSurfaceB, &targetProperties, &targetBitmapB)) ||
            !targetBitmapB)
            goto cleanup;

        // Downsample first. Frosted glass intentionally removes fine detail, so doing
        // the Gaussian operation at 1/2, 1/3 or 1/4 resolution is both faster and
        // visually more stable during resize.
        m_effectContext->SetTarget(targetBitmapA);
        m_effectContext->BeginDraw();
        m_effectContext->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));
        m_effectContext->DrawBitmap(
            sourceBitmap,
            D2D1::RectF(0.0f, 0.0f, static_cast<float>(outputWidth), static_cast<float>(outputHeight)),
            1.0f,
            D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
            nullptr);
        if (FAILED(m_effectContext->EndDraw()))
            goto cleanup;

        m_effectContext->SetTarget(targetBitmapB);
        m_effectContext->BeginDraw();
        m_effectContext->Clear(D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.0f));

        scaledRadius = static_cast<float>(LKT::Max(0, blurRadiusPixels)) * scale;
        if (scaledRadius > 0.25f)
        {
            if (FAILED(m_effectContext->CreateEffect(CLSID_D2D1GaussianBlur, &blurEffect)) || !blurEffect)
            {
                m_effectContext->EndDraw();
                goto cleanup;
            }
            blurEffect->SetInput(0, targetBitmapA);
            sigma = LKT::Min(250.0f, LKT::Max(0.5f, scaledRadius * 0.48f));
            blurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_STANDARD_DEVIATION, sigma);
            blurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_OPTIMIZATION, D2D1_GAUSSIANBLUR_OPTIMIZATION_BALANCED);
            blurEffect->SetValue(D2D1_GAUSSIANBLUR_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD);

            if (FAILED(m_effectContext->CreateEffect(CLSID_D2D1Crop, &cropEffect)) || !cropEffect)
            {
                m_effectContext->EndDraw();
                goto cleanup;
            }
            cropEffect->SetInputEffect(0, blurEffect);
            cropRect.x = 0.0f;
            cropRect.y = 0.0f;
            cropRect.z = static_cast<float>(outputWidth);
            cropRect.w = static_cast<float>(outputHeight);
            cropEffect->SetValue(D2D1_CROP_PROP_RECT, cropRect);
            cropEffect->SetValue(D2D1_CROP_PROP_BORDER_MODE, D2D1_BORDER_MODE_HARD);
            m_effectContext->DrawImage(cropEffect);
        }
        else
        {
            m_effectContext->DrawBitmap(
                targetBitmapA,
                D2D1::RectF(0.0f, 0.0f, static_cast<float>(outputWidth), static_cast<float>(outputHeight)),
                1.0f,
                D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,
                nullptr);
        }
        if (FAILED(m_effectContext->EndDraw()))
            goto cleanup;
        m_effectContext->SetTarget(nullptr);

        readbackDesc = smallDesc;
        readbackDesc.Usage = D3D11_USAGE_STAGING;
        readbackDesc.BindFlags = 0;
        readbackDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        readbackDesc.MiscFlags = 0;
        if (FAILED(m_device->CreateTexture2D(&readbackDesc, nullptr, &readback)) || !readback)
            goto cleanup;
        m_context->CopyResource(readback, smallTextureB);

        if (FAILED(m_context->Map(readback, 0, D3D11_MAP_READ, 0, &mapped)))
            goto cleanup;
        if (!AllocateBackdropPixels(outputWidth, outputHeight))
        {
            m_context->Unmap(readback, 0);
            goto cleanup;
        }
        for (unsigned int y = 0; y < outputHeight; ++y)
        {
            const unsigned char* source =
                static_cast<const unsigned char*>(mapped.pData) + static_cast<size_t>(mapped.RowPitch) * y;
            unsigned char* destination = m_pixels + static_cast<size_t>(m_stride) * y;
            ::memcpy(destination, source, m_stride);
            for (unsigned int x = 0; x < outputWidth; ++x)
                destination[static_cast<size_t>(x) * 4u + 3u] = 255;
        }
        m_context->Unmap(readback, 0);
        success = true;

    cleanup:
        if (m_effectContext)
            m_effectContext->SetTarget(nullptr);
        if (cropEffect)
            cropEffect->Release();
        if (blurEffect)
            blurEffect->Release();
        if (targetBitmapB)
            targetBitmapB->Release();
        if (targetBitmapA)
            targetBitmapA->Release();
        if (sourceBitmap)
            sourceBitmap->Release();
        if (smallSurfaceB)
            smallSurfaceB->Release();
        if (smallSurfaceA)
            smallSurfaceA->Release();
        if (regionSurface)
            regionSurface->Release();
        if (readback)
            readback->Release();
        if (smallTextureB)
            smallTextureB->Release();
        if (smallTextureA)
            smallTextureA->Release();
        if (regionTexture)
            regionTexture->Release();
        return success;
    }

    void FrostedGlassBackdrop::CopyScreenRectDownsampled(const RECT& captureRect, float scale)
    {
        if (!m_pixels || !m_framePixels || m_width == 0 || m_height == 0)
            return;
        const int captureWidth = captureRect.right - captureRect.left;
        const int captureHeight = captureRect.bottom - captureRect.top;
        if (captureWidth <= 0 || captureHeight <= 0)
            return;
        const float inverseX = static_cast<float>(captureWidth) / static_cast<float>(m_width);
        const float inverseY = static_cast<float>(captureHeight) / static_cast<float>(m_height);
        (void)scale;

        for (unsigned int y = 0; y < m_height; ++y)
        {
            unsigned char* destination = m_pixels + static_cast<size_t>(y) * m_stride;
            int screenY = captureRect.top + static_cast<int>((static_cast<float>(y) + 0.5f) * inverseY);
            if (screenY >= captureRect.bottom)
                screenY = captureRect.bottom - 1;
            for (unsigned int x = 0; x < m_width; ++x)
            {
                int screenX = captureRect.left + static_cast<int>((static_cast<float>(x) + 0.5f) * inverseX);
                if (screenX >= captureRect.right)
                    screenX = captureRect.right - 1;
                unsigned char* pixel = destination + static_cast<size_t>(x) * 4u;
                if (screenX >= m_outputRect.left && screenX < m_outputRect.right && screenY >= m_outputRect.top &&
                    screenY < m_outputRect.bottom)
                {
                    ReadDesktopPixel(screenX - m_outputRect.left, screenY - m_outputRect.top, pixel);
                }
                else
                {
                    pixel[0] = pixel[1] = pixel[2] = 0;
                    pixel[3] = 255;
                }
            }
        }
    }

    void FrostedGlassBackdrop::BoxBlurHorizontal(const unsigned char* source, unsigned char* destination, int radius)
    {
        if (!source || !destination || m_width == 0 || m_height == 0)
            return;
        const int count = radius * 2 + 1;
        for (unsigned int y = 0; y < m_height; ++y)
        {
            const unsigned char* sourceRow = source + static_cast<size_t>(y) * m_stride;
            unsigned char* destinationRow = destination + static_cast<size_t>(y) * m_stride;
            long long b = 0, g = 0, r = 0;
            for (int k = -radius; k <= radius; ++k)
            {
                int sx = k;
                if (sx < 0)
                    sx = 0;
                if (sx >= static_cast<int>(m_width))
                    sx = static_cast<int>(m_width) - 1;
                const unsigned char* pixel = sourceRow + static_cast<size_t>(sx) * 4u;
                b += pixel[0];
                g += pixel[1];
                r += pixel[2];
            }
            for (unsigned int x = 0; x < m_width; ++x)
            {
                unsigned char* out = destinationRow + static_cast<size_t>(x) * 4u;
                out[0] = static_cast<unsigned char>(b / count);
                out[1] = static_cast<unsigned char>(g / count);
                out[2] = static_cast<unsigned char>(r / count);
                out[3] = 255;

                int removeX = static_cast<int>(x) - radius;
                int addX = static_cast<int>(x) + radius + 1;
                if (removeX < 0)
                    removeX = 0;
                if (addX >= static_cast<int>(m_width))
                    addX = static_cast<int>(m_width) - 1;
                const unsigned char* removePixel = sourceRow + static_cast<size_t>(removeX) * 4u;
                const unsigned char* addPixel = sourceRow + static_cast<size_t>(addX) * 4u;
                b += static_cast<long long>(addPixel[0]) - removePixel[0];
                g += static_cast<long long>(addPixel[1]) - removePixel[1];
                r += static_cast<long long>(addPixel[2]) - removePixel[2];
            }
        }
    }

    void FrostedGlassBackdrop::BoxBlurVertical(const unsigned char* source, unsigned char* destination, int radius)
    {
        if (!source || !destination || m_width == 0 || m_height == 0)
            return;
        const int count = radius * 2 + 1;
        for (unsigned int x = 0; x < m_width; ++x)
        {
            long long b = 0, g = 0, r = 0;
            for (int k = -radius; k <= radius; ++k)
            {
                int sy = k;
                if (sy < 0)
                    sy = 0;
                if (sy >= static_cast<int>(m_height))
                    sy = static_cast<int>(m_height) - 1;
                const unsigned char* pixel = source + static_cast<size_t>(sy) * m_stride + static_cast<size_t>(x) * 4u;
                b += pixel[0];
                g += pixel[1];
                r += pixel[2];
            }
            for (unsigned int y = 0; y < m_height; ++y)
            {
                unsigned char* out = destination + static_cast<size_t>(y) * m_stride + static_cast<size_t>(x) * 4u;
                out[0] = static_cast<unsigned char>(b / count);
                out[1] = static_cast<unsigned char>(g / count);
                out[2] = static_cast<unsigned char>(r / count);
                out[3] = 255;

                int removeY = static_cast<int>(y) - radius;
                int addY = static_cast<int>(y) + radius + 1;
                if (removeY < 0)
                    removeY = 0;
                if (addY >= static_cast<int>(m_height))
                    addY = static_cast<int>(m_height) - 1;
                const unsigned char* removePixel =
                    source + static_cast<size_t>(removeY) * m_stride + static_cast<size_t>(x) * 4u;
                const unsigned char* addPixel =
                    source + static_cast<size_t>(addY) * m_stride + static_cast<size_t>(x) * 4u;
                b += static_cast<long long>(addPixel[0]) - removePixel[0];
                g += static_cast<long long>(addPixel[1]) - removePixel[1];
                r += static_cast<long long>(addPixel[2]) - removePixel[2];
            }
        }
    }

    void FrostedGlassBackdrop::ApplyFastBoxBlur(int radius)
    {
        if (!m_pixels || m_width == 0 || m_height == 0 || radius <= 0)
            return;
        if (radius > 48)
            radius = 48;
        // Three box passes closely approximate a Gaussian while making cost independent
        // of kernel width. This is only the fallback path; normal Windows 10+ systems use
        // the GPU Gaussian effect above.
        int boxRadius = static_cast<int>(static_cast<float>(radius) * 0.58f + 0.5f);
        if (boxRadius < 1)
            boxRadius = 1;
        if (boxRadius > 32)
            boxRadius = 32;
        unsigned char* temp = new unsigned char[static_cast<size_t>(m_stride) * m_height];
        if (!temp)
            return;
        for (int pass = 0; pass < 3; ++pass)
        {
            BoxBlurHorizontal(m_pixels, temp, boxRadius);
            BoxBlurVertical(temp, m_pixels, boxRadius);
        }
        delete[] temp;
    }

    bool FrostedGlassBackdrop::Capture(const RECT& screenRect,
                                       int blurRadiusPixels,
                                       bool refreshDesktopFrame,
                                       float downsampleScale,
                                       int cacheMarginPixels,
                                       bool preferGpu)
    {
        const int viewWidth = screenRect.right - screenRect.left;
        const int viewHeight = screenRect.bottom - screenRect.top;
        if (viewWidth <= 0 || viewHeight <= 0)
            return false;
        if (downsampleScale < 0.15f)
            downsampleScale = 0.15f;
        if (downsampleScale > 1.0f)
            downsampleScale = 1.0f;
        if (!EnsureOutputForRect(screenRect))
            return false;

        if (refreshDesktopFrame || !m_haveDesktopFrame)
        {
            const unsigned int timeout = m_haveDesktopFrame ? 0u : 120u;
            if (!RefreshDesktopFrame(timeout) && !m_haveDesktopFrame)
                return false;
        }
        if (!m_haveDesktopFrame)
            return false;

        const RECT captureRect = BuildCaptureRect(screenRect, blurRadiusPixels, cacheMarginPixels);
        const int captureWidth = captureRect.right - captureRect.left;
        const int captureHeight = captureRect.bottom - captureRect.top;
        if (captureWidth <= 0 || captureHeight <= 0)
            return false;

        bool usedGpu = false;
        if (preferGpu)
            usedGpu = ApplyGpuBlur(captureRect, blurRadiusPixels, downsampleScale);

        if (!usedGpu)
        {
            if (!EnsureCpuFrame())
                return false;
            const unsigned int outputWidth = ScaledDimension(captureWidth, downsampleScale);
            const unsigned int outputHeight = ScaledDimension(captureHeight, downsampleScale);
            if (!AllocateBackdropPixels(outputWidth, outputHeight))
                return false;
            CopyScreenRectDownsampled(captureRect, downsampleScale);
            const int scaledRadius =
                LKT::Max(0, static_cast<int>(static_cast<float>(blurRadiusPixels) * downsampleScale + 0.5f));
            ApplyFastBoxBlur(scaledRadius);
        }

        m_captureRect = captureRect;
        m_scaleX = static_cast<float>(m_width) / static_cast<float>(captureWidth);
        m_scaleY = static_cast<float>(m_height) / static_cast<float>(captureHeight);
        m_lastCaptureUsedGpu = usedGpu;
        DiscardDeviceBitmap();
        return true;
    }

    bool FrostedGlassBackdrop::CanReuseFor(const RECT& screenRect) const noexcept
    {
        return HasPixels() && !::IsRectEmpty(&m_captureRect) && RectContainsRect(m_captureRect, screenRect);
    }

    bool FrostedGlassBackdrop::SourceRectFor(const RECT& screenRect, D2D1_RECT_F& sourceRect) const noexcept
    {
        if (!CanReuseFor(screenRect) || m_scaleX <= 0.0f || m_scaleY <= 0.0f)
            return false;
        sourceRect.left = static_cast<float>(screenRect.left - m_captureRect.left) * m_scaleX;
        sourceRect.top = static_cast<float>(screenRect.top - m_captureRect.top) * m_scaleY;
        sourceRect.right = static_cast<float>(screenRect.right - m_captureRect.left) * m_scaleX;
        sourceRect.bottom = static_cast<float>(screenRect.bottom - m_captureRect.top) * m_scaleY;
        if (sourceRect.left < 0.0f)
            sourceRect.left = 0.0f;
        if (sourceRect.top < 0.0f)
            sourceRect.top = 0.0f;
        if (sourceRect.right > static_cast<float>(m_width))
            sourceRect.right = static_cast<float>(m_width);
        if (sourceRect.bottom > static_cast<float>(m_height))
            sourceRect.bottom = static_cast<float>(m_height);
        return sourceRect.right > sourceRect.left && sourceRect.bottom > sourceRect.top;
    }

    bool FrostedGlassBackdrop::EnsureBitmap(ID2D1RenderTarget* target)
    {
        if (!target || !m_pixels || m_width == 0 || m_height == 0)
            return false;
        if (m_bitmap && m_bitmapTarget == target)
            return true;
        DiscardDeviceBitmap();
        const D2D1_BITMAP_PROPERTIES properties = D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
        if (FAILED(target->CreateBitmap(D2D1::SizeU(m_width, m_height), m_pixels, m_stride, properties, &m_bitmap)) ||
            !m_bitmap)
            return false;
        m_bitmapTarget = target;
        return true;
    }

    FrostedGlassWorker::~FrostedGlassWorker()
    {
        Stop();
    }

    bool FrostedGlassWorker::Start(HWND notifyWindow, UINT readyMessage)
    {
        if (m_thread)
        {
            m_notifyWindow = notifyWindow;
            m_readyMessage = readyMessage;
            return true;
        }
        if (!m_lockInitialized)
        {
            ::InitializeCriticalSection(&m_lock);
            m_lockInitialized = true;
        }
        m_notifyWindow = notifyWindow;
        m_readyMessage = readyMessage;
        m_wakeEvent = ::CreateEventW(nullptr, FALSE, FALSE, nullptr);
        m_stopEvent = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
        if (!m_wakeEvent || !m_stopEvent)
        {
            if (m_wakeEvent)
            {
                ::CloseHandle(m_wakeEvent);
                m_wakeEvent = nullptr;
            }
            if (m_stopEvent)
            {
                ::CloseHandle(m_stopEvent);
                m_stopEvent = nullptr;
            }
            return false;
        }
        DWORD threadId = 0;
        m_thread = ::CreateThread(nullptr, 0, &FrostedGlassWorker::ThreadProc, this, 0, &threadId);
        if (!m_thread)
        {
            ::CloseHandle(m_wakeEvent);
            m_wakeEvent = nullptr;
            ::CloseHandle(m_stopEvent);
            m_stopEvent = nullptr;
            return false;
        }
        ::SetThreadPriority(m_thread, THREAD_PRIORITY_BELOW_NORMAL);
        return true;
    }

    void FrostedGlassWorker::Stop() noexcept
    {
        if (m_stopEvent)
            ::SetEvent(m_stopEvent);
        if (m_wakeEvent)
            ::SetEvent(m_wakeEvent);
        if (m_thread)
        {
            ::WaitForSingleObject(m_thread, INFINITE);
            ::CloseHandle(m_thread);
            m_thread = nullptr;
        }
        if (m_wakeEvent)
        {
            ::CloseHandle(m_wakeEvent);
            m_wakeEvent = nullptr;
        }
        if (m_stopEvent)
        {
            ::CloseHandle(m_stopEvent);
            m_stopEvent = nullptr;
        }
        if (m_lockInitialized)
        {
            ::EnterCriticalSection(&m_lock);
            m_hasRequest = false;
            m_resultReady = false;
            m_notifyWindow = nullptr;
            m_readyMessage = 0;
            ::LeaveCriticalSection(&m_lock);
            ::DeleteCriticalSection(&m_lock);
            m_lockInitialized = false;
        }
        ::InterlockedExchange(&m_busy, 0);
        m_workingBackdrop.Clear();
        m_workingBackdrop.ReleaseCapturePipeline();
        m_resultBackdrop.Clear();
        m_resultBackdrop.ReleaseCapturePipeline();
    }

    long FrostedGlassWorker::Request(const FrostedGlassCaptureRequest& request) noexcept
    {
        if (!m_thread || !m_lockInitialized)
            return 0;
        const long generation = ::InterlockedIncrement(&m_generation);
        ::EnterCriticalSection(&m_lock);
        m_request = request;
        m_hasRequest = true;
        // Any previously published frame is obsolete as soon as a newer request exists.
        if (m_resultReady && m_resultGeneration != generation)
            m_resultReady = false;
        ::LeaveCriticalSection(&m_lock);
        if (m_wakeEvent)
            ::SetEvent(m_wakeEvent);
        return generation;
    }

    void FrostedGlassWorker::CancelPending() noexcept
    {
        ::InterlockedIncrement(&m_generation);
        if (!m_lockInitialized)
            return;
        ::EnterCriticalSection(&m_lock);
        m_hasRequest = false;
        m_resultReady = false;
        ::LeaveCriticalSection(&m_lock);
    }

    bool FrostedGlassWorker::ConsumeLatest(FrostedGlassBackdrop& destination, bool& interactive) noexcept
    {
        interactive = false;
        if (!m_lockInitialized)
            return false;
        bool consumed = false;
        ::EnterCriticalSection(&m_lock);
        const long currentGeneration = ::InterlockedCompareExchange(&m_generation, 0, 0);
        if (m_resultReady && m_resultGeneration == currentGeneration)
        {
            destination.SwapBackdropData(m_resultBackdrop);
            interactive = m_resultInteractive;
            m_resultReady = false;
            consumed = true;
        }
        else if (m_resultReady && m_resultGeneration != currentGeneration)
        {
            m_resultReady = false;
        }
        ::LeaveCriticalSection(&m_lock);
        return consumed;
    }

    DWORD WINAPI FrostedGlassWorker::ThreadProc(LPVOID parameter)
    {
        FrostedGlassWorker* self = static_cast<FrostedGlassWorker*>(parameter);
        if (self)
            self->Run();
        return 0;
    }

    void FrostedGlassWorker::Run()
    {
        HANDLE handles[2] = {m_stopEvent, m_wakeEvent};
        for (;;)
        {
            const DWORD waitResult = ::WaitForMultipleObjects(2, handles, FALSE, INFINITE);
            if (waitResult == WAIT_OBJECT_0)
                break;
            if (waitResult != WAIT_OBJECT_0 + 1)
                break;

            for (;;)
            {
                FrostedGlassCaptureRequest request{};
                long generation = 0;
                bool haveRequest = false;
                ::EnterCriticalSection(&m_lock);
                if (m_hasRequest)
                {
                    request = m_request;
                    generation = ::InterlockedCompareExchange(&m_generation, 0, 0);
                    m_hasRequest = false;
                    haveRequest = true;
                }
                ::LeaveCriticalSection(&m_lock);
                if (!haveRequest)
                    break;
                if (::WaitForSingleObject(m_stopEvent, 0) == WAIT_OBJECT_0)
                {
                    m_workingBackdrop.ReleaseCapturePipeline();
                    return;
                }

                ::InterlockedExchange(&m_busy, 1);
                const bool captured = m_workingBackdrop.Capture(request.screenRect,
                                                                request.blurRadiusPixels,
                                                                request.refreshDesktopFrame,
                                                                request.downsampleScale,
                                                                request.cacheMarginPixels,
                                                                request.preferGpu);
                ::InterlockedExchange(&m_busy, 0);

                HWND notifyWindow = nullptr;
                UINT readyMessage = 0;
                bool publish = false;
                bool processAgain = false;
                ::EnterCriticalSection(&m_lock);
                const long newestGeneration = ::InterlockedCompareExchange(&m_generation, 0, 0);
                if (captured && generation == newestGeneration)
                {
                    m_resultBackdrop.SwapBackdropData(m_workingBackdrop);
                    m_resultReady = true;
                    m_resultInteractive = request.interactive;
                    m_resultGeneration = generation;
                    notifyWindow = m_notifyWindow;
                    readyMessage = m_readyMessage;
                    publish = notifyWindow != nullptr && readyMessage != 0;
                }
                processAgain = m_hasRequest || generation != newestGeneration;
                ::LeaveCriticalSection(&m_lock);

                if (publish)
                    ::PostMessageW(notifyWindow, readyMessage, static_cast<WPARAM>(generation), 0);
                if (!processAgain)
                    break;
            }
        }
        // Capture/effect objects are created and last touched on this thread. Release
        // them here before the worker exits; the UI thread only owns presentation data.
        m_workingBackdrop.ReleaseCapturePipeline();
    }
}
