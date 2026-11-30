#include <LumaUI/UI/Map.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <d2d1helper.h>
#include <Windows.h>

namespace
{
    struct MapPathData
    {
        LKT::String data;
        ID2D1PathGeometry* geometry = nullptr;
        LUI::Rect bounds{};
        bool boundsValid = false;

        ~MapPathData()
        {
            if (geometry)
                geometry->Release();
            geometry = nullptr;
        }
    };

    LUI::Rect UnionRect(const LUI::Rect& a, const LUI::Rect& b, bool aValid) noexcept
    {
        if (!aValid)
            return b;
        const float left = LKT::Min(a.x, b.x), top = LKT::Min(a.y, b.y);
        const float right = LKT::Max(a.x + a.width, b.x + b.width), bottom = LKT::Max(a.y + a.height, b.y + b.height);
        return {left, top, right - left, bottom - top};
    }

    bool SameText(const LKT::String& a, const LKT::String& b) noexcept
    {
        return a == b;
    }
}

namespace LUI
{
    MapRegion::MapRegion(const LKT::String& id, const LKT::String& name) : m_id(id), m_name(name)
    {
    }

    MapRegion::~MapRegion()
    {
        for (LKT::usize i = 0; i < m_paths.Count(); ++i)
            delete static_cast<MapPathData*>(m_paths.At(i));
        m_paths.Clear();
    }

    bool MapRegion::AddSvgPath(const LKT::String& pathData)
    {
        if (pathData.IsEmpty())
            return false;
        MapPathData* path = new MapPathData();
        if (!path)
            return false;
        path->data = pathData;
        if (!m_paths.Add(path))
        {
            delete path;
            return false;
        }
        m_boundsValid = false;
        return true;
    }

    MapLayer::MapLayer(const LKT::String& id,
                       const LKT::String& title,
                       MapAdministrativeLevel level,
                       float viewBoxWidth,
                       float viewBoxHeight)
        : m_id(id), m_title(title), m_level(level), m_viewBoxWidth(viewBoxWidth > 1.0f ? viewBoxWidth : 1.0f),
          m_viewBoxHeight(viewBoxHeight > 1.0f ? viewBoxHeight : 1.0f)
    {
    }

    MapLayer::~MapLayer()
    {
        if (m_clipGeometry)
        {
            m_clipGeometry->Release();
            m_clipGeometry = nullptr;
        }
        for (LKT::usize i = 0; i < m_regions.Count(); ++i)
            delete static_cast<MapRegion*>(m_regions.At(i));
        for (LKT::usize i = 0; i < m_anchors.Count(); ++i)
            delete static_cast<MapAnchor*>(m_anchors.At(i));
        m_regions.Clear();
        m_anchors.Clear();
    }

    MapRegion* MapLayer::AddRegion(const LKT::String& id, const LKT::String& name)
    {
        MapRegion* region = new MapRegion(id, name);
        if (!region || !m_regions.Add(region))
        {
            delete region;
            return nullptr;
        }
        return region;
    }

    MapAnchor* MapLayer::AddAnchor(const LKT::String& name, float x, float y)
    {
        MapAnchor* anchor = new MapAnchor(name, x, y);
        if (!anchor || !m_anchors.Add(anchor))
        {
            delete anchor;
            return nullptr;
        }
        return anchor;
    }

    void MapLayer::SetClipSvgPath(const LKT::String& pathData)
    {
        if (m_clipGeometry)
        {
            m_clipGeometry->Release();
            m_clipGeometry = nullptr;
        }
        m_clipSvgPath = pathData;
    }

    Map::Map()
    {
        SetFocusable(true);
        SetCornerRadius(10.0f);
        SetClipToBounds(true);
        SetBorderEnabled(true);
        SetBorderThickness(1.0f);
    }

    Map::~Map()
    {
        ClearLayers();
    }

