#include "PopoverPopup.h"
#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>

namespace
{
    bool VerticalBalloon(LUI::PopoverPlacement p) noexcept
    {
        return p <= LUI::PopoverPlacement::BottomRight;
    }
}

namespace LUI
{
    PopoverPopup::PopoverPopup(Popover& owner)
        : m_owner(&owner), m_placement(owner.Placement()), m_confirm(owner.Mode() == PopoverMode::Confirm)
    {
        SetClipToBounds(true);
        m_message = new ScrollViewer();
        m_message->SetHorizontalScrollEnabled(false);
        StackPanel* content = new StackPanel();
        content->SetSpacing(6.0f);
        m_title = new TextBlock();
        m_title->SetFontSize(15.0f);
        m_title->SetTextWrapping(true);
        m_description = new TextBlock();
        m_description->SetFontSize(13.0f);
        m_description->SetTextWrapping(true);
        content->AddChild(m_title);
        content->AddChild(m_description);
        m_message->SetContent(content);
        AddChild(m_message);
        if (m_confirm)
        {
            m_cancel = new Button();
            m_cancel->SetName(L"PopoverCancelButton");
            m_cancel->SetButtonSize(ButtonSize::Small);
            m_cancel->SetClickHandler(&CancelClicked, this);
            AddChild(m_cancel);
            m_ok = new Button();
            m_ok->SetName(L"PopoverOkButton");
            m_ok->SetButtonSize(ButtonSize::Small);
            m_ok->SetClickHandler(&ConfirmClicked, this);
            AddChild(m_ok);
        }
        UpdateContent();
    }

    void PopoverPopup::DetachOwner() noexcept
    {
        m_owner = nullptr;
        if (m_ok)
        {
            m_ok->SetClickHandler(nullptr);
            m_ok->SetLoading(false);
            m_ok->SetEnabled(false);
        }
        if (m_cancel)
        {
            m_cancel->SetClickHandler(nullptr);
            m_cancel->SetEnabled(false);
        }
    }

    void PopoverPopup::UpdateContent()
    {
        if (!m_owner)
            return;
        m_title->SetText(m_owner->Title());
        m_description->SetText(m_owner->Description());
        m_title->SetHeight(m_owner->Title().IsEmpty() ? 0.0f : -1.0f);
        m_description->SetHeight(m_owner->Description().IsEmpty() ? 0.0f : -1.0f);
        static_cast<StackPanel*>(m_message->Content())
            ->SetSpacing(m_owner->Title().IsEmpty() || m_owner->Description().IsEmpty() ? 0.0f : 6.0f);
        UpdateActions();
    }

    void PopoverPopup::UpdateActions()
    {
        if (!m_owner || !m_confirm)
            return;
        m_ok->SetText(m_owner->OkText());
        m_cancel->SetText(m_owner->CancelText());
        m_ok->SetType(m_owner->OkType());
        m_ok->SetDanger(m_owner->OkDanger());
        const bool idle = !m_owner->IsConfirmPending() && !m_owner->m_closeRequested;
        m_ok->SetLoading(m_owner->IsConfirmPending());
        m_ok->SetEnabled(!m_owner->OkDisabled() && idle);
        m_cancel->SetEnabled(!m_owner->CancelDisabled() && idle && m_owner->ShowCancel());
        m_cancel->SetOpacity(m_owner->ShowCancel() ? 1.0f : 0.0f);
    }

    Button* PopoverPopup::InitialFocus() const noexcept
    {
        // Cancel is the conservative default for a destructive operation.
        if (m_cancel && m_cancel->IsInputEnabled())
            return m_cancel;
        return m_ok && m_ok->IsInputEnabled() ? m_ok : nullptr;
    }

