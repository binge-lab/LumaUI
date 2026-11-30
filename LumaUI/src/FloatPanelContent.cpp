#include "FloatPanelContent.h"
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>

namespace
{
    void Visible(LUI::UIElement* element, bool visible)
    {
        element->SetOpacity(visible ? 1.0f : 0.0f);
        element->SetIsTabStop(visible);
    }
}

namespace LUI
{
    FloatPanelContent::FloatPanelContent(FloatPanel& owner) : m_owner(&owner)
    {
        SetClipToBounds(true);
        m_message = new ScrollViewer();
        m_message->SetHorizontalScrollEnabled(false);
        StackPanel* text = new StackPanel();
        m_title = new TextBlock();
        m_title->SetFontSize(15.0f);
        m_title->SetTextWrapping(true);
        m_description = new TextBlock();
        m_description->SetFontSize(13.0f);
        m_description->SetTextWrapping(true);
        text->AddChild(m_title);
        text->AddChild(m_description);
        m_message->SetContent(text);
        AddChild(m_message);
        m_icon = new Icon();
        m_icon->SetIconSize(20.0f);
        AddChild(m_icon);
        m_ok = new Button();
        m_cancel = new Button();
        m_close = new Button();
        m_action = new Button();
        m_ok->SetName(L"FloatPanelOkButton");
        m_cancel->SetName(L"FloatPanelCancelButton");
        m_close->SetName(L"FloatPanelCloseButton");
        m_action->SetName(L"FloatPanelActionButton");
        m_ok->SetButtonSize(ButtonSize::Small);
        m_cancel->SetButtonSize(ButtonSize::Small);
        m_action->SetButtonSize(ButtonSize::Small);
        m_close->SetType(ButtonType::Text);
        m_close->SetIcon(L"Close");
        m_close->SetToolTip(L"Close");
        m_close->SetWidth(28.0f);
        m_close->SetHeight(28.0f);
        m_ok->SetClickHandler(&ConfirmClicked, this);
        m_cancel->SetClickHandler(&CancelClicked, this);
        m_close->SetClickHandler(&CloseClicked, this);
        m_action->SetClickHandler(&ActionClicked, this);
        AddChild(m_cancel);
        AddChild(m_ok);
        AddChild(m_action);
        AddChild(m_close);
        Update();
    }

    void FloatPanelContent::Update()
    {
        const bool title = !m_owner->IsModalPresentation() && !m_owner->Title().IsEmpty();
        m_title->SetText(title ? m_owner->Title() : LKT::String());
        m_title->SetHeight(title ? -1.0f : 0.0f);
        m_description->SetText(m_owner->Description());
        m_description->SetHeight(m_owner->Description().IsEmpty() ? 0.0f : -1.0f);
        static_cast<StackPanel*>(m_message->Content())
            ->SetSpacing(title && !m_owner->Description().IsEmpty() ? 6.0f : 0.0f);
        m_showClose = !m_owner->IsModalPresentation() && m_owner->Closable();
        Visible(m_close, m_showClose);
        m_close->SetEnabled(m_showClose);
        const bool confirm = m_owner->Confirmation();
        const bool idle = m_owner->IsOpen() && !m_owner->IsConfirmPending() && !m_owner->Disabled();
        Visible(m_ok, confirm);
        Visible(m_cancel, confirm && m_owner->ShowCancel());
        m_ok->SetText(m_owner->OkText());
        m_cancel->SetText(m_owner->CancelText());
        m_ok->SetType(m_owner->OkType());
        m_ok->SetDanger(m_owner->OkDanger());
        m_ok->SetLoading(confirm && m_owner->IsOpen() && m_owner->IsConfirmPending());
        m_ok->SetEnabled(confirm && idle && !m_owner->OkDisabled());
        m_cancel->SetEnabled(confirm && idle && m_owner->ShowCancel() && !m_owner->CancelDisabled());
        const bool action = !confirm && !m_owner->ActionText().IsEmpty();
        Visible(m_action, action);
        m_action->SetEnabled(action && idle);
        m_action->SetText(m_owner->ActionText());
        m_action->SetType(ButtonType::Primary);
        const wchar_t* glyph = L"Info";
        switch (m_owner->Tone())
        {
            case FloatPanelTone::Success:
                glyph = L"Check";
                break;
            case FloatPanelTone::Warning:
                glyph = L"Warning";
                break;
            case FloatPanelTone::Error:
                glyph = L"Close";
                break;
            case FloatPanelTone::Loading:
                glyph = L"Loading";
                break;
            default:
                break;
        }
        m_icon->SetIcon(m_owner->IconName().IsEmpty() ? LKT::String(glyph) : m_owner->IconName());
        m_icon->SetOpacity(m_owner->ShowIcon() ? 1.0f : 0.0f);
        if (m_owner->HasIconColor())
        {
            m_icon->SetColor(m_owner->IconColor());
        }
        m_icon->SetSpin(m_owner->ShowIcon() && m_owner->Tone() == FloatPanelTone::Loading && m_owner->IsOpen());
    }

