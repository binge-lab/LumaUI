#pragma once

#include <LumaUI/Graphics/Geometry.h>
#include <LumaUI/Graphics/Color.h>
#include <LumaUI/Graphics/Brush.h>
#include <LumaUI/Graphics/StrokeStyle.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>
#include <d2d1.h>
#include <dwrite.h>

namespace LUI
{
    struct TextFlowMetrics
    {
        Size size{};
        Point trailing{};
        float lastLineHeight = 0.0f;
        unsigned int lineCount = 0;
    };

    class RenderContext final
    {
    public:
        RenderContext(ID2D1RenderTarget* target,
                      IDWriteFactory* dwriteFactory,
                      unsigned long long renderPassId = 0) noexcept;
        ~RenderContext();
        // Set the root culling viewport before pushing any nested clip/transform.
        // Hosts drawing an isolated scene with preexisting target transforms use
        // local scene coordinates rather than the render target's pixel extent.
        void SetCullViewport(const Rect& bounds) noexcept
        {
            m_cullBounds = bounds;
            m_hasCullBounds = true;
        }


        void FillRectangle(const Rect& rect, const Color& color);
        void FillRectangle(const Rect& rect, const Brush& brush);
        void FillRoundedRectangle(const Rect& rect, float radius, const Color& color);
        void FillRoundedRectangle(const Rect& rect, float radius, const Brush& brush);
        void DrawRectangle(const Rect& rect,
                           const Color& color,
                           float strokeWidth = 1.0f,
                           StrokeStyle strokeStyle = StrokeStyle::Solid);
        void DrawRoundedRectangle(const Rect& rect,
                                  float radius,
                                  const Color& color,
                                  float strokeWidth = 1.0f,
                                  StrokeStyle strokeStyle = StrokeStyle::Solid);
        void DrawLine(Point start,
                      Point end,
                      const Color& color,
                      float strokeWidth = 1.0f,
                      StrokeStyle strokeStyle = StrokeStyle::Solid);
        void DrawBorderBeam(const Rect& rect,
                            float radius,
                            const Color& color,
                            const Color& tailColor,
                            float lineWidth,
                            float beamLength,
                            float progress);
        // Draw an SVG path-data string (the contents of a path element's d attribute).
        // Supported commands: M/m, L/l, H/h, V/v, C/c, S/s, Q/q, T/t, A/a and Z/z.
        // Coordinates are scaled from viewBox space into rect; color is always supplied at runtime.
        bool DrawSvgPath(const wchar_t* pathData,
                         const Rect& rect,
                         float viewBoxWidth,
                         float viewBoxHeight,
                         const Color& color,
                         float strokeWidth = 1.8f,
                         bool filled = false,
                         float rotationDegrees = 0.0f);
        // Geometry primitives shared by clipping, hit-testing and complex vector controls.
        // Returned COM geometry is owned by the caller and must be Release()'d.
        ID2D1PathGeometry* CreateSvgPathGeometry(const wchar_t* pathData,
                                                 const Rect& rect,
                                                 float viewBoxWidth,
                                                 float viewBoxHeight,
                                                 bool filled = true,
                                                 float rotationDegrees = 0.0f) const;
        ID2D1Geometry* CreateRoundedGeometry(const Rect& rect, float radius) const;
        void FillGeometry(ID2D1Geometry* geometry, const Rect& brushBounds, const Color& color);
        void FillGeometry(ID2D1Geometry* geometry, const Rect& brushBounds, const Brush& brush);
        void DrawGeometry(ID2D1Geometry* geometry,
                          const Color& color,
                          float strokeWidth = 1.0f,
                          StrokeStyle strokeStyle = StrokeStyle::Solid);
        bool GeometryContainsPoint(ID2D1Geometry* geometry, Point point) const noexcept;
        void DrawText(const LKT::String& text,
                      const Rect& rect,
                      float fontSize,
                      const Color& color,
                      DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_LEADING,
                      DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment = DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
        void DrawTextEx(const LKT::String& text,
                        const Rect& rect,
                        float fontSize,
                        const Color& color,
                        bool wrap,
                        DWRITE_TEXT_ALIGNMENT alignment = DWRITE_TEXT_ALIGNMENT_LEADING,
                        DWRITE_PARAGRAPH_ALIGNMENT paragraphAlignment = DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
        Size MeasureText(const LKT::String& text,
                         float fontSize,
                         float maxWidth = 100000.0f,
                         float maxHeight = 100000.0f,
                         bool wrap = false) const;

        TextFlowMetrics MeasureTextFlow(const LKT::String& text, float fontSize, float maxWidth, bool wrap) const;
        bool HitTestTextPoint(const LKT::String& text,
                              float fontSize,
                              const Rect& rect,
                              Point point,
                              bool wrap,
                              LKT::usize& textPosition,
                              bool& trailing) const;
        bool HitTestTextPosition(const LKT::String& text,
                                 float fontSize,
                                 const Rect& rect,
                                 LKT::usize textPosition,
                                 bool trailing,
                                 bool wrap,
                                 Rect& caretRect) const;
        void DrawTextSelection(const LKT::String& text,
                               float fontSize,
                               const Rect& rect,
                               LKT::usize selectionStart,
                               LKT::usize selectionLength,
                               bool wrap,
                               const Color& color);

        void PushClip(const Rect& rect);
        void PopClip();
        // Geometric rounded clip for controls whose child/virtual content must not bleed through rounded corners.
        void PushRoundedClip(const Rect& rect, float radius);
        void PopRoundedClip();
        // Push an arbitrary Direct2D geometry as a geometric mask. The geometry is AddRef'd
        // for the duration of the clip state; callers keep ownership of their cache.
        void PushGeometryClip(ID2D1Geometry* geometry, const Rect& contentBounds);
        void PopGeometryClip();
        void PushTransform(const D2D1_MATRIX_3X2_F& transform);
        void PopTransform();
        void PushOpacity(const Rect& rect, float opacity);
        void PopOpacity();

        ID2D1RenderTarget* NativeTarget() const noexcept
        {
            return m_target;
        }

        IDWriteFactory* DWriteFactory() const noexcept
        {
            return m_dwriteFactory;
        }

        unsigned long long RenderPassId() const noexcept
        {
            return m_renderPassId;
        }

        bool IsRectVisible(const Rect& rect, float inflate = 0.0f) const noexcept;

    private:
        ID2D1RenderTarget* m_target = nullptr;
        IDWriteFactory* m_dwriteFactory = nullptr;
        LKT::PointerArray m_opacityLayers;
        LKT::PointerArray m_roundedClipStates;
        LKT::PointerArray m_transformStates;
        LKT::PointerArray m_cullStates;
        Rect m_cullBounds{};
        bool m_hasCullBounds = false;
        unsigned long long m_renderPassId = 0;
        void PushCullBounds(const Rect& rect);
        void PopCullBounds();
    };
}