    void PopoverPopup::ConfirmClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        PopoverPopup* self = static_cast<PopoverPopup*>(context);
        if (self && self->m_owner)
            self->m_owner->Confirm();
        // A callback may replace this popup. Never touch self after dispatch.
    }

    void PopoverPopup::CancelClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        PopoverPopup* self = static_cast<PopoverPopup*>(context);
        if (self && self->m_owner)
            self->m_owner->Cancel();
    }

    Rect PopoverPopup::BodyRect() const noexcept
    {
        Rect b = Bounds();
        const float arrow = m_owner && m_owner->Arrow() ? 8.0f : 0.0f;
        if (VerticalBalloon(m_placement))
        {
            b.height = LKT::Max(0.0f, b.height - arrow);
            if (m_placement >= PopoverPlacement::Bottom)
                b.y += arrow;
        }
        else
        {
            b.width = LKT::Max(0.0f, b.width - arrow);
            if (m_placement >= PopoverPlacement::Right)
                b.x += arrow;
        }
        return b;
    }

    Size PopoverPopup::MeasureMessage(float bodyWidth)
    {
        const float inner = LKT::Max(0.0f, bodyWidth - 28.0f);
        m_iconSpace = m_confirm && m_owner && m_owner->ShowIcon() ? LKT::Min(28.0f, inner) : 0.0f;
        m_message->Measure({LKT::Max(0.0f, inner - m_iconSpace), 100000.0f});
        return m_message->DesiredSize();
    }

    float PopoverPopup::MeasureActions(float inner)
    {
        m_actionHeight = 0.0f;
        m_okWidth = m_cancelWidth = 0.0f;
        m_stackedActions = false;
        if (!m_confirm || !m_owner)
            return 0.0f;
        m_ok->Measure({inner, 1000.0f});
        m_okWidth = LKT::Min(inner, m_ok->DesiredSize().width);
        if (m_owner->ShowCancel())
        {
            m_cancel->Measure({inner, 1000.0f});
            m_cancelWidth = LKT::Min(inner, m_cancel->DesiredSize().width);
        }
        m_stackedActions = m_owner->ShowCancel() && m_okWidth + m_cancelWidth + 8.0f > inner;
        m_actionHeight = m_ok->DesiredSize().height;
        if (m_owner->ShowCancel())
            m_actionHeight = m_stackedActions ? m_actionHeight + 8.0f + m_cancel->DesiredSize().height
                                              : LKT::Max(m_actionHeight, m_cancel->DesiredSize().height);
        return m_actionHeight;
    }

    Size PopoverPopup::MeasureOverride(const Size& available)
    {
        const float width = LKT::Max(0.0f, available.width);
        const float arrow = m_owner && m_owner->Arrow() ? 8.0f : 0.0f;
        const float bodyWidth = LKT::Max(0.0f, width - (VerticalBalloon(m_placement) ? 0.0f : arrow));
        const Size text = MeasureMessage(bodyWidth);
        const float actions = MeasureActions(LKT::Max(0.0f, bodyWidth - 28.0f));
        float height = 28.0f + LKT::Max(text.height, m_iconSpace > 0.0f ? 18.0f : 0.0f) +
                       (actions > 0.0f ? 12.0f + actions : 0.0f) + (VerticalBalloon(m_placement) ? arrow : 0.0f);
        const float specified = m_owner ? m_owner->PopupHeight() : 0.0f;
        height = specified > 0.0f ? specified : LKT::Max(height, m_confirm ? 80.0f : 128.0f);
        return {width, LKT::Min(LKT::Max(0.0f, available.height), height)};
    }

    void PopoverPopup::ArrangeOverride(const Size&)
    {
        const Rect body = BodyRect();
        const float inner = LKT::Max(0.0f, body.width - 28.0f);
        MeasureMessage(body.width);
        MeasureActions(inner);
        const float contentHeight = LKT::Max(0.0f, body.height - 28.0f);
        // Leave actions visible when the Window is short; the message can scroll.
        const float actionHeight = LKT::Min(contentHeight, m_actionHeight);
        const float messageHeight = LKT::Max(0.0f, contentHeight - (actionHeight > 0.0f ? actionHeight + 12.0f : 0.0f));
        m_message->Arrange(
            {body.x + 14.0f + m_iconSpace, body.y + 14.0f, LKT::Max(0.0f, inner - m_iconSpace), messageHeight});
        if (!m_confirm || !m_owner)
            return;
        const float bottom = body.y + body.height - 14.0f;
        const float okHeight = LKT::Min(actionHeight, m_ok->DesiredSize().height);
        const float right = body.x + body.width - 14.0f;
        m_ok->Arrange({right - m_okWidth, bottom - okHeight, m_okWidth, okHeight});
        if (m_owner->ShowCancel())
        {
            const float cancelHeight =
                LKT::Min(LKT::Max(0.0f, actionHeight - (m_stackedActions ? okHeight + 8.0f : 0.0f)),
                         m_cancel->DesiredSize().height);
            m_cancel->Arrange({m_stackedActions ? right - m_cancelWidth : right - m_okWidth - 8.0f - m_cancelWidth,
                               m_stackedActions ? bottom - okHeight - 8.0f - cancelHeight : bottom - cancelHeight,
                               m_cancelWidth,
                               cancelHeight});
        }
        else
            m_cancel->Arrange({});
    }

    UIElement* PopoverPopup::HitTest(Point point)
    {
        if (!m_owner || !IsPointInsideVisualClip(point))
            return nullptr;
        return Panel::HitTest(point);
    }

    void PopoverPopup::OnRender(RenderContext& context)
    {
        const Rect body = BodyRect();
        const Color surface = ResolveThemeColor(ThemeColorRole::Surface, Color::FromRgb(30, 41, 59));
        const Color border = ResolveThemeColor(ThemeColorRole::Border, Color::FromRgb(71, 85, 105));
        context.FillRoundedRectangle(body, 8.0f, surface);
        context.DrawRoundedRectangle(body, 8.0f, border, 1.0f);
        if (m_owner && m_owner->Arrow())
        {
            const Rect anchor = m_owner->Bounds();
            const bool vertical = VerticalBalloon(m_placement);
            Rect arrow{Bounds().x, Bounds().y, 12.0f, 12.0f};
            const wchar_t* icon = L"TriangleDown";
            if (vertical)
            {
                arrow.x = body.x + LKT::Clamp(anchor.x + anchor.width * 0.5f - body.x - 6.0f,
                                              LKT::Min(10.0f, LKT::Max(0.0f, body.width - 12.0f)),
                                              LKT::Max(10.0f, body.width - 22.0f));
                if (m_placement < PopoverPlacement::Bottom)
                    arrow.y = Bounds().y + Bounds().height - 12.0f;
                else
                {
                    icon = L"TriangleUp";
                    arrow.y = Bounds().y;
                }
            }
            else
            {
                arrow.y = body.y + LKT::Clamp(anchor.y + anchor.height * 0.5f - body.y - 6.0f,
                                              LKT::Min(10.0f, LKT::Max(0.0f, body.height - 12.0f)),
                                              LKT::Max(10.0f, body.height - 22.0f));
                if (m_placement < PopoverPlacement::Right)
                {
                    icon = L"TriangleRight";
                    arrow.x = Bounds().x + Bounds().width - 12.0f;
                }
                else
                {
                    icon = L"TriangleLeft";
                    arrow.x = Bounds().x;
                }
            }
            Icon::DrawNamed(context, icon, arrow, border);
            arrow.x += 1.0f;
            arrow.y += 1.0f;
            arrow.width -= 2.0f;
            arrow.height -= 2.0f;
            Icon::DrawNamed(context, icon, arrow, surface);
        }
        if (m_owner && m_confirm && m_owner->ShowIcon() && body.width > 28.0f && body.height > 28.0f)
            Icon::DrawNamed(
                context, m_owner->IconName(), {body.x + 14.0f, body.y + 14.0f, 18.0f, 18.0f}, m_owner->IconColor());
        Panel::OnRender(context);
    }
}