    float FloatPanelContent::MeasureActions(float width)
    {
        m_stacked = false;
        m_actionsHeight = 0.0f;
        if (m_owner->Confirmation())
        {
            m_ok->Measure({width, 1000.0f});
            m_actionsHeight = m_ok->DesiredSize().height;
            if (m_owner->ShowCancel())
            {
                m_cancel->Measure({width, 1000.0f});
                m_stacked = m_ok->DesiredSize().width + m_cancel->DesiredSize().width + 8.0f > width;
                m_actionsHeight = m_stacked ? m_actionsHeight + 8.0f + m_cancel->DesiredSize().height
                                            : LKT::Max(m_actionsHeight, m_cancel->DesiredSize().height);
            }
        }
        else if (!m_owner->ActionText().IsEmpty())
        {
            m_action->Measure({width, 1000.0f});
            m_actionsHeight = m_action->DesiredSize().height;
        }
        return m_actionsHeight;
    }

    Size FloatPanelContent::MeasureOverride(const Size& available)
    {
        const float icon = m_owner->ShowIcon() ? LKT::Min(28.0f, available.width) : 0.0f;
        const float close = m_showClose ? LKT::Min(32.0f, available.width - icon) : 0.0f;
        m_textWidth = LKT::Max(0.0f, available.width - icon - close);
        m_message->Measure({m_textWidth, 100000.0f});
        m_icon->Measure({20.0f, 20.0f});
        m_close->Measure({28.0f, 28.0f});
        const float actions = MeasureActions(available.width);
        float height = LKT::Max(m_message->DesiredSize().height, m_showClose ? 28.0f : (icon > 0.0f ? 20.0f : 0.0f));
        if (actions > 0.0f)
        {
            height += 12.0f + actions;
        }
        return {available.width, LKT::Min(available.height, height)};
    }

