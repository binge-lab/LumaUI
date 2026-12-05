#include "ReadmeCapture.h"
#include <LumaUI/UI/TabControl.h>
#include <LumaUI/UI/TabItem.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/ToggleButton.h>
#include <LumaUI/UI/CodeEditor.h>
#include <LumaUI/UI/Canvas.h>
#include <wchar.h>

namespace
{
    LUI::TabItem* SelectTab(LUI::UIElement* root, const wchar_t* header)
    {
        if (!root)
            return nullptr;
        if (LUI::TabControl* tabs = dynamic_cast<LUI::TabControl*>(root))
        {
            for (LKT::usize i = 0; i < tabs->ChildCount(); ++i)
            {
                LUI::TabItem* page = dynamic_cast<LUI::TabItem*>(tabs->ChildAt(i));
                if (page && ::wcscmp(page->Header().CStr(), header) == 0)
                {
                    tabs->SetSelectedIndex(static_cast<int>(i));
                    return page;
                }
            }
        }
        for (LKT::usize i = 0; i < root->AutomationChildCount(); ++i)
        {
            LUI::UIElement* child = root->AutomationChildAt(i);
            if (!root->PresentsChild(child))
                continue;
            if (LUI::TabItem* page = SelectTab(child, header))
                return page;
        }
        return nullptr;
    }

    void AddLabel(LUI::TabItem& page, const wchar_t* text)
    {
        LUI::TextBlock* label = new LUI::TextBlock();
        label->SetText(text);
        label->SetHeight(24);
        page.AddChild(label);
    }

    void AddReadmeSamples(LUI::TabControl& gallery)
    {
        LUI::TabItem* page = new LUI::TabItem();
        page->SetHeader(L"Readme samples");
        page->SetPadding({20, 12, 20, 12});
        page->SetSpacing(8);
        AddLabel(*page, L"ToggleButton - checked state on an ordinary button");
        LUI::ToggleButton* toggle = new LUI::ToggleButton();
        toggle->SetName(L"readmeToggle");
        toggle->SetText(L"Pinned");
        toggle->SetChecked(true);
        toggle->SetWidth(150);
        toggle->SetHeight(36);
        page->AddChild(toggle);

        AddLabel(*page, L"CodeEditor - standalone C++ editor");
        LUI::CodeEditor* code = new LUI::CodeEditor();
        code->SetName(L"readmeCodeEditor");
        code->SetHeight(200);
        code->SetLanguage(LUI::CodeLanguage::Cpp);
        code->SetShowLineNumbers(true);
        code->SetFoldingEnabled(true);
        code->SetText(L"#include <LumaUI/LumaUI.h>\n\nvoid Configure(LUI::Button& button)\n{\n    button.SetText(L\"Hello, LumaUI\");\n    button.SetWidth(160);\n}\n");
        page->AddChild(code);

        AddLabel(*page, L"Canvas - explicit child coordinates");
        LUI::Canvas* canvas = new LUI::Canvas();
        canvas->SetName(L"readmeCanvas");
        canvas->SetHeight(110);
        canvas->SetBackColor(LUI::Color::FromArgb(28, 56, 139, 253));
        for (int i = 0; i != 2; ++i)
        {
            LUI::Button* child = new LUI::Button();
            child->SetText(i == 0 ? L"Left 20 / Top 16" : L"Left 200 / Top 52");
            child->SetWidth(165);
            child->SetHeight(34);
            child->SetCanvasLeft(i == 0 ? 20.0f : 200.0f);
            child->SetCanvasTop(i == 0 ? 16.0f : 52.0f);
            canvas->AddChild(child);
        }
        page->AddChild(canvas);

        AddLabel(*page, L"Panel - base container; use a layout subclass to arrange children");
        LUI::Panel* panel = new LUI::Panel();
        panel->SetName(L"readmePanel");
        panel->SetHeight(56);
        panel->SetBackColor(LUI::Color::FromArgb(70, 19, 194, 194));
        page->AddChild(panel);
        gallery.AddChild(page);
    }

    bool SetTheme(LUI::Window& window, const wchar_t* name)
    {
        const wchar_t* const names[] = {L"Dark", L"Light", L"OceanBlue", L"NeonViolet", L"CrimsonEmber",
                                        L"MintTeal", L"SunsetSurf", L"OrchidHaze", L"SolarBloom", L"PearlSilk"};
        const wchar_t* const buttons[] = {L"themeDarkButton", L"themeLightButton", L"themeOceanButton",
                                          L"themeNeonButton", L"themeCrimsonButton", L"themeTealButton",
                                          L"themeSunsetButton", L"themeOrchidButton", L"themeSolarButton",
                                          L"themePearlButton"};
        for (int i = 0; i < 10; ++i)
        {
            if (::wcscmp(names[i], name) == 0)
            {
                LUI::Button* button = dynamic_cast<LUI::Button*>(window.FindName(buttons[i]));
                if (!button)
                    return false;
                window.ClearThemeAccent();
                // Reuse the registered Demo callback so themeStatus agrees with
                // the actual palette, including its human-readable theme label.
                button->PerformClick();
                return window.Theme() == static_cast<LUI::ThemeKind>(i);
            }
        }
        return false;
    }

