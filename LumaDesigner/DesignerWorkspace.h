#pragma once

struct DesignerPaneRect
{
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;
    int Width() const { return right - left; }
    int Height() const { return bottom - top; }
    bool Contains(int x, int y) const
    {
        return x >= left && x < right && y >= top && y < bottom;
    }
};

// Coordinates are DIP, local to the workspace below the application toolbar.
// Desired extents survive a temporary small host size; actual rectangles never
// overlap or become negative. No HWND messages or recursive layout callbacks.
class DesignerWorkspace final
{
public:
    enum Pane { Toolbox, Surface, Source, Outline, Properties, PaneCount };
    enum Divider { None, Left, Right, SourceTop, InspectorTop };

    void Arrange(int width, int height, bool showSource);
    Divider Hit(int x, int y) const;
    bool Begin(Divider divider, int x, int y);
    bool Drag(int x, int y);
    void End(bool cancel);
    void Reset(Divider divider);
    Divider Active() const { return m_active; }
    const DesignerPaneRect& Bounds(Pane pane) const { return m_panes[pane]; }
    const DesignerPaneRect& Grip(Divider divider) const { return m_grips[divider]; }
private:
    DesignerPaneRect m_panes[PaneCount]{};
    DesignerPaneRect m_grips[5]{};
    int m_left = 220;
    int m_right = 350;
    int m_source = 210;
    int m_outline = 240;
    int m_width = 0;
    int m_height = 0;
    bool m_showSource = true;
    Divider m_active = None;
    int m_originX = 0;
    int m_originY = 0;
    int m_base = 0;
    int m_saved[4]{};
};