    void FloatPanelContent::ArrangeOverride(const Size& size)
    {
        const Rect rect = Bounds();
        const float icon = m_owner->ShowIcon() ? LKT::Min(28.0f, size.width) : 0.0f;
        const float close = m_showClose ? LKT::Min(32.0f, size.width - icon) : 0.0f;
        m_textWidth = LKT::Max(0.0f, size.width - icon - close);
        const float actions = LKT::Min(size.height, MeasureActions(size.width));
        const float textHeight = LKT::Max(0.0f, size.height - (actions > 0.0f ? actions + 12.0f : 0.0f));
        m_message->Measure({m_textWidth, textHeight});
        m_message->Arrange({rect.x + icon, rect.y, m_textWidth, textHeight});
        m_icon->Arrange(icon > 0.0f ? Rect{rect.x, rect.y + 3.0f, LKT::Min(20.0f, icon), LKT::Min(20.0f, textHeight)}
                                    : Rect{});
        m_close->Arrange(m_showClose ? Rect{rect.x + LKT::Max(0.0f, size.width - 28.0f),
                                            rect.y,
                                            LKT::Min(28.0f, size.width),
                                            LKT::Min(28.0f, size.height)}
                                     : Rect{});
        const float right = rect.x + rect.width;
        const float bottom = rect.y + rect.height;
        if (m_owner->Confirmation())
        {
            const float width = LKT::Min(size.width, m_ok->DesiredSize().width);
            const float height = LKT::Min(actions, m_ok->DesiredSize().height);
            m_ok->Arrange({right - width, bottom - height, width, height});
            if (m_owner->ShowCancel())
            {
                const float cw = LKT::Min(size.width, m_cancel->DesiredSize().width);
                const float ch = LKT::Min(LKT::Max(0.0f, actions - (m_stacked ? height + 8.0f : 0.0f)),
                                          m_cancel->DesiredSize().height);
                m_cancel->Arrange({m_stacked ? right - cw : right - width - 8.0f - cw,
                                   m_stacked ? bottom - height - 8.0f - ch : bottom - ch,
                                   cw,
                                   ch});
            }
            else
            {
                m_cancel->Arrange({});
            }
            m_action->Arrange({});
        }
        else
        {
            m_ok->Arrange({});
            m_cancel->Arrange({});
            const float width = LKT::Min(size.width, m_action->DesiredSize().width);
            m_action->Arrange(actions > 0.0f ? Rect{right - width, bottom - actions, width, actions} : Rect{});
        }
    }

    void FloatPanelContent::OnRender(RenderContext& context)
    {
        Color ink = ResolveThemeColor(ThemeColorRole::Accent, Color::FromRgb(22, 119, 255));
        switch (m_owner->Tone())
        {
            case FloatPanelTone::Success:
                ink = Color::FromRgb(56, 158, 13);
                break;
            case FloatPanelTone::Warning:
                ink = ResolveThemeColor(ThemeColorRole::Warning, Color::FromRgb(250, 173, 20));
                break;
            case FloatPanelTone::Error:
                ink = ResolveThemeColor(ThemeColorRole::Danger, Color::FromRgb(255, 77, 79));
                break;
            default:
                break;
        }
        if (m_owner->HasIconColor())
        {
            ink = m_owner->IconColor();
        }
        // Setting a color here would invalidate every render. Icon's own theme is
        // used for loading; static status glyphs are painted without mutation.
        if (m_owner->ShowIcon() && m_owner->Tone() != FloatPanelTone::Loading)
        {
            Icon::DrawNamed(context, m_icon->IconName(), m_icon->Bounds(), ink);
        }
        for (LKT::usize i = 0; i < ChildCount(); ++i)
        {
            UIElement* child = ChildAt(i);
            if (child != m_icon || m_owner->Tone() == FloatPanelTone::Loading)
            {
                child->Render(context);
            }
        }
    }

    UIElement* FloatPanelContent::InitialFocus() const noexcept
    {
        if (m_cancel->IsInputEnabled())
        {
            return m_cancel;
        }
        if (m_ok->IsInputEnabled())
        {
            return m_ok;
        }
        if (m_action->IsInputEnabled())
        {
            return m_action;
        }
        return m_showClose ? m_close : nullptr;
    }

    void FloatPanelContent::ConfirmClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        static_cast<FloatPanelContent*>(context)->m_owner->Confirm();
    }

    void FloatPanelContent::CancelClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        static_cast<FloatPanelContent*>(context)->m_owner->Cancel();
    }

    void FloatPanelContent::CloseClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        static_cast<FloatPanelContent*>(context)->m_owner->Close();
    }

    void FloatPanelContent::ActionClicked(Button&, RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        static_cast<FloatPanelContent*>(context)->m_owner->InvokeAction();
    }
}
