#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/String.h>

struct IWICBitmapSource;
struct ID2D1Bitmap;
struct ID2D1RenderTarget;

namespace LUI
{
    enum class ImageStretch
    {
        None,
        Fill,
        Uniform,
        UniformToFill
    };

    enum class ImageAlignmentX
    {
        Left,
        Center,
        Right
    };
    enum class ImageAlignmentY
    {
        Top,
        Center,
        Bottom
    };
    enum class ImageInterpolation
    {
        NearestNeighbor,
        Linear
    };

    // Native WIC + Direct2D image control. The decoded WIC source is device-independent;
    // the Direct2D bitmap is recreated automatically when the render target changes.
    class ImageControl final : public Control
    {
    public:
        // A deferred res:// or relative source may resolve only after attachment.
        bool IsSourceLoaded() const noexcept
        {
            return m_wicSource != nullptr;
        }
        ImageControl();
        ~ImageControl() override;

        bool SetSource(const LKT::String& source);

        bool SetSource(const wchar_t* source)
        {
            return SetSource(LKT::String(source));
        }

        const LKT::String& Source() const noexcept
        {
            return m_source;
        }

        bool IsLoaded() const noexcept
        {
            return m_wicSource != nullptr;
        }

        unsigned int PixelWidth() const noexcept
        {
            return m_pixelWidth;
        }

        unsigned int PixelHeight() const noexcept
        {
            return m_pixelHeight;
        }

        void ClearSource();
        void AttachToWindow(Window* window) override;

        void SetStretch(ImageStretch value) noexcept
        {
            if (CheckAccess())
            {
                m_stretch = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        ImageStretch Stretch() const noexcept
        {
            return m_stretch;
        }

        void SetImageAlignmentX(ImageAlignmentX value) noexcept
        {
            if (CheckAccess())
            {
                m_alignmentX = value;
                InvalidateVisual();
            }
        }

        void SetImageAlignmentY(ImageAlignmentY value) noexcept
        {
            if (CheckAccess())
            {
                m_alignmentY = value;
                InvalidateVisual();
            }
        }

        ImageAlignmentX GetImageAlignmentX() const noexcept
        {
            return m_alignmentX;
        }

        ImageAlignmentY GetImageAlignmentY() const noexcept
        {
            return m_alignmentY;
        }

        void SetInterpolation(ImageInterpolation value) noexcept
        {
            if (CheckAccess())
            {
                m_interpolation = value;
                InvalidateVisual();
            }
        }

        ImageInterpolation Interpolation() const noexcept
        {
            return m_interpolation;
        }

        void SetImageOpacity(float value) noexcept
        {
            if (CheckAccess())
            {
                m_imageOpacity = value < 0.0f ? 0.0f : (value > 1.0f ? 1.0f : value);
                InvalidateVisual();
            }
        }

        float ImageOpacity() const noexcept
        {
            return m_imageOpacity;
        }

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        bool DecodeSource(const LKT::String& source);
        bool DecodeBytes(const unsigned char* data, LKT::usize size);
        bool DecodeResourceUri(const LKT::String& source);
        bool EnsureDeviceBitmap(RenderContext& context);
        void ReleaseDeviceBitmap() noexcept;
        Rect CalculateImageRect() const noexcept;

        LKT::String m_source;
        IWICBitmapSource* m_wicSource = nullptr;
        ID2D1Bitmap* m_bitmap = nullptr;
        ID2D1RenderTarget* m_bitmapTarget = nullptr;
        unsigned int m_pixelWidth = 0;
        unsigned int m_pixelHeight = 0;
        ImageStretch m_stretch = ImageStretch::Uniform;
        ImageAlignmentX m_alignmentX = ImageAlignmentX::Center;
        ImageAlignmentY m_alignmentY = ImageAlignmentY::Center;
        ImageInterpolation m_interpolation = ImageInterpolation::Linear;
        float m_imageOpacity = 1.0f;
    };
}