    void Map::ClearLayers()
    {
        for (LKT::usize i = 0; i < m_layers.Count(); ++i)
            delete static_cast<MapLayer*>(m_layers.At(i));
        m_layers.Clear();
        m_history.Clear();
        m_rootLayerId.Clear();
        m_currentLayerId.Clear();
        m_hoverRegion = -1;
        m_hoverAnchor = -1;
    }

    MapLayer* Map::AddLayer(const LKT::String& id,
                            const LKT::String& title,
                            MapAdministrativeLevel level,
                            float viewBoxWidth,
                            float viewBoxHeight)
    {
        if (!CheckAccess() || id.IsEmpty() || LayerById(id))
            return nullptr;
        MapLayer* layer = new MapLayer(id, title, level, viewBoxWidth, viewBoxHeight);
        if (!layer || !m_layers.Add(layer))
        {
            delete layer;
            return nullptr;
        }
        if (m_rootLayerId.IsEmpty())
        {
            m_rootLayerId = id;
            m_currentLayerId = id;
            ResetCurrentView();
        }
        InvalidateVisual();
        return layer;
    }

    MapLayer* Map::LayerById(const LKT::String& id) const noexcept
    {
        for (LKT::usize i = 0; i < m_layers.Count(); ++i)
        {
            MapLayer* layer = static_cast<MapLayer*>(m_layers.At(i));
            if (layer && SameText(layer->Id(), id))
                return layer;
        }
        return nullptr;
    }

    MapLayer* Map::CurrentLayer() const noexcept
    {
        return LayerById(m_currentLayerId);
    }

    bool Map::SetRootLayer(const LKT::String& id)
    {
        if (!CheckAccess() || !LayerById(id))
            return false;
        m_rootLayerId = id;
        m_history.Clear();
        m_currentLayerId = id;
        m_hoverRegion = -1;
        m_pressedRegion = -1;
        m_hoverAnchor = -1;
        m_pressedAnchor = -1;
        ResetCurrentView();
        InvalidateVisual();
        return true;
    }

    bool Map::NavigateToLayer(const LKT::String& id, bool pushHistory)
    {
        if (!CheckAccess() || id.IsEmpty() || SameText(id, m_currentLayerId) || !LayerById(id))
            return false;
        if (pushHistory && !m_currentLayerId.IsEmpty())
            m_history.Add(m_currentLayerId);
        m_currentLayerId = id;
        m_hoverRegion = -1;
        m_pressedRegion = -1;
        m_hoverAnchor = -1;
        m_pressedAnchor = -1;
        ResetCurrentView();
        InvalidateVisual();
        if (m_layerChanged)
        {
            MapLayer* l = CurrentLayer();
            m_layerChanged(*this, l, m_layerChangedContext);
        }
        return true;
    }

    bool Map::NavigateUp()
    {
        if (!CheckAccess() || m_history.IsEmpty())
            return false;
        const LKT::usize index = m_history.Count() - 1;
        LKT::String id = m_history[index];
        m_history.RemoveAt(index);
        m_currentLayerId = id;
        m_hoverRegion = -1;
        m_pressedRegion = -1;
        m_hoverAnchor = -1;
        m_pressedAnchor = -1;
        ResetCurrentView();
        InvalidateVisual();
        if (m_layerChanged)
        {
            MapLayer* l = CurrentLayer();
            m_layerChanged(*this, l, m_layerChangedContext);
        }
        return true;
    }

    void Map::ResetCurrentView()
    {
        MapLayer* layer = CurrentLayer();
        m_zoom = 1.0f;
        if (layer)
        {
            m_centerX = layer->ViewBoxWidth() * 0.5f;
            m_centerY = layer->ViewBoxHeight() * 0.5f;
        }
        else
        {
            m_centerX = m_centerY = 0.0f;
        }
    }

    void Map::ResetView()
    {
        if (CheckAccess())
        {
            ResetCurrentView();
            InvalidateVisual();
        }
    }

