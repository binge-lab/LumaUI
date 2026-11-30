#include "ProgressBarDemo.h"
#include <LumaUI/UI/ProgressBar.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/Window/Window.h>
#include <wchar.h>

namespace LumaDemo
{
    ProgressBarDemo::~ProgressBarDemo()
    {
        for (unsigned int i = 0; i < 6; ++i)
        {
            if (m_buttons[i])
                m_buttons[i]->SetClickHandler(nullptr, nullptr);
        }
    }

    void ProgressBarDemo::Attach(LUI::Window& window)
    {
        static const wchar_t* barNames[] = {
            L"progressLine", L"progressLineSteps", L"progressCircle",
            L"progressCircleSteps", L"progressHalf", L"progressHalfSteps"
        };
        static const wchar_t* buttonNames[] = {
            L"progressDecrease", L"progressIncrease", L"progressZero",
            L"progressHalfValue", L"progressFull", L"progressAnimationToggle"
        };
        for (unsigned int i = 0; i < 6; ++i)
        {
            m_bars[i] = dynamic_cast<LUI::ProgressBar*>(window.FindName(barNames[i]));
            m_buttons[i] = dynamic_cast<LUI::Button*>(window.FindName(buttonNames[i]));
            if (m_buttons[i])
                m_buttons[i]->SetClickHandler(&OnCommand, this);
        }
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"progressAnimationStatus"));
        UpdateStatus();
    }

    void ProgressBarDemo::OnCommand(LUI::Button& sender, LUI::RoutedEventArgs&, void* context)
    {
        ProgressBarDemo* self = static_cast<ProgressBarDemo*>(context);
        if (!self)
            return;
        unsigned int command = 6;
        for (unsigned int i = 0; i < 6; ++i)
        {
            if (self->m_buttons[i] == &sender)
            {
                command = i;
                break;
            }
        }
        switch (command)
        {
            case 0:
                self->m_value -= 10.0;
                break;
            case 1:
                self->m_value += 10.0;
                break;
            case 2:
                self->m_value = 0.0;
                break;
            case 3:
                self->m_value = 50.0;
                break;
            case 4:
                self->m_value = 100.0;
                break;
            case 5:
                self->m_animated = !self->m_animated;
                break;
            default:
                return;
        }
        if (self->m_value < 0.0)
            self->m_value = 0.0;
        if (self->m_value > 100.0)
            self->m_value = 100.0;
        for (unsigned int i = 0; i < 6; ++i)
        {
            if (self->m_bars[i])
            {
                self->m_bars[i]->SetAnimationEnabled(self->m_animated);
                self->m_bars[i]->SetValue(self->m_value);
            }
        }
        self->UpdateStatus();
    }

    void ProgressBarDemo::UpdateStatus()
    {
        wchar_t text[256]{};
        swprintf_s(text, 256,
                   L"Target: %.0f%%. %ls. Try +10 / -10 or reverse direction before the animation ends.",
                   m_value, m_animated ? L"500 ms transition, both directions" : L"Animation disabled");
        if (m_status)
            m_status->SetText(text);
        if (m_buttons[5])
            m_buttons[5]->SetText(m_animated ? L"Animation: on" : L"Animation: off");
    }
}
