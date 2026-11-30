#include "FloatConfirmationDemo.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/CheckBox.h>
#include <Windows.h>

namespace LumaDemo
{
    FloatConfirmationDemo::~FloatConfirmationDemo()
    {
        if (!OwningWindow())
            return;
        OwningWindow()->UnregisterAnimationClient(this);
        const wchar_t* names[] = {L"confirmDelete",
                                  L"confirmLocalized",
                                  L"confirmOnly",
                                  L"confirmConditional",
                                  L"confirmCustomIcon",
                                  L"confirmAsync",
                                  L"confirmValidate"};
        for (unsigned int i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            LUI::FloatPanel* p = dynamic_cast<LUI::FloatPanel*>(OwningWindow()->FindName(names[i]));
            if (p)
            {
                p->SetConfirmHandler(nullptr);
                p->SetCancelHandler(nullptr);
                p->SetOpeningHandler(nullptr);
            }
        }
    }

    void FloatConfirmationDemo::SetStatus(const wchar_t* text)
    {
        if (m_status)
            m_status->SetText(text);
    }

    void FloatConfirmationDemo::Initialize(LUI::Window& window)
    {
        AttachToWindow(&window);
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"popconfirmStatus"));
        const wchar_t* names[] = {L"confirmDelete",
                                  L"confirmLocalized",
                                  L"confirmOnly",
                                  L"confirmConditional",
                                  L"confirmCustomIcon",
                                  L"confirmAsync",
                                  L"confirmValidate"};
        for (unsigned int i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            LUI::FloatPanel* p = dynamic_cast<LUI::FloatPanel*>(window.FindName(names[i]));
            if (p)
            {
                p->SetConfirmHandler(&Confirm, this);
                p->SetCancelHandler(&Cancel, this);
                p->SetOpeningHandler(&Opening, this);
            }
        }
    }

    bool FloatConfirmationDemo::Opening(LUI::FloatPanel& sender, void* context)
    {
        FloatConfirmationDemo* self = static_cast<FloatConfirmationDemo*>(context);
        if (sender.Name() == L"confirmConditional")
        {
            LUI::CheckBox* skip = dynamic_cast<LUI::CheckBox*>(self->OwningWindow()->FindName(L"skipPopconfirm"));
            if (skip && skip->IsChecked())
            {
                self->SetStatus(L"Condition bypassed the popup; the application applied the demo action.");
                return false;
            }
        }
        if (sender.Name() == L"confirmValidate")
            self->m_validationAttempts = 0;
        return true;
    }

    LUI::FloatPanelConfirmResult FloatConfirmationDemo::Confirm(LUI::FloatPanel& sender, void* context)
    {
        FloatConfirmationDemo* self = static_cast<FloatConfirmationDemo*>(context);
        if (sender.Name() == L"confirmValidate" && self->m_validationAttempts++ == 0)
        {
            sender.SetDescription(L"Validation needs a second confirmation. Press Continue again.");
            self->SetStatus(L"KeepOpen: validation did not close the popup.");
            return LUI::FloatPanelConfirmResult::KeepOpen;
        }
        if (sender.Name() == L"confirmAsync")
        {
            LUI::CheckBox* fail = dynamic_cast<LUI::CheckBox*>(self->OwningWindow()->FindName(L"failPopconfirm"));
            self->m_fail = fail && fail->IsChecked();
            self->m_pending = &sender;
            self->m_request = sender.ConfirmationId();
            self->m_due = ::GetTickCount64() + 1000ull;
            self->OwningWindow()->RegisterAnimationClient(self);
            self->SetStatus(L"Pending: duplicate confirm/cancel clicks are blocked.");
            return LUI::FloatPanelConfirmResult::Pending;
        }
        self->SetStatus(L"Confirmed. Demo only: no data was changed.");
        return LUI::FloatPanelConfirmResult::Close;
    }

    void FloatConfirmationDemo::Cancel(LUI::FloatPanel&, void* context)
    {
        static_cast<FloatConfirmationDemo*>(context)->SetStatus(L"Cancelled. No confirm action was called.");
    }

    void FloatConfirmationDemo::OnMasterAnimationTick(unsigned long long now)
    {
        if (!m_due || now < m_due)
            return;
        m_due = 0;
        if (OwningWindow())
            OwningWindow()->UnregisterAnimationClient(this);
        LUI::FloatPanel* sender = m_pending;
        m_pending = nullptr;
        if (!sender)
            return;
        if (!sender->CompleteConfirm(m_request, !m_fail))
        {
            SetStatus(L"Popup was dismissed. The stale simulated result was ignored.");
            return;
        }
        if (m_fail)
        {
            sender->SetDescription(L"Simulated failure. Uncheck the failure option after dismissing, or retry here.");
            SetStatus(L"Failed: popup remains open and its buttons are enabled again.");
        }
        else
            SetStatus(L"Simulated request completed; the popup is closing.");
    }
}