    float Map::CurrentBaseScale() const noexcept
    {
        MapLayer* layer = CurrentLayer();
        if (!layer || Bounds().width <= 0.0f || Bounds().height <= 0.0f)
            return 1.0f;
        return LKT::Min(Bounds().width / layer->ViewBoxWidth(), Bounds().height / layer->ViewBoxHeight());
    }

    float Map::CurrentScale() const noexcept
    {
        return LKT::Max(0.0001f, CurrentBaseScale() * m_zoom);
    }

    Point Map::ScreenToLogical(Point point) const noexcept
    {
        const float scale = CurrentScale();
        const float cx = Bounds().x + Bounds().width * 0.5f, cy = Bounds().y + Bounds().height * 0.5f;
        return {m_centerX + (point.x - cx) / scale, m_centerY + (point.y - cy) / scale};
    }

    Point Map::LogicalToScreen(Point point) const noexcept
    {
        const float scale = CurrentScale();
        const float cx = Bounds().x + Bounds().width * 0.5f, cy = Bounds().y + Bounds().height * 0.5f;
        return {cx + (point.x - m_centerX) * scale, cy + (point.y - m_centerY) * scale};
    }

    void Map::ConstrainCenter() noexcept
    {
        MapLayer* layer = CurrentLayer();
        if (!layer)
            return;
        const float scale = CurrentScale();
        if (scale <= 0.0f)
            return;
        const float halfW = Bounds().width / (2.0f * scale), halfH = Bounds().height / (2.0f * scale);
        if (halfW * 2.0f >= layer->ViewBoxWidth())
            m_centerX = layer->ViewBoxWidth() * 0.5f;
        else
            m_centerX = LKT::Clamp(m_centerX, halfW, layer->ViewBoxWidth() - halfW);
        if (halfH * 2.0f >= layer->ViewBoxHeight())
            m_centerY = layer->ViewBoxHeight() * 0.5f;
        else
            m_centerY = LKT::Clamp(m_centerY, halfH, layer->ViewBoxHeight() - halfH);
    }

    void Map::SetZoom(float value, Point aroundScreenPoint)
    {
        if (!CheckAccess())
            return;
        if (aroundScreenPoint.x == 0.0f && aroundScreenPoint.y == 0.0f)
            aroundScreenPoint = {Bounds().x + Bounds().width * 0.5f, Bounds().y + Bounds().height * 0.5f};
        const Point logical = ScreenToLogical(aroundScreenPoint);
        const float next = LKT::Clamp(value, m_minZoom, m_maxZoom);
        if (next == m_zoom)
            return;
        m_zoom = next;
        const float scale = CurrentScale();
        const float cx = Bounds().x + Bounds().width * 0.5f, cy = Bounds().y + Bounds().height * 0.5f;
        m_centerX = logical.x - (aroundScreenPoint.x - cx) / scale;
        m_centerY = logical.y - (aroundScreenPoint.y - cy) / scale;
        ConstrainCenter();
        InvalidateVisual();
    }

