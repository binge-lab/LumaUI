#include "InputFormatDemo.h"
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/Window/Window.h>
#include <wchar.h>

namespace LumaDemo
{
    namespace
    {
        struct Example
        {
            const wchar_t* valid;
            const wchar_t* invalid;
        };

        const Example examples[] = {
            {L"192.168.1.10", L"256.1.1.1"},
            {L"2001:0DB8:0:0:0:0:0:1", L"2001::db8::1"},
            {L"fe80::1%12", L"[::1]"},
            {L"192.168.1.5/24", L"192.168.1.1/33"},
            {L"2001:db8::/64", L"::1/129"},
            {L"10.0.0.0/8", L"10.0.0.0/-1"},
            {L"[2001:db8::1]:443", L"2001:db8::1:443"},
            {L"65535", L"65536"},
            {L"001a.2b3c.4d5e", L"00:1A:2B:3C:4D:ZZ"},
            {L"User+Tag@EXAMPLE.COM", L"user..name@example.com"},
            {L"+86 (10) 1234-5678 x123", L"+86 (10 12345678"},
            {L"+8613800000000", L"+01234567"},
            {L"EXAMPLE.COM", L"example..com"},
            {L"server-01", L"server_01"},
            {L"https://example.com:443/a%20b?q=1#section", L"https://example.com/%XX"},
            {L"{F81D4FAE-7DEC-11D0-A765-00A0C91E6BF6}", L"F81D4FAE-7DEC-11D0-A765-00A0C91E6BFZ"},
            {L"SN-2026-AB12", L"SN--2026"},
            {L"abcde12345fghij67890", L"ABCDE-1234!-FGHIJ-67890"},
            {L"100001", L"1000AB"},
            {L"01012345678", L"010-1234ABCD"},
            {L"AB121234", L"12AB-1234"},
            {L"000123", L"12345"},
            {L"00001234", L"123456"},
            {L"000123", L"+123"},
            {L"-42", L"4.2"},
            {L"12345678901234567890", L"-1"},
            {L"-12.75", L"12.7.5"},
            {L"0x12AbEF", L"0x12GH"},
            {L"#80112233", L"#12345G"},
            {L"Zm9v", L"Zh=="},
            {L"_w", L"+w=="},
            {L"2024-02-29", L"2025-02-29"},
            {L"23:59:01.125", L"24:00"},
            {L"2026-10-13T12:30:05+08:00", L"2026-02-29T12:30:05Z"},
            {L"1.2.3-beta.1+build.7", L"1.2.3-beta.01"},
            {L"PRJ-20261013", L"PRJ-12"},
        };
    }

    InputFormatDemo::~InputFormatDemo()
    {
        // The Demo object is declared after Window, so it detaches before the tree dies.
        for (int i = 0; i < m_count; ++i)
            if (m_samples[i].input)
            {
                m_samples[i].input->SetValidationChangedHandler(nullptr);
                m_samples[i].input->SetInputRejectedHandler(nullptr);
                m_samples[i].input->SetInputValidatorHandler(nullptr);
            }
        if (m_validButton)
            m_validButton->SetClickHandler(nullptr);
        if (m_invalidButton)
            m_invalidButton->SetClickHandler(nullptr);
        if (m_checkButton)
            m_checkButton->SetClickHandler(nullptr);
    }

