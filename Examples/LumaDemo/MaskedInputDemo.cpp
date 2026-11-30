#include "MaskedInputDemo.h"
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/Window/Window.h>
#include <wchar.h>

namespace LumaDemo
{
    MaskedInputDemo::~MaskedInputDemo()
    {
        for (int i = 0; i < 9; ++i)
            if (m_samples[i].input)
            {
                m_samples[i].input->SetTextChangedHandler(nullptr);
                m_samples[i].input->SetInputRejectedHandler(nullptr);
            }
        if (m_clear)
            m_clear->SetClickHandler(nullptr);
        if (m_load)
            m_load->SetClickHandler(nullptr);
        if (m_read)
            m_read->SetClickHandler(nullptr);
    }

    void MaskedInputDemo::Attach(LUI::Window& window)
    {
        const wchar_t* values[] = {L"192.168.1.10",
                                   L"abcde12345fghij67890",
                                   L"f81d4fae-7dec-11d0-a765-00a0c91e6bf6",
                                   L"00:1A:2B:3C:4D:5E",
                                   L"000123",
                                   L"2024-02-29",
                                   L"2001:db8::1",
                                   L"01012345678",
                                   L"AB26123456"};
        for (int i = 0; i < 9; ++i)
        {
            wchar_t name[48]{};
            swprintf_s(name, 48, L"maskInput%d", i);
            Sample& s = m_samples[i];
            s.input = dynamic_cast<LUI::TextBox*>(window.FindName(name));
            swprintf_s(name, 48, L"maskFeedback%d", i);
            s.feedback = dynamic_cast<LUI::TextBlock*>(window.FindName(name));
            s.valid = values[i];
            if (s.input)
            {
                s.input->SetTextChangedHandler(&Changed, &s);
                s.input->SetInputRejectedHandler(&Rejected, &s);
                Describe(s);
            }
        }
        m_clear = dynamic_cast<LUI::Button*>(window.FindName(L"maskClearButton"));
        m_load = dynamic_cast<LUI::Button*>(window.FindName(L"maskLoadButton"));
        m_read = dynamic_cast<LUI::Button*>(window.FindName(L"maskReadButton"));
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"maskSummary"));
        if (m_clear)
            m_clear->SetClickHandler(&ClearAll, this);
        if (m_load)
            m_load->SetClickHandler(&LoadAll, this);
        if (m_read)
            m_read->SetClickHandler(&ReadAll, this);
    }

    void MaskedInputDemo::Describe(Sample& s)
    {
        if (!s.input || !s.feedback)
            return;
        LKT::String text(L"Text (not committed): ");
        text.Append(s.input->Text().IsEmpty() ? L"<empty>" : s.input->Text().CStr());
        text.Append(s.input->IsMaskComplete() ? L" | Slots/groups complete" : L" | Incomplete");
        s.feedback->SetText(text);
    }

    void MaskedInputDemo::Changed(LUI::TextBox&, void* context)
    {
        if (context)
            Describe(*static_cast<Sample*>(context));
    }

    void MaskedInputDemo::Rejected(LUI::TextBox&, LUI::InputValidationError, void* context)
    {
        Sample* s = static_cast<Sample*>(context);
        if (s && s->feedback)
            s->feedback->SetText(L"Rejected atomically: existing slots and selection were preserved.");
    }

    void MaskedInputDemo::ClearAll(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        MaskedInputDemo* self = static_cast<MaskedInputDemo*>(context);
        if (!self)
            return;
        for (int i = 0; i < 9; ++i)
            if (self->m_samples[i].input)
                self->m_samples[i].input->Clear();
        if (self->m_status)
            self->m_status->SetText(L"Values cleared; faint examples and fixed separators remain visible.");
    }

    void MaskedInputDemo::LoadAll(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        MaskedInputDemo* self = static_cast<MaskedInputDemo*>(context);
        if (!self)
            return;
        for (int i = 0; i < 9; ++i)
            if (self->m_samples[i].input)
                self->m_samples[i].input->TrySetText(self->m_samples[i].valid);
        if (self->m_status)
            self->m_status->SetText(
                L"Loaded real values. Unused IPv4 cells stay blank; hints are never appended to a value.");
    }

    void MaskedInputDemo::ReadAll(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        MaskedInputDemo* self = static_cast<MaskedInputDemo*>(context);
        if (!self)
            return;
        int accepted = 0;
        for (int i = 0; i < 9; ++i)
        {
            Sample& s = self->m_samples[i];
            if (!s.input)
                continue;
            LKT::String value;
            if (s.input->TryGetInputValue(value))
            {
                ++accepted;
                if (s.feedback)
                    s.feedback->SetText(LKT::String(L"Accepted value: ") + value);
            }
            else if (s.feedback)
                s.feedback->SetText(s.input->ValidationMessage());
        }
        if (self->m_status)
        {
            wchar_t message[80]{};
            swprintf_s(message, 80, L"%d / 9 complete and valid values. Example hints are never returned.", accepted);
            self->m_status->SetText(message);
        }
    }
}