    void Map::EnsureLayerGeometry(MapLayer& layer, RenderContext& context)
    {
        if (!layer.m_clipSvgPath.IsEmpty() && !layer.m_clipGeometry)
            layer.m_clipGeometry = context.CreateSvgPathGeometry(layer.m_clipSvgPath.CStr(),
                                                                 {0, 0, layer.ViewBoxWidth(), layer.ViewBoxHeight()},
                                                                 layer.ViewBoxWidth(),
                                                                 layer.ViewBoxHeight(),
                                                                 true,
                                                                 0.0f);
        for (LKT::usize ri = 0; ri < layer.RegionCount(); ++ri)
        {
            MapRegion* region = layer.RegionAt(ri);
            if (!region)
                continue;
            bool boundsValid = false;
            Rect total{};
            for (LKT::usize pi = 0; pi < region->m_paths.Count(); ++pi)
            {
                MapPathData* path = static_cast<MapPathData*>(region->m_paths.At(pi));
                if (!path)
                    continue;
                if (!path->geometry)
                    path->geometry = context.CreateSvgPathGeometry(path->data.CStr(),
                                                                   {0, 0, layer.ViewBoxWidth(), layer.ViewBoxHeight()},
                                                                   layer.ViewBoxWidth(),
                                                                   layer.ViewBoxHeight(),
                                                                   true,
                                                                   0.0f);
                if (path->geometry && !path->boundsValid)
                {
                    D2D1_RECT_F native{};
                    if (SUCCEEDED(path->geometry->GetBounds(nullptr, &native)))
                    {
                        path->bounds = {
                            native.left, native.top, native.right - native.left, native.bottom - native.top};
                        path->boundsValid = true;
                    }
                }
                if (path->boundsValid)
                {
                    total = UnionRect(total, path->bounds, boundsValid);
                    boundsValid = true;
                }
            }
            region->m_logicalBounds = total;
            region->m_boundsValid = boundsValid;
        }
    }

    bool Map::LayerContainsLogicalPoint(const MapLayer& layer, Point point) const noexcept
    {
        if (!layer.m_clipGeometry)
            return true;
        BOOL contains = FALSE;
        return SUCCEEDED(
                   layer.m_clipGeometry->FillContainsPoint(D2D1::Point2F(point.x, point.y), nullptr, &contains)) &&
               contains != FALSE;
    }

    int Map::RegionAtScreenPoint(Point point) const noexcept
    {
        MapLayer* layer = CurrentLayer();
        if (!layer || !Bounds().Contains(point))
            return -1;
        const Point logical = ScreenToLogical(point);
        if (!LayerContainsLogicalPoint(*layer, logical))
            return -1;
        for (int ri = static_cast<int>(layer->RegionCount()) - 1; ri >= 0; --ri)
        {
            MapRegion* region = layer->RegionAt(static_cast<LKT::usize>(ri));
            if (!region)
                continue;
            if (region->m_boundsValid && !region->m_logicalBounds.Contains(logical))
                continue;
            for (LKT::usize pi = 0; pi < region->m_paths.Count(); ++pi)
            {
                MapPathData* path = static_cast<MapPathData*>(region->m_paths.At(pi));
                if (!path || !path->geometry)
                    continue;
                BOOL contains = FALSE;
                if (SUCCEEDED(
                        path->geometry->FillContainsPoint(D2D1::Point2F(logical.x, logical.y), nullptr, &contains)) &&
                    contains)
                    return ri;
            }
        }
        return -1;
    }

    int Map::AnchorAtScreenPoint(Point point) const noexcept
    {
        MapLayer* layer = CurrentLayer();
        if (!layer || !Bounds().Contains(point))
            return -1;
        for (int i = static_cast<int>(layer->AnchorCount()) - 1; i >= 0; --i)
        {
            MapAnchor* anchor = layer->AnchorAt(static_cast<LKT::usize>(i));
            if (!anchor || m_zoom < anchor->MinimumZoom())
                continue;
            const Point p = LogicalToScreen({anchor->X(), anchor->Y()});
            Rect hit{p.x - 10.0f, p.y - 19.0f, 170.0f, 24.0f};
            if (hit.Contains(point))
                return i;
        }
        return -1;
    }

    void Map::UpdateHover(Point point)
    {
        const int nextAnchor = AnchorAtScreenPoint(point);
        const int nextRegion = nextAnchor >= 0 ? -1 : RegionAtScreenPoint(point);
        if (nextRegion == m_hoverRegion && nextAnchor == m_hoverAnchor)
            return;
        const bool anchorChanged = nextAnchor != m_hoverAnchor;
        const bool regionChanged = nextRegion != m_hoverRegion;
        m_hoverRegion = nextRegion;
        m_hoverAnchor = nextAnchor;
        InvalidateVisual();
        if (regionChanged && m_regionHovered)
            m_regionHovered(*this, HoveredRegion(), m_regionHoveredContext);
        if (anchorChanged && m_anchorHovered)
            m_anchorHovered(*this, HoveredAnchor(), m_anchorHoveredContext);
    }

