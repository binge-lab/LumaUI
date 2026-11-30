#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <d2d1.h>
#include <d2d1_1.h>
#include <dxgi1_2.h>
#include <d3d11.h>

namespace LUI
{
    class FrostedGlassBackdrop
    {
    public:
        FrostedGlassBackdrop() = default;
        ~FrostedGlassBackdrop();

        // Captures an expanded desktop cache around screenRect. The desktop image is
        // downsampled before blur. The preferred path uses Direct2D GaussianBlur on
        // the capture adapter's GPU; the CPU fallback uses a three-pass box blur.
        bool Capture(const RECT& screenRect,
                     int blurRadiusPixels,
                     bool refreshDesktopFrame,
                     float downsampleScale,
                     int cacheMarginPixels,
                     bool preferGpu = true);

        bool CanReuseFor(const RECT& screenRect) const noexcept;
        bool SourceRectFor(const RECT& screenRect, D2D1_RECT_F& sourceRect) const noexcept;

        bool EnsureBitmap(ID2D1RenderTarget* target);

        ID2D1Bitmap* Bitmap() const noexcept
        {
            return m_bitmap;
        }

        unsigned int Width() const noexcept
        {
            return m_width;
        }

        unsigned int Height() const noexcept
        {
            return m_height;
        }

        bool HasPixels() const noexcept
        {
            return m_pixels != nullptr && m_width > 0 && m_height > 0;
        }

        bool LastCaptureUsedGpu() const noexcept
        {
            return m_lastCaptureUsedGpu;
        }

        const RECT& CaptureScreenRect() const noexcept
        {
            return m_captureRect;
        }

        void DiscardDeviceBitmap() noexcept;
        // Releases DXGI/D3D capture resources while preserving the already blurred
        // backdrop pixels. Useful after handing ongoing capture work to a worker thread.
        void ReleaseCapturePipeline() noexcept;
        // Swaps only the presentation-ready backdrop pixels/metadata. Capture devices,
        // desktop duplication objects and effect contexts stay owned by their threads.
        void SwapBackdropData(FrostedGlassBackdrop& other) noexcept;
        void InvalidateBackdrop() noexcept;
        void Clear() noexcept;

    private:
        bool EnsureOutputForRect(const RECT& screenRect);
        bool InitializeOutput(IDXGIAdapter1* adapter, IDXGIOutput* output, const DXGI_OUTPUT_DESC& desc);
        bool RefreshDesktopFrame(unsigned int timeoutMs);
        bool EnsureCpuFrame();
        bool EnsureGpuEffectContext();

        bool AllocateFramePixels(unsigned int width, unsigned int height);
        bool AllocateBackdropPixels(unsigned int width, unsigned int height);
        void CopyScreenRectDownsampled(const RECT& captureRect, float scale);
        bool ApplyGpuBlur(const RECT& captureRect, int blurRadiusPixels, float scale);
        void ApplyFastBoxBlur(int radius);
        void BoxBlurHorizontal(const unsigned char* source, unsigned char* destination, int radius);
        void BoxBlurVertical(const unsigned char* source, unsigned char* destination, int radius);

        void ReleaseCaptureObjects() noexcept;
        void ReleaseFrameStorage() noexcept;
        void ReleaseGpuEffects() noexcept;
        void ReadDesktopPixel(int localX, int localY, unsigned char* bgra) const noexcept;
        RECT BuildCaptureRect(const RECT& screenRect, int blurRadiusPixels, int cacheMarginPixels) const noexcept;

        ID3D11Device* m_device = nullptr;
        ID3D11DeviceContext* m_context = nullptr;
        IDXGIOutputDuplication* m_duplication = nullptr;
        ID3D11Texture2D* m_desktopTexture = nullptr;
        ID3D11Texture2D* m_staging = nullptr;

        ID2D1Factory1* m_effectFactory = nullptr;
        ID2D1Device* m_effectDevice = nullptr;
        ID2D1DeviceContext* m_effectContext = nullptr;

        RECT m_outputRect{};
        DXGI_MODE_ROTATION m_rotation = DXGI_MODE_ROTATION_IDENTITY;
        unsigned int m_frameWidth = 0;
        unsigned int m_frameHeight = 0;
        unsigned int m_frameStride = 0;
        unsigned char* m_framePixels = nullptr;
        bool m_haveDesktopFrame = false;

        RECT m_captureRect{};
        float m_scaleX = 1.0f;
        float m_scaleY = 1.0f;
        bool m_lastCaptureUsedGpu = false;

        unsigned int m_width = 0;
        unsigned int m_height = 0;
        unsigned int m_stride = 0;
        unsigned char* m_pixels = nullptr;

        ID2D1Bitmap* m_bitmap = nullptr;
        ID2D1RenderTarget* m_bitmapTarget = nullptr;
    };

    struct FrostedGlassCaptureRequest
    {
        RECT screenRect{};
        int blurRadiusPixels = 0;
        bool refreshDesktopFrame = true;
        float downsampleScale = 0.25f;
        int cacheMarginPixels = 0;
        bool preferGpu = true;
        bool interactive = false;
    };

    // Single background producer for frosted-glass frames. It never renders to the
    // Window's Direct2D target. Requests replace older pending requests and results
    // are generation-checked so obsolete move/resize frames are discarded.
    class FrostedGlassWorker
    {
    public:
        FrostedGlassWorker() = default;
        ~FrostedGlassWorker();

        bool Start(HWND notifyWindow, UINT readyMessage);
        void Stop() noexcept;

        bool IsRunning() const noexcept
        {
            return m_thread != nullptr;
        }

        bool IsBusy() const noexcept
        {
            return ::InterlockedCompareExchange(&m_busy, 0, 0) != 0;
        }

        long Request(const FrostedGlassCaptureRequest& request) noexcept;
        void CancelPending() noexcept;
        bool ConsumeLatest(FrostedGlassBackdrop& destination, bool& interactive) noexcept;

    private:
        static DWORD WINAPI ThreadProc(LPVOID parameter);
        void Run();

        HANDLE m_thread = nullptr;
        HANDLE m_wakeEvent = nullptr;
        HANDLE m_stopEvent = nullptr;
        CRITICAL_SECTION m_lock{};
        bool m_lockInitialized = false;
        HWND m_notifyWindow = nullptr;
        UINT m_readyMessage = 0;

        FrostedGlassCaptureRequest m_request{};
        volatile LONG m_generation = 0;
        mutable volatile LONG m_busy = 0;
        bool m_hasRequest = false;

        FrostedGlassBackdrop m_workingBackdrop;
        FrostedGlassBackdrop m_resultBackdrop;
        bool m_resultReady = false;
        bool m_resultInteractive = false;
        long m_resultGeneration = 0;
    };

}
