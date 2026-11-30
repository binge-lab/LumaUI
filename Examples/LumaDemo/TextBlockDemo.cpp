#include "TextBlockDemo.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/CheckBox.h>
#include <wchar.h>

namespace
{
    const wchar_t* const AlertNames[] = {L"alertInfo",
                                         L"alertSuccess",
                                         L"alertWarning",
                                         L"alertError",
                                         L"alertActions",
                                         L"alertFilled",
                                         L"alertBanner",
                                         L"alertLocked",
                                         L"alertNarrow",
                                         L"alertAlpha"};

    void Status(LUI::Window* window, const wchar_t* message)
    {
        if (!window)
            return;
        LUI::TextBlock* status = dynamic_cast<LUI::TextBlock*>(window->FindName(L"alertDemoStatus"));
        if (status)
            status->SetText(message);
    }

    bool Closing(LUI::TextBlock&, void* context)
    {
        LUI::Window* window = static_cast<LUI::Window*>(context);
        LUI::CheckBox* lock = window ? dynamic_cast<LUI::CheckBox*>(window->FindName(L"alertCloseLock")) : nullptr;
        if (lock && lock->IsChecked())
        {
            Status(window, L"Close was cancelled by AlertClosingHandler. Clear the checkbox to allow closing.");
            return false;
        }
        Status(window, L"Close accepted: fading and collapsing on the existing master timer.");
        return true;
    }

    void Closed(LUI::TextBlock&, void* context)
    {
        Status(static_cast<LUI::Window*>(context),
               L"AlertClosedHandler fired. The object is retained; Restore alerts calls ResetAlert().");
    }

    void Action(LUI::TextBlock& sender, unsigned int command, void* context)
    {
        wchar_t message[224]{};
        swprintf_s(message,
                   224,
                   L"Action command %u from %s; actions do not automatically close the Alert.",
                   command,
                   sender.Name().CStr());
        Status(static_cast<LUI::Window*>(context), message);
    }

    void Restore(LUI::Button&, LUI::RoutedEventArgs&, void* context)
    {
        LUI::Window* window = static_cast<LUI::Window*>(context);
        if (!window)
            return;
        for (const wchar_t* name : AlertNames)
        {
            LUI::TextBlock* alert = dynamic_cast<LUI::TextBlock*>(window->FindName(name));
            if (alert)
                alert->ResetAlert();
        }
        Status(window, L"All closed alerts restored; original heights and margins were retained.");
    }
}

namespace LumaDemo
{
    void WireTextBlockDemo(LUI::Window& window)
    {
        for (const wchar_t* name : AlertNames)
        {
            LUI::TextBlock* alert = dynamic_cast<LUI::TextBlock*>(window.FindName(name));
            if (!alert)
                continue;
            alert->SetAlertClosingHandler(&Closing, &window);
            alert->SetAlertClosedHandler(&Closed, &window);
            alert->SetAlertActionHandler(&Action, &window);
        }
        LUI::Button* restore = dynamic_cast<LUI::Button*>(window.FindName(L"restoreAlertsButton"));
        if (restore)
            restore->SetClickHandler(&Restore, &window);
    }
}