    MapRegion* Map::HoveredRegion() const noexcept
    {
        MapLayer* layer = CurrentLayer();
        return layer && m_hoverRegion >= 0 ? layer->RegionAt(static_cast<LKT::usize>(m_hoverRegion)) : nullptr;
    }

    MapAnchor* Map::HoveredAnchor() const noexcept
    {
        MapLayer* layer = CurrentLayer();
        return layer && m_hoverAnchor >= 0 ? layer->AnchorAt(static_cast<LKT::usize>(m_hoverAnchor)) : nullptr;
    }

    bool Map::DrillRegion(int index)
    {
        MapLayer* layer = CurrentLayer();
        if (!layer || index < 0 || index >= static_cast<int>(layer->RegionCount()))
            return false;
        MapRegion* region = layer->RegionAt(static_cast<LKT::usize>(index));
        if (!region)
            return false;
        if (m_regionInvoked)
            m_regionInvoked(*this, region, m_regionInvokedContext);
        if (region->ChildLayerId().IsEmpty())
            return false;
        return NavigateToLayer(region->ChildLayerId(), true);
    }

    Color Map::RegionColor(const MapRegion& region, int index) const noexcept
    {
        if (region.HasExplicitFill())
            return region.FillColor();
        // A deliberately broad categorical palette reduces same-fill neighbours while
        // the explicit geometry stroke remains the final administrative boundary cue.
        static const Color palette[] = {
            Color::FromRgb(96, 165, 250),  Color::FromRgb(52, 211, 153),  Color::FromRgb(251, 191, 36),
            Color::FromRgb(244, 114, 182), Color::FromRgb(167, 139, 250), Color::FromRgb(45, 212, 191),
            Color::FromRgb(248, 113, 113), Color::FromRgb(163, 230, 53),  Color::FromRgb(56, 189, 248),
            Color::FromRgb(251, 146, 60),  Color::FromRgb(192, 132, 252), Color::FromRgb(74, 222, 128),
            Color::FromRgb(129, 140, 248), Color::FromRgb(34, 197, 94),   Color::FromRgb(250, 204, 21),
            Color::FromRgb(236, 72, 153),  Color::FromRgb(14, 165, 233),  Color::FromRgb(20, 184, 166),
            Color::FromRgb(239, 68, 68),   Color::FromRgb(132, 204, 22),  Color::FromRgb(6, 182, 212),
            Color::FromRgb(249, 115, 22),  Color::FromRgb(168, 85, 247),  Color::FromRgb(16, 185, 129)};
        Color c = palette[index % (sizeof(palette) / sizeof(palette[0]))];
        c.a = 0.72f;
        return c;
    }

    Rect Map::BackButtonRect() const noexcept
    {
        return {Bounds().x + 12.0f, Bounds().y + 12.0f, 30.0f, 30.0f};
    }

    Size Map::MeasureOverride(const Size& availableSize)
    {
        return {LKT::Min(availableSize.width, 760.0f), LKT::Min(availableSize.height, 460.0f)};
    }