    void Reveal(LUI::Window& window, LUI::UIElement* target)
    {
        if (!target)
            return;
        for (LUI::UIElement* node = target; node && node->Parent(); node = node->Parent())
        {
            if (LUI::TabControl* tabs = dynamic_cast<LUI::TabControl*>(node->Parent()))
            {
                for (LKT::usize i = 0; i < tabs->ChildCount(); ++i)
                    if (tabs->ChildAt(i) == node)
                        tabs->SetSelectedIndex(static_cast<int>(i));
            }
        }
        ::UpdateWindow(window.Handle());
        for (LUI::UIElement* node = target->Parent(); node; node = node->Parent())
        {
            LUI::ScrollViewer* scroll = dynamic_cast<LUI::ScrollViewer*>(node);
            if (!scroll)
                continue;
            const LUI::Rect item = target->Bounds();
            const LUI::Rect view = scroll->Bounds();
            if (item.y < view.y + 12 || item.y + item.height > view.y + view.height - 12)
                scroll->SetVerticalOffset(scroll->VerticalOffset() + item.y - view.y - 16);
            if (item.x < view.x + 12 || item.x + item.width > view.x + view.width - 12)
                scroll->SetHorizontalOffset(scroll->HorizontalOffset() + item.x - view.x - 16);
            ::UpdateWindow(window.Handle());
        }
    }
}

namespace LumaDemo
{
    ReadmeCapture::~ReadmeCapture()
    {
        if (m_hwnd && ::IsWindow(m_hwnd))
        {
            if (m_captureExclusionSuspended && m_window && m_window->FrostedGlassCaptureExclusionActive())
                ::SetWindowDisplayAffinity(m_hwnd, 0x00000011);
            ::RemoveWindowSubclass(m_hwnd, SubclassProc, 0x4C554D41);
        }
    }

    LRESULT CALLBACK ReadmeCapture::SubclassProc(HWND hwnd, UINT message, WPARAM command,
                                                 LPARAM cookie, UINT_PTR, DWORD_PTR context)
    {
        ReadmeCapture* self = reinterpret_cast<ReadmeCapture*>(context);
        if (self && message == WM_APP + 0x640 && cookie == 0x4C554D41)
        {
            if (command == 3 && self->m_window)
                return self->RefreshResult(*self->m_window) ? 1 : -1;
            if (command == 1)
            {
                if (!self->m_ready || !self->m_window || !self->m_window->FrostedGlassEnabled())
                    return -1;
                if (self->m_window->FrostedGlassWorkerBusy())
                    return 0;
                // Only this opt-in Demo HWND temporarily leaves capture exclusion.
                // The external driver restores it immediately after copying pixels.
                // No window movement or activation is requested in this interval.
                if (self->m_window->FrostedGlassCaptureExclusionActive() &&
                    !::SetWindowDisplayAffinity(hwnd, 0))
                    return -1;
                self->m_captureExclusionSuspended = true;
                return 1;
            }
            if (command == 2)
            {
                const bool restore = self->m_captureExclusionSuspended && self->m_window &&
                                     self->m_window->FrostedGlassCaptureExclusionActive();
                if (restore && !::SetWindowDisplayAffinity(hwnd, 0x00000011))
                    return -1;
                self->m_captureExclusionSuspended = false;
                return 1;
            }
        }
        if (self && message == WM_NCDESTROY)
        {
            ::RemoveWindowSubclass(hwnd, SubclassProc, 0x4C554D41);
            self->m_hwnd = nullptr;
        }
        return ::DefSubclassProc(hwnd, message, command, cookie);
    }

    bool ReadmeCapture::ReadValue(const wchar_t* key, wchar_t* output, unsigned int capacity) const
    {
        return ::GetPrivateProfileStringW(L"capture", key, L"", output, capacity, m_request) < capacity - 1;
    }

