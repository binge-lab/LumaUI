#include "DesignerWorkspace.h"

namespace
{
    int Min(int a, int b) { return a < b ? a : b; }
    int Max(int a, int b) { return a > b ? a : b; }
    int Clamp(int value, int low, int high)
    {
        if (high < low)
            low = high;
        return Max(low, Min(value, high));
    }
}

void DesignerWorkspace::Arrange(int width, int height, bool showSource)
{
    m_width = Max(0, width);
    m_height = Max(0, height);
    m_showSource = showSource;
    const int gap = Min(7, m_width / 4);
    const int usable = Max(0, m_width - 2 * gap);
    int left = Clamp(m_left, Min(160, usable / 4), Max(0, usable - 240 - 240));
    int right = Clamp(m_right, Min(240, usable / 4), Max(0, usable - left - Min(240, usable / 3)));
    if (usable < 640)
    {
        left = usable / 4;
        right = usable / 3;
    }
    const int center = Max(0, usable - left - right);
    const int centerX = left + gap;
    const int rightX = centerX + center + gap;
    const int verticalGap = Min(7, m_height / 4);
    const int source = showSource ? Clamp(m_source, Min(96, m_height / 3), Max(0, m_height - verticalGap - 120)) : 0;
    const int design = Max(0, m_height - source - (showSource ? verticalGap : 0));
    const int outline = Clamp(m_outline, Min(96, m_height / 3), Max(0, m_height - verticalGap - Min(140, m_height / 3)));
    m_panes[Toolbox] = {0, 0, left, m_height};
    m_panes[Surface] = {centerX, 0, centerX + center, design};
    m_panes[Source] = {centerX, design + (showSource ? verticalGap : 0), centerX + center, m_height};
    m_panes[Outline] = {rightX, 0, m_width, outline};
    m_panes[Properties] = {rightX, outline + verticalGap, m_width, m_height};
    m_grips[Left] = {left, 0, centerX, m_height};
    m_grips[Right] = {rightX - gap, 0, rightX, m_height};
    m_grips[SourceTop] = showSource ? DesignerPaneRect{centerX, design, centerX + center, design + verticalGap} : DesignerPaneRect{};
    m_grips[InspectorTop] = {rightX, outline, m_width, outline + verticalGap};
}

DesignerWorkspace::Divider DesignerWorkspace::Hit(int x, int y) const
{
    for (int i = 1; i <= 4; ++i)
    {
        if (m_grips[i].Contains(x, y))
            return static_cast<Divider>(i);
    }
    return None;
}

bool DesignerWorkspace::Begin(Divider divider, int x, int y)
{
    if (divider == None || m_active != None || (divider == SourceTop && !m_showSource))
        return false;
    m_active = divider;
    m_originX = x;
    m_originY = y;
    m_saved[0] = m_left;
    m_saved[1] = m_right;
    m_saved[2] = m_source;
    m_saved[3] = m_outline;
    m_base = divider == Left ? m_panes[Toolbox].Width() :
        (divider == Right ? m_panes[Outline].Width() :
        (divider == SourceTop ? m_panes[Source].Height() : m_panes[Outline].Height()));
    return true;
}

bool DesignerWorkspace::Drag(int x, int y)
{
    if (m_active == None)
        return false;
    int* extent = m_active == Left ? &m_left : (m_active == Right ? &m_right :
        (m_active == SourceTop ? &m_source : &m_outline));
    const int delta = m_active == Left || m_active == Right ? x - m_originX : y - m_originY;
    int proposed = m_base + ((m_active == Right || m_active == SourceTop) ? -delta : delta);
    if (m_active == Left)
        proposed = Clamp(proposed, 160, m_width - m_panes[Outline].Width() - 254);
    else if (m_active == Right)
        proposed = Clamp(proposed, 240, m_width - m_panes[Toolbox].Width() - 254);
    else if (m_active == SourceTop)
        proposed = Clamp(proposed, 96, m_height - 127);
    else
        proposed = Clamp(proposed, 96, m_height - 147);
    if (*extent == proposed)
        return false;
    *extent = proposed;
    Arrange(m_width, m_height, m_showSource);
    return true;
}

void DesignerWorkspace::End(bool cancel)
{
    if (m_active == None)
        return;
    if (cancel)
    {
        m_left = m_saved[0];
        m_right = m_saved[1];
        m_source = m_saved[2];
        m_outline = m_saved[3];
    }
    m_active = None;
    Arrange(m_width, m_height, m_showSource);
}

void DesignerWorkspace::Reset(Divider divider)
{
    if (divider == Left)
    {
        m_left = 220;
    }
    if (divider == Right)
    {
        m_right = 350;
    }
    if (divider == SourceTop)
    {
        m_source = 210;
    }
    if (divider == InspectorTop)
    {
        m_outline = 240;
    }
    Arrange(m_width, m_height, m_showSource);
}