    void InputFormatDemo::Attach(LUI::Window& window)
    {
        m_count = static_cast<int>(sizeof(examples) / sizeof(examples[0]));
        for (int i = 0; i < m_count; ++i)
        {
            wchar_t name[64]{};
            swprintf_s(name, 64, L"formatInput%d", i);
            Sample& s = m_samples[i];
            s.input = dynamic_cast<LUI::TextBox*>(window.FindName(name));
            swprintf_s(name, 64, L"formatFeedback%d", i);
            s.feedback = dynamic_cast<LUI::TextBlock*>(window.FindName(name));
            s.valid = examples[i].valid;
            s.invalid = examples[i].invalid;
            if (s.input)
            {
                s.input->SetValidationChangedHandler(&OnValidation, &s);
                s.input->SetInputRejectedHandler(&OnRejected, &s);
                if (s.input->InputFormat() == LUI::TextInputFormat::Custom)
                    s.input->SetInputValidatorHandler(&ProjectCode);
            }
        }
        m_summary = dynamic_cast<LUI::TextBlock*>(window.FindName(L"formatSummary"));
        m_validButton = dynamic_cast<LUI::Button*>(window.FindName(L"formatValidButton"));
        m_invalidButton = dynamic_cast<LUI::Button*>(window.FindName(L"formatInvalidButton"));
        m_checkButton = dynamic_cast<LUI::Button*>(window.FindName(L"formatCheckButton"));
        if (m_validButton)
            m_validButton->SetClickHandler(&OnLoadValid, this);
        if (m_invalidButton)
            m_invalidButton->SetClickHandler(&OnLoadInvalid, this);
        if (m_checkButton)
            m_checkButton->SetClickHandler(&OnCheck, this);
        Load(true);
    }

    void InputFormatDemo::OnValidation(LUI::TextBox&, const LUI::InputValidationResult& r, void* context)
    {
        Sample* s = static_cast<Sample*>(context);
        if (!s || !s->feedback)
            return;
        LKT::String message(LUI::InputFormatValidator::StateName(r.state));
        if (!r.message.IsEmpty())
        {
            message.Append(L" - ");
            message.Append(r.message);
        }
        s->feedback->SetText(message);
    }

    void InputFormatDemo::OnRejected(LUI::TextBox&, LUI::InputValidationError, void* context)
    {
        Sample* s = static_cast<Sample*>(context);
        if (s && s->feedback)
            s->feedback->SetText(L"Input rejected; the previous value and selection are unchanged.");
    }

    void InputFormatDemo::OnLoadValid(LUI::Button&, LUI::RoutedEventArgs&, void* c)
    {
        if (c)
            static_cast<InputFormatDemo*>(c)->Load(true);
    }

    void InputFormatDemo::OnLoadInvalid(LUI::Button&, LUI::RoutedEventArgs&, void* c)
    {
        if (c)
            static_cast<InputFormatDemo*>(c)->Load(false);
    }

    void InputFormatDemo::OnCheck(LUI::Button&, LUI::RoutedEventArgs&, void* c)
    {
        if (c)
            static_cast<InputFormatDemo*>(c)->CheckAll();
    }

    void InputFormatDemo::Load(bool valid)
    {
        for (int i = 0; i < m_count; ++i)
            if (m_samples[i].input)
                m_samples[i].input->SetText(valid ? m_samples[i].valid : m_samples[i].invalid);
        CheckAll();
    }

    void InputFormatDemo::CheckAll()
    {
        int valid = 0, total = 0;
        for (int i = 0; i < m_count; ++i)
            if (m_samples[i].input)
            {
                ++total;
                if (m_samples[i].input->CommitInput())
                    ++valid;
            }
        if (m_summary)
        {
            wchar_t text[160]{};
            swprintf_s(text,
                       160,
                       L"Accepted %d / %d. Validation is local syntax only; no network requests are made.",
                       valid,
                       total);
            m_summary->SetText(text);
        }
    }

    LUI::InputValidationState InputFormatDemo::ProjectCode(
        LUI::TextBox&, const LKT::String& s, bool final, LKT::String& error, void*)
    {
        bool ok = s.Length() == 12 && s.SubString(0, 4) == L"PRJ-";
        for (LKT::usize i = 4; ok && i < s.Length(); ++i)
            if (s[i] < L'0' || s[i] > L'9')
                ok = false;
        if (ok)
            return LUI::InputValidationState::Valid;
        error = L"Use PRJ- followed by eight digits.";
        return final ? LUI::InputValidationState::Invalid : LUI::InputValidationState::Incomplete;
    }
}
