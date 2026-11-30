#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Text/StringArray.h>
#include <LumaKit/Collections/PointerArray.h>

struct ID2D1PathGeometry;

namespace LUI
{
    enum class MapAdministrativeLevel
    {
        Country = 0,
        Province = 1,
        City = 2,
        County = 3,
        Town = 4,
        Custom = 5
    };

    class Map;

    class MapRegion final
    {
    public:
        MapRegion(const LKT::String& id, const LKT::String& name);
        ~MapRegion();

        const LKT::String& Id() const noexcept
        {
            return m_id;
        }

        const LKT::String& Name() const noexcept
        {
            return m_name;
        }

        const LKT::String& ChildLayerId() const noexcept
        {
            return m_childLayerId;
        }

        void SetChildLayerId(const LKT::String& value)
        {
            m_childLayerId = value;
        }

        void SetFillColor(const Color& value) noexcept
        {
            m_fill = value;
            m_fillExplicit = true;
        }

        bool HasExplicitFill() const noexcept
        {
            return m_fillExplicit;
        }

        const Color& FillColor() const noexcept
        {
            return m_fill;
        }

        // One administrative unit may consist of multiple SVG fragments/islands.
        // Fragments are stitched logically into one hover/click region.
        bool AddSvgPath(const LKT::String& pathData);

        bool AddSvgPath(const wchar_t* pathData)
        {
            return AddSvgPath(LKT::String(pathData));
        }

        LKT::usize PathCount() const noexcept
        {
            return m_paths.Count();
        }

    private:
        friend class Map;
        LKT::String m_id;
        LKT::String m_name;
        LKT::String m_childLayerId;
        LKT::PointerArray m_paths;
        Color m_fill = Color::Transparent();
        bool m_fillExplicit = false;
        Rect m_logicalBounds{};
        bool m_boundsValid = false;
    };

    class MapAnchor final
    {
    public:
        MapAnchor(const LKT::String& name, float x, float y) : m_name(name), m_x(x), m_y(y)
        {
        }

        const LKT::String& Name() const noexcept
        {
            return m_name;
        }

        float X() const noexcept
        {
            return m_x;
        }

        float Y() const noexcept
        {
            return m_y;
        }

        void SetIcon(const LKT::String& value)
        {
            m_icon = value;
        }

        const LKT::String& IconName() const noexcept
        {
            return m_icon;
        }

        void SetDescription(const LKT::String& value)
        {
            m_description = value;
        }

        const LKT::String& Description() const noexcept
        {
            return m_description;
        }

        void SetColor(const Color& value) noexcept
        {
            m_color = value;
            m_colorExplicit = true;
        }

        const Color& ColorValue() const noexcept
        {
            return m_color;
        }

        bool HasExplicitColor() const noexcept
        {
            return m_colorExplicit;
        }

        void SetMinimumZoom(float value) noexcept
        {
            m_minimumZoom = value < 0.1f ? 0.1f : value;
        }

        float MinimumZoom() const noexcept
        {
            return m_minimumZoom;
        }

    private:
        LKT::String m_name;
        LKT::String m_description;
        LKT::String m_icon = L"Location";
        float m_x = 0.0f;
        float m_y = 0.0f;
        float m_minimumZoom = 1.0f;
        Color m_color = Color::FromRgb(239, 68, 68);
        bool m_colorExplicit = false;
    };

    class MapLayer final
    {
    public:
        MapLayer(const LKT::String& id,
                 const LKT::String& title,
                 MapAdministrativeLevel level,
                 float viewBoxWidth,
                 float viewBoxHeight);
        ~MapLayer();

        const LKT::String& Id() const noexcept
        {
            return m_id;
        }

        const LKT::String& Title() const noexcept
        {
            return m_title;
        }

        MapAdministrativeLevel Level() const noexcept
        {
            return m_level;
        }

        float ViewBoxWidth() const noexcept
        {
            return m_viewBoxWidth;
        }

        float ViewBoxHeight() const noexcept
        {
            return m_viewBoxHeight;
        }

        LKT::usize RegionCount() const noexcept
        {
            return m_regions.Count();
        }

        MapRegion* RegionAt(LKT::usize index) const noexcept
        {
            return static_cast<MapRegion*>(m_regions.At(index));
        }

        LKT::usize AnchorCount() const noexcept
        {
            return m_anchors.Count();
        }

        MapAnchor* AnchorAt(LKT::usize index) const noexcept
        {
            return static_cast<MapAnchor*>(m_anchors.At(index));
        }

        MapRegion* AddRegion(const LKT::String& id, const LKT::String& name);
        MapAnchor* AddAnchor(const LKT::String& name, float x, float y);
        // Optional SVG mask for clipping all region fragments in this layer.
        void SetClipSvgPath(const LKT::String& pathData);

        void SetClipSvgPath(const wchar_t* pathData)
        {
            SetClipSvgPath(LKT::String(pathData));
        }

        const LKT::String& ClipSvgPath() const noexcept
        {
            return m_clipSvgPath;
        }

    private:
        friend class Map;
        LKT::String m_id;
        LKT::String m_title;
        MapAdministrativeLevel m_level = MapAdministrativeLevel::Custom;
        float m_viewBoxWidth = 1000.0f;
        float m_viewBoxHeight = 600.0f;
        LKT::PointerArray m_regions;
        LKT::PointerArray m_anchors;
        LKT::String m_clipSvgPath;
        ID2D1PathGeometry* m_clipGeometry = nullptr;
    };