    void Map::OnRender(RenderContext& context)
    {
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(15, 23, 42));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        const Color text = ResolveThemeColor(ThemeColorRole::Text, Color::FromRgb(226, 232, 240));
        const Color muted = ResolveThemeColor(ThemeColorRole::MutedText, Color::FromRgb(148, 163, 184));
        const Color accent = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(124, 58, 237));
        MapLayer* layer = CurrentLayer();
        if (!layer)
            return;
        EnsureLayerGeometry(*layer, context);
        const float scale = CurrentScale();
        const float tx = Bounds().x + Bounds().width * 0.5f - m_centerX * scale;
        const float ty = Bounds().y + Bounds().height * 0.5f - m_centerY * scale;
        const D2D1_MATRIX_3X2_F transform =
            D2D1::Matrix3x2F::Scale(scale, scale) * D2D1::Matrix3x2F::Translation(tx, ty);
        context.PushTransform(transform);
        const bool layerClip = layer->m_clipGeometry != nullptr;
        if (layerClip)
            context.PushGeometryClip(layer->m_clipGeometry, {0, 0, layer->ViewBoxWidth(), layer->ViewBoxHeight()});
        for (LKT::usize ri = 0; ri < layer->RegionCount(); ++ri)
        {
            MapRegion* region = layer->RegionAt(ri);
            if (!region)
                continue;
            Color fill = RegionColor(*region, static_cast<int>(ri));
            if (static_cast<int>(ri) == m_hoverRegion)
            {
                fill.r = LKT::Min(1.0f, fill.r + 0.12f);
                fill.g = LKT::Min(1.0f, fill.g + 0.12f);
                fill.b = LKT::Min(1.0f, fill.b + 0.12f);
                fill.a = 0.90f;
            }
            for (LKT::usize pi = 0; pi < region->m_paths.Count(); ++pi)
            {
                MapPathData* path = static_cast<MapPathData*>(region->m_paths.At(pi));
                if (!path || !path->geometry)
                    continue;
                context.FillGeometry(path->geometry, {0, 0, layer->ViewBoxWidth(), layer->ViewBoxHeight()}, fill);
                Color edge = border;
                edge.a = 0.95f;
                context.DrawGeometry(
                    path->geometry, edge, (static_cast<int>(ri) == m_hoverRegion ? 2.2f : 1.1f) / scale);
            }
        }
        if (layerClip)
            context.PopGeometryClip();
        context.PopTransform();

        if (m_showLabels)
        {
            for (LKT::usize ri = 0; ri < layer->RegionCount(); ++ri)
            {
                MapRegion* region = layer->RegionAt(ri);
                if (!region || !region->m_boundsValid)
                    continue;
                if (layer->RegionCount() > 80 && m_zoom < 1.55f && static_cast<int>(ri) != m_hoverRegion)
                    continue;
                const Point logicalCenter{region->m_logicalBounds.x + region->m_logicalBounds.width * 0.5f,
                                          region->m_logicalBounds.y + region->m_logicalBounds.height * 0.5f};
                if (!LayerContainsLogicalPoint(*layer, logicalCenter))
                    continue;
                Point p = LogicalToScreen(logicalCenter);
                const float w = LKT::Min(150.0f, LKT::Max(54.0f, region->m_logicalBounds.width * scale));
                Rect label{p.x - w * 0.5f, p.y - 10.0f, w, 20.0f};
                context.DrawText(region->Name(),
                                 label,
                                 static_cast<int>(ri) == m_hoverRegion ? 12.0f : 10.0f,
                                 text,
                                 DWRITE_TEXT_ALIGNMENT_CENTER,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }
        if (m_showAnchors)
        {
            for (LKT::usize i = 0; i < layer->AnchorCount(); ++i)
            {
                MapAnchor* a = layer->AnchorAt(i);
                if (!a || m_zoom < a->MinimumZoom())
                    continue;
                const Point anchorLogical{a->X(), a->Y()};
                if (!LayerContainsLogicalPoint(*layer, anchorLogical))
                    continue;
                Point p = LogicalToScreen(anchorLogical);
                Color c = a->HasExplicitColor() ? a->ColorValue() : accent;
                if (static_cast<int>(i) == m_hoverAnchor)
                {
                    c.r = LKT::Min(1.0f, c.r + 0.16f);
                    c.g = LKT::Min(1.0f, c.g + 0.16f);
                    c.b = LKT::Min(1.0f, c.b + 0.16f);
                }
                Rect icon{p.x - 8.0f, p.y - 16.0f, 16.0f, 16.0f};
                if (static_cast<int>(i) == m_hoverAnchor)
                    context.FillRoundedRectangle(
                        {p.x - 11.0f, p.y - 19.0f, 22.0f, 22.0f}, 11.0f, Color::FromArgb(82, 255, 255, 255));
                Icon::DrawNamed(context, a->IconName().CStr(), icon, c);
                Rect label{p.x + 10.0f, p.y - 16.0f, 140.0f, 18.0f};
                context.DrawText(a->Name(),
                                 label,
                                 11.0f,
                                 static_cast<int>(i) == m_hoverAnchor ? c : text,
                                 DWRITE_TEXT_ALIGNMENT_LEADING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            }
        }

        if (m_showBreadcrumb)
        {
            Rect badge{Bounds().x + 12.0f + (CanNavigateUp() ? 38.0f : 0.0f), Bounds().y + 12.0f, 220.0f, 30.0f};
            Color bg = surface;
            bg.a = 0.94f;
            context.FillRoundedRectangle(badge, 7.0f, bg);
            context.DrawRoundedRectangle(badge, 7.0f, border, 1.0f);
            context.DrawText(layer->Title(),
                             {badge.x + 10.0f, badge.y, badge.width - 20.0f, badge.height},
                             12.0f,
                             text,
                             DWRITE_TEXT_ALIGNMENT_LEADING,
                             DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (CanNavigateUp())
            {
                Rect back = BackButtonRect();
                context.FillRoundedRectangle(back, 7.0f, bg);
                context.DrawRoundedRectangle(back, 7.0f, border, 1.0f);
                Icon::DrawNamed(context, L"Left", {back.x + 7.0f, back.y + 7.0f, 16.0f, 16.0f}, muted);
            }
        }

        if (m_hoverAnchor >= 0)
        {
            MapAnchor* anchor = layer->AnchorAt(static_cast<LKT::usize>(m_hoverAnchor));
            if (anchor && !anchor->Description().IsEmpty())
            {
                Rect card{Bounds().x + 12.0f,
                          Bounds().y + Bounds().height - 76.0f,
                          LKT::Min(340.0f, Bounds().width - 24.0f),
                          64.0f};
                Color bg = surface;
                bg.a = 0.96f;
                context.FillRoundedRectangle(card, 8.0f, bg);
                context.DrawRoundedRectangle(card, 8.0f, border, 1.0f);
                context.DrawText(anchor->Name(),
                                 {card.x + 12.0f, card.y + 6.0f, card.width - 24.0f, 20.0f},
                                 12.0f,
                                 text,
                                 DWRITE_TEXT_ALIGNMENT_LEADING,
                                 DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
                context.DrawTextEx(anchor->Description(),
                                   {card.x + 12.0f, card.y + 27.0f, card.width - 24.0f, 30.0f},
                                   10.5f,
                                   muted,
                                   true,
                                   DWRITE_TEXT_ALIGNMENT_LEADING,
                                   DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            }
        }
    }

    void Map::OnPointerWithinChanged(bool value)
    {
        if (!value && (m_hoverRegion != -1 || m_hoverAnchor != -1))
        {
            m_hoverRegion = -1;
            m_hoverAnchor = -1;
            InvalidateVisual();
        }
    }

    void Map::OnMouseMove(MouseEventArgs& args)
    {
        if (m_dragging && args.leftButtonDown)
        {
            const float dx = args.position.x - m_dragLastScreen.x, dy = args.position.y - m_dragLastScreen.y;
            if (dx * dx + dy * dy > 0.01f)
            {
                m_centerX -= dx / CurrentScale();
                m_centerY -= dy / CurrentScale();
                ConstrainCenter();
                m_dragMoved = true;
                m_dragLastScreen = args.position;
                InvalidateVisual();
                args.handled = true;
                return;
            }
        }
        UpdateHover(args.position);
    }

    void Map::OnMouseDown(MouseEventArgs& args)
    {
        Focus();
        if (CanNavigateUp() && BackButtonRect().Contains(args.position))
        {
            NavigateUp();
            args.handled = true;
            return;
        }
        m_pressedAnchor = AnchorAtScreenPoint(args.position);
        m_pressedRegion = m_pressedAnchor >= 0 ? -1 : RegionAtScreenPoint(args.position);
        m_dragging = true;
        m_dragMoved = false;
        m_dragStartScreen = args.position;
        m_dragLastScreen = args.position;
        args.handled = true;
    }

    void Map::OnMouseUp(MouseEventArgs& args)
    {
        const int releasedAnchor = AnchorAtScreenPoint(args.position);
        const int releasedRegion = releasedAnchor >= 0 ? -1 : RegionAtScreenPoint(args.position);
        m_dragging = false;
        MapLayer* layer = CurrentLayer();
        if (!m_dragMoved && releasedAnchor >= 0 && releasedAnchor == m_pressedAnchor && m_anchorInvoked && layer)
            m_anchorInvoked(*this, layer->AnchorAt(static_cast<LKT::usize>(releasedAnchor)), m_anchorInvokedContext);
        else if (!m_dragMoved && releasedRegion >= 0 && releasedRegion == m_pressedRegion && m_regionInvoked && layer)
            m_regionInvoked(*this, layer->RegionAt(static_cast<LKT::usize>(releasedRegion)), m_regionInvokedContext);
        m_pressedRegion = -1;
        m_pressedAnchor = -1;
        args.handled = true;
    }

    void Map::OnMouseDoubleClick(MouseEventArgs& args)
    {
        const int anchorIndex = AnchorAtScreenPoint(args.position);
        if (anchorIndex >= 0)
        {
            MapLayer* layer = CurrentLayer();
            if (layer && m_anchorInvoked)
                m_anchorInvoked(*this, layer->AnchorAt(static_cast<LKT::usize>(anchorIndex)), m_anchorInvokedContext);
            args.handled = true;
            return;
        }
        const int index = RegionAtScreenPoint(args.position);
        if (index >= 0)
        {
            DrillRegion(index);
            args.handled = true;
        }
    }

    void Map::OnMouseWheel(MouseWheelEventArgs& args)
    {
        if (args.delta == 0)
            return;
        UpdateHover(args.position);
        const float factor = args.delta > 0 ? m_wheelZoomFactor : (1.0f / m_wheelZoomFactor);
        SetZoom(m_zoom * factor, args.position);
        if (args.delta > 0 && m_zoom >= m_drillZoomThreshold && m_hoverRegion >= 0)
        {
            MapLayer* layer = CurrentLayer();
            MapRegion* region = layer ? layer->RegionAt(static_cast<LKT::usize>(m_hoverRegion)) : nullptr;
            if (region && !region->ChildLayerId().IsEmpty())
                DrillRegion(m_hoverRegion);
        }
        args.handled = true;
    }

    void Map::OnKeyDown(KeyEventArgs& args)
    {
        if (args.virtualKey == VK_BACK || args.virtualKey == VK_ESCAPE)
        {
            if (NavigateUp())
                args.handled = true;
            return;
        }
        if (args.virtualKey == VK_ADD || args.virtualKey == VK_OEM_PLUS)
        {
            SetZoom(m_zoom * m_wheelZoomFactor);
            args.handled = true;
            return;
        }
        if (args.virtualKey == VK_SUBTRACT || args.virtualKey == VK_OEM_MINUS)
        {
            SetZoom(m_zoom / m_wheelZoomFactor);
            args.handled = true;
            return;
        }
    }

    bool Map::GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept
    {
        rect = Bounds();
        cornerRadius = CornerRadius();
        return true;
    }
}
