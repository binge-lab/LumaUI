#include <LumaUI/UI/Border.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/Icon.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/Text/StringUtil.h>
#include <Windows.h>
#include <wchar.h>
#include <math.h>

namespace LUI
{
    Size Border::MeasureOverride(const Size& availableSize)
    {
        Size desired{};
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (!child)
                continue;
            child->Measure(
                {LKT::Max(0.0f, availableSize.width - m_padding.left - m_padding.right - m_borderThickness * 2.0f),
                 LKT::Max(0.0f, availableSize.height - m_padding.top - m_padding.bottom - m_borderThickness * 2.0f)});
            desired.width = LKT::Max(desired.width, child->DesiredSize().width);
            desired.height = LKT::Max(desired.height, child->DesiredSize().height);
        }
        desired.width += m_padding.left + m_padding.right + m_borderThickness * 2.0f;
        desired.height += m_padding.top + m_padding.bottom + m_borderThickness * 2.0f;
        return {LKT::Min(availableSize.width, desired.width), LKT::Min(availableSize.height, desired.height)};
    }

    void Border::ArrangeOverride(const Size&)
    {
        Rect r = Bounds();
        r.x += m_padding.left + m_borderThickness;
        r.y += m_padding.top + m_borderThickness;
        r.width = LKT::Max(0.0f, r.width - m_padding.left - m_padding.right - m_borderThickness * 2.0f);
        r.height = LKT::Max(0.0f, r.height - m_padding.top - m_padding.bottom - m_borderThickness * 2.0f);
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child)
                child->Arrange(r);
        }
    }

    Border::~Border()
    {
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
    }

    void Border::SetBorderBeam(bool value) noexcept
    {
        if (!CheckAccess() || m_beamEnabled == value)
            return;
        m_beamEnabled = value;
        m_beamEpoch = 0;
        if (OwningWindow())
        {
            if (value)
                OwningWindow()->RegisterAnimationClient(this);
            else
                OwningWindow()->UnregisterAnimationClient(this);
        }
        InvalidateVisual();
    }

    void Border::AttachToWindow(Window* window)
    {
        Window* previous = OwningWindow();
        if (previous && previous != window)
            previous->UnregisterAnimationClient(this);
        Panel::AttachToWindow(window);
        if (window && m_beamEnabled)
            window->RegisterAnimationClient(this);
    }

    void Border::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_beamEnabled)
            return;
        if (m_beamEpoch == 0)
            m_beamEpoch = now;
        // Keep time/state advancing implicitly through m_beamEpoch, but do not force
        // a Window repaint while this Border was not rendered in the current pass.
        InvalidateAnimationVisual();
    }

    void Border::OnRender(RenderContext& context)
    {
        if (BackBrush())
            context.FillRoundedRectangle(Bounds(), m_cornerRadius, *BackBrush());
        const Color border =
            m_borderColorExplicit ? m_borderColor : ResolveThemeColor(ThemeColorRole::Border, m_borderColor);
        if (m_borderThickness > 0.0f)
            context.DrawRoundedRectangle(Bounds(), m_cornerRadius, border, m_borderThickness, m_borderStyle);

        if (m_beamEnabled)
        {
            const unsigned long long now = ::GetTickCount64();
            if (m_beamEpoch == 0)
                m_beamEpoch = now;
            const unsigned long long elapsed = now >= m_beamEpoch ? now - m_beamEpoch : 0;
            float progress = static_cast<float>(elapsed % m_beamDuration) / static_cast<float>(m_beamDuration);
            if (m_beamReverse)
                progress = 1.0f - progress;
            const Color beam =
                m_beamColorExplicit ? m_beamColor : ResolveThemeColor(ThemeColorRole::Accent, m_beamColor);
            Color tail = m_beamTailExplicit ? m_beamTailColor : beam;
            if (!m_beamTailExplicit)
                tail.a = 0.0f;
            context.DrawBorderBeam(Bounds(), m_cornerRadius, beam, tail, m_beamLineWidth, m_beamSize, progress);
        }

        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child && !ChildFullyOccludedByLaterSibling(i))
                child->Render(context);
        }
    }
}