    class Map final : public Control
    {
    public:
        typedef void (*RegionEventHandler)(Map& sender, MapRegion* region, void* context);
        typedef void (*AnchorEventHandler)(Map& sender, MapAnchor* anchor, void* context);
        typedef void (*LayerChangedHandler)(Map& sender, MapLayer* layer, void* context);

        Map();
        ~Map() override;

        MapLayer* AddLayer(const LKT::String& id,
                           const LKT::String& title,
                           MapAdministrativeLevel level,
                           float viewBoxWidth,
                           float viewBoxHeight);
        MapLayer* LayerById(const LKT::String& id) const noexcept;
        MapLayer* CurrentLayer() const noexcept;
        bool SetRootLayer(const LKT::String& id);
        bool NavigateToLayer(const LKT::String& id, bool pushHistory = true);
        bool NavigateUp();

        bool CanNavigateUp() const noexcept
        {
            return !m_history.IsEmpty();
        }

        void SetZoom(float value, Point aroundScreenPoint = {});

        float Zoom() const noexcept
        {
            return m_zoom;
        }

        void SetMinimumZoom(float value) noexcept
        {
            m_minZoom = value < 0.1f ? 0.1f : value;
            if (m_maxZoom < m_minZoom)
                m_maxZoom = m_minZoom;
        }

        void SetMaximumZoom(float value) noexcept
        {
            m_maxZoom = value < m_minZoom ? m_minZoom : value;
        }

        void SetDrillZoomThreshold(float value) noexcept
        {
            m_drillZoomThreshold = value < 1.2f ? 1.2f : value;
        }

        void SetWheelZoomFactor(float value) noexcept
        {
            m_wheelZoomFactor = value < 1.01f ? 1.01f : value;
        }

        void SetShowLabels(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showLabels = value;
                InvalidateVisual();
            }
        }

        void SetShowAnchors(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showAnchors = value;
                InvalidateVisual();
            }
        }

        void SetShowBreadcrumb(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showBreadcrumb = value;
                InvalidateVisual();
            }
        }

        void ResetView();

        void SetRegionHoveredHandler(RegionEventHandler handler, void* context = nullptr) noexcept
        {
            m_regionHovered = handler;
            m_regionHoveredContext = context;
        }

        void SetRegionInvokedHandler(RegionEventHandler handler, void* context = nullptr) noexcept
        {
            m_regionInvoked = handler;
            m_regionInvokedContext = context;
        }

        void SetAnchorHoveredHandler(AnchorEventHandler handler, void* context = nullptr) noexcept
        {
            m_anchorHovered = handler;
            m_anchorHoveredContext = context;
        }

        void SetAnchorInvokedHandler(AnchorEventHandler handler, void* context = nullptr) noexcept
        {
            m_anchorInvoked = handler;
            m_anchorInvokedContext = context;
        }

        void SetLayerChangedHandler(LayerChangedHandler handler, void* context = nullptr) noexcept
        {
            m_layerChanged = handler;
            m_layerChangedContext = context;
        }

        MapRegion* HoveredRegion() const noexcept;
        MapAnchor* HoveredAnchor() const noexcept;
        void OnPointerWithinChanged(bool value) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        void ClearLayers();
        void ResetCurrentView();
        float CurrentBaseScale() const noexcept;
        float CurrentScale() const noexcept;
        Point ScreenToLogical(Point point) const noexcept;
        Point LogicalToScreen(Point point) const noexcept;
        int RegionAtScreenPoint(Point point) const noexcept;
        int AnchorAtScreenPoint(Point point) const noexcept;
        bool LayerContainsLogicalPoint(const MapLayer& layer, Point point) const noexcept;
        void UpdateHover(Point point);
        bool DrillRegion(int index);
        void EnsureLayerGeometry(MapLayer& layer, RenderContext& context);
        Color RegionColor(const MapRegion& region, int index) const noexcept;
        Rect BackButtonRect() const noexcept;
        void ConstrainCenter() noexcept;

        LKT::PointerArray m_layers;
        LKT::String m_rootLayerId;
        LKT::String m_currentLayerId;
        LKT::StringArray m_history;
        float m_zoom = 1.0f;
        float m_minZoom = 1.0f;
        float m_maxZoom = 4.5f;
        float m_drillZoomThreshold = 3.0f;
        float m_wheelZoomFactor = 1.22f;
        float m_centerX = 0.0f;
        float m_centerY = 0.0f;
        int m_hoverRegion = -1;
        int m_pressedRegion = -1;
        int m_hoverAnchor = -1;
        int m_pressedAnchor = -1;
        bool m_dragging = false;
        bool m_dragMoved = false;
        Point m_dragStartScreen{};
        Point m_dragLastScreen{};
        bool m_showLabels = true;
        bool m_showAnchors = true;
        bool m_showBreadcrumb = true;
        RegionEventHandler m_regionHovered = nullptr;
        void* m_regionHoveredContext = nullptr;
        RegionEventHandler m_regionInvoked = nullptr;
        void* m_regionInvokedContext = nullptr;
        AnchorEventHandler m_anchorHovered = nullptr;
        void* m_anchorHoveredContext = nullptr;
        AnchorEventHandler m_anchorInvoked = nullptr;
        void* m_anchorInvokedContext = nullptr;
        LayerChangedHandler m_layerChanged = nullptr;
        void* m_layerChangedContext = nullptr;
    };
}