    void ReadmeCapture::Configure(LUI::Window& window, const wchar_t* commandLine)
    {
        if (!commandLine)
            return;
        while (*commandLine == L' ' || *commandLine == L'\t')
            ++commandLine;
        const wchar_t prefix[] = L"--readme-capture=";
        const unsigned int prefixLength = static_cast<unsigned int>(sizeof(prefix) / sizeof(wchar_t) - 1);
        if (::wcsncmp(commandLine, prefix, prefixLength) != 0)
            return;
        m_requested = true;
        const wchar_t* path = commandLine + prefixLength;
        const bool quoted = *path == L'"';
        if (quoted)
            ++path;
        unsigned int count = 0;
        while (path[count] && (!quoted || path[count] != L'"') && count + 1 < 2048)
        {
            m_request[count] = path[count];
            ++count;
        }
        if (count == 0 || count + 1 == 2048 || (quoted && path[count] != L'"'))
            return;
        if (!ReadValue(L"Result", m_result, 2048) || !m_result[0])
            return;
        wchar_t page[256]{}, theme[64]{}, nested[1024]{}, glass[8]{};
        if (!ReadValue(L"Page", page, 256) || !ReadValue(L"Theme", theme, 64) ||
            !ReadValue(L"SubTabs", nested, 1024) || !ReadValue(L"Target", m_target, 256) ||
            !ReadValue(L"Action", m_action, 256) || !ReadValue(L"Glass", glass, 8))
        {
            ::wcscpy_s(m_error, 256, L"Capture selector is too long.");
            return;
        }
        LUI::TabControl* gallery = dynamic_cast<LUI::TabControl*>(window.FindName(L"galleryTabs"));
        if (!gallery || !SetTheme(window, theme))
        {
            ::wcscpy_s(m_error, 256, L"Gallery or exact ThemeKind name is unavailable.");
            return;
        }
        if (::wcscmp(page, L"Readme samples") == 0)
            AddReadmeSamples(*gallery);
        LUI::TabItem* selected = SelectTab(gallery, page);
        if (!selected)
        {
            ::wcscpy_s(m_error, 256, L"Requested gallery page is unavailable.");
            return;
        }
        wchar_t* part = nested;
        while (*part)
        {
            wchar_t* separator = ::wcschr(part, L'|');
            if (separator)
                *separator = 0;
            selected = SelectTab(selected, part);
            if (!selected)
            {
                ::wcscpy_s(m_error, 256, L"Requested nested tab is unavailable.");
                return;
            }
            if (!separator)
                break;
            part = separator + 1;
        }
        window.SetFpsOverlayEnabled(false);
        const bool enableGlass = glass[0] == L'1';
        LUI::Button* frostButton = dynamic_cast<LUI::Button*>(window.FindName(
            enableGlass ? L"frostEnableButton" : L"frostDisableButton"));
        if (!frostButton)
        {
            ::wcscpy_s(m_error, 256, L"The Demo Glass command button is unavailable.");
            return;
        }
        // These ordinary callbacks update frostStatus along with the setting.
        // An enabled setting still does not prove a captured/blurred bitmap exists.
        frostButton->PerformClick();
        if (window.FrostedGlassEnabled() != enableGlass)
        {
            ::wcscpy_s(m_error, 256, L"The Demo Glass command did not apply its requested state.");
            return;
        }
        m_window = &window;
        m_hwnd = window.Handle();
        if (!::SetWindowSubclass(m_hwnd, SubclassProc, 0x4C554D41, reinterpret_cast<DWORD_PTR>(this)))
        {
            m_hwnd = nullptr;
            ::wcscpy_s(m_error, 256, L"Unable to attach the opt-in screenshot protocol.");
            return;
        }
        // Fit the current monitor, leaving desktop pixels visible around Glass.
        RECT work{};
        if (::SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0))
        {
            const int availableWidth = work.right - work.left - 32;
            const int availableHeight = work.bottom - work.top - 32;
            const int desiredWidth = static_cast<int>(1700.0f * window.DpiScale());
            const int desiredHeight = static_cast<int>(1000.0f * window.DpiScale());
            const int width = availableWidth < desiredWidth ? availableWidth : desiredWidth;
            const int height = availableHeight < desiredHeight ? availableHeight : desiredHeight;
            window.SetScreenBounds(work.left + 16, work.top + 16, width, height);
        }
        m_ready = true;
    }

    void ReadmeCapture::Complete(LUI::Window& window)
    {
        if (!m_requested || !m_result[0])
            return;
        if (m_ready)
        {
            LUI::UIElement* target = m_target[0] ? window.FindName(m_target) : nullptr;
            if (m_target[0] && !target)
            {
                ::wcscpy_s(m_error, 256, L"Requested named example is unavailable.");
                m_ready = false;
            }
            Reveal(window, target);
            if (m_ready && m_action[0])
            {
                LUI::Button* action = dynamic_cast<LUI::Button*>(window.FindName(m_action));
                if (!action)
                {
                    ::wcscpy_s(m_error, 256, L"Requested action is not an available Button.");
                    m_ready = false;
                }
                else
                {
                    Reveal(window, action);
                    const LUI::Rect actionBounds = action->Bounds();
                    POINT point = window.ClientDipToScreen({actionBounds.x + actionBounds.width * 0.5f,
                                                           actionBounds.y + actionBounds.height * 0.5f});
                    if (actionBounds.width <= 0 || actionBounds.height <= 0 ||
                        !::ScreenToClient(window.Handle(), &point))
                    {
                        ::wcscpy_s(m_error, 256, L"Requested action has no usable visible bounds.");
                        m_ready = false;
                    }
                    else
                    {
                        // Real Window input also handles FloatPanel Trigger=Click;
                        // Button::PerformClick alone does not traverse that route.
                        const LPARAM position = MAKELPARAM(point.x, point.y);
                        ::SendMessageW(window.Handle(), WM_MOUSEMOVE, 0, position);
                        ::SendMessageW(window.Handle(), WM_LBUTTONDOWN, MK_LBUTTON, position);
                        ::SendMessageW(window.Handle(), WM_LBUTTONUP, 0, position);
                    }
                }
            }
            ::UpdateWindow(window.Handle());
        }
        // Drawer and other presentation animations have not pumped yet. The
        // external driver requests final geometry after the normal message loop settles.
        WriteResult(window, m_ready ? L"configured" : L"failed");
    }

    bool ReadmeCapture::RefreshResult(LUI::Window& window)
    {
        if (!m_ready)
        {
            WriteResult(window, L"failed");
            return false;
        }
        ::UpdateWindow(window.Handle());
        LUI::UIElement* target = m_target[0] ? window.FindName(m_target) : nullptr;
        bool visible = !m_target[0];
        if (target)
        {
            const LUI::Rect item = target->Bounds();
            const POINT start = window.ClientDipToScreen({item.x, item.y});
            const POINT end = window.ClientDipToScreen({item.x + item.width, item.y + item.height});
            RECT client{};
            POINT origin{};
            visible = item.width > 0 && item.height > 0 && target->WasRenderedInCurrentWindowPass() &&
                      ::GetClientRect(window.Handle(), &client) && ::ClientToScreen(window.Handle(), &origin);
            visible = visible && start.x >= origin.x - 1 && start.y >= origin.y - 1 &&
                      end.x <= origin.x + client.right + 1 && end.y <= origin.y + client.bottom + 1;
            for (LUI::UIElement* node = target->Parent(); visible && node; node = node->Parent())
            {
                if (!dynamic_cast<LUI::ScrollViewer*>(node))
                    continue;
                const LUI::Rect viewport = node->Bounds();
                visible = item.x >= viewport.x - 1 && item.y >= viewport.y - 1 &&
                          item.x + item.width <= viewport.x + viewport.width + 1 &&
                          item.y + item.height <= viewport.y + viewport.height + 1;
            }
        }
        if (!visible)
            ::wcscpy_s(m_error, 256, L"Named example is hidden, animating or clipped. Use a larger desktop or lower display scaling.");
        else
            m_error[0] = 0;
        WriteResult(window, visible ? L"ready" : L"failed");
        return visible;
    }

    void ReadmeCapture::WriteResult(LUI::Window& window, const wchar_t* status)
    {
        LUI::UIElement* target = m_target[0] ? window.FindName(m_target) : nullptr;
        const LUI::Rect rect = target ? target->Bounds() : LUI::Rect{};
        const POINT origin = window.ClientDipToScreen({rect.x, rect.y});
        const POINT corner = window.ClientDipToScreen({rect.x + rect.width, rect.y + rect.height});
        wchar_t output[2048]{};
        const int length = ::swprintf_s(output, 2048,
            L"status=%ls\r\nerror=%ls\r\npid=%lu\r\ndpi=%u\r\n"
            L"target_x=%ld\r\ntarget_y=%ld\r\ntarget_width=%ld\r\ntarget_height=%ld\r\n"
            L"glass_enabled=%u\r\nglass_visual_verified=0\r\n",
            status, m_error, ::GetCurrentProcessId(), window.Dpi(), origin.x, origin.y,
            corner.x - origin.x, corner.y - origin.y, window.FrostedGlassEnabled() ? 1u : 0u);
        if (length <= 0)
            return;
        HANDLE file = ::CreateFileW(m_result, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                    CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return;
        const wchar_t bom = 0xFEFF;
        DWORD written = 0;
        ::WriteFile(file, &bom, sizeof(bom), &written, nullptr);
        ::WriteFile(file, output, static_cast<DWORD>(length * sizeof(wchar_t)), &written, nullptr);
        ::CloseHandle(file);
    }
}
