#include "DataEventsDemo.h"
#include <wchar.h>

namespace LumaDemo
{
    DataEventsDemo::~DataEventsDemo()
    {
        for (LUI::Button* button : m_buttons)
            if (button)
                button->SetClickHandler(nullptr);
        LUI::UIElement* controls[] = {m_name, m_email, m_enabled, m_level, m_choice};
        for (LUI::UIElement* control : controls)
        {
            if (control)
            {
                control->SetPropertyChangedHandler(nullptr);
                control->SetInputEventHandler(nullptr);
            }
        }
        if (m_grid)
        {
            m_grid->SetSelectionChangedHandler(nullptr);
            m_grid->SetDataSource(nullptr);
        }
    }

    void DataEventsDemo::Attach(LUI::Window& window)
    {
        m_window = &window;
        m_name = dynamic_cast<LUI::TextBox*>(window.FindName(L"apiName"));
        m_email = dynamic_cast<LUI::TextBox*>(window.FindName(L"apiEmail"));
        m_enabled = dynamic_cast<LUI::CheckBox*>(window.FindName(L"apiEnabled"));
        m_level = dynamic_cast<LUI::Slider*>(window.FindName(L"apiLevel"));
        m_choice = dynamic_cast<LUI::ComboBox*>(window.FindName(L"apiChoice"));
        m_grid = dynamic_cast<LUI::DataGrid*>(window.FindName(L"apiGrid"));
        m_log = dynamic_cast<LUI::TextBlock*>(window.FindName(L"apiLog"));
        const wchar_t* names[] = {L"apiSave", L"apiRestore", L"apiRefresh", L"apiShrink"};
        for (unsigned int i = 0; i < 4; ++i)
        {
            m_buttons[i] = dynamic_cast<LUI::Button*>(window.FindName(names[i]));
            if (m_buttons[i])
                m_buttons[i]->SetClickHandler(&Command, this);
        }
        LUI::UIElement* controls[] = {m_name, m_email, m_enabled, m_level, m_choice};
        for (LUI::UIElement* control : controls)
        {
            if (control)
            {
                control->SetPropertyChangedHandler(&Changed, this);
                control->SetInputEventHandler(&Input, this);
            }
        }
        if (m_grid)
        {
            m_grid->SetDataSource(this, false);
            m_grid->SetSelectionChangedHandler(&Selected, this);
        }
        Log(L"Ready. Edit the form; chained and OneTime bindings are shown below. Snapshot stays in memory.");
    }

    bool DataEventsDemo::GetCellText(int row, int column, LKT::String& text) const
    {
        text.Clear();
        if (row < 0 || row >= m_rows || column < 0 || column > 2)
            return false;
        wchar_t value[100]{};
        if (column == 0)
            swprintf_s(value, 100, L"%d", row + 1);
        else if (column == 1)
            swprintf_s(value, 100, L"Record %03d", row + 1);
        else swprintf_s(value, 100, L"Revision %d", m_revision);
        text = value;
        return true;
    }

    void DataEventsDemo::Log(const LKT::String& message)
    {
        if (!m_log)
            return;
        wchar_t number[40]{};
        swprintf_s(number, 40, L"Event %u: ", ++m_events);
        m_log->SetText(LKT::String(number) + message);
    }

    void DataEventsDemo::Changed(LUI::UIElement& sender, const LKT::String& property, void* context)
    {
        DataEventsDemo* self = static_cast<DataEventsDemo*>(context);
        LKT::String value;
        const bool readable = LUI::PropertyEngine::Get(sender, property, value);
        self->Log(sender.Name() + L"." + property + L" = " +
                  (readable ? value : LKT::String(L"[use typed getter]")));
    }

    void DataEventsDemo::Input(LUI::UIElement& sender, LUI::InputEventKind kind,
                               const LUI::RoutedEventArgs&, void* context)
    {
        // Avoid turning pointer motion into a continuous text/paint workload.
        if (kind == LUI::InputEventKind::GotFocus)
            static_cast<DataEventsDemo*>(context)->Log(sender.Name() + L" received keyboard focus.");
        else if (kind == LUI::InputEventKind::KeyUp)
            static_cast<DataEventsDemo*>(context)->Log(sender.Name() + L" KeyUp observed.");
    }

    void DataEventsDemo::Selected(LUI::DataGrid& sender, int, int newIndex, void* context)
    {
        LKT::String value;
        if (sender.GetCellText(newIndex, 1, value))
            static_cast<DataEventsDemo*>(context)->Log(LKT::String(L"Selected source row: ") + value);
        else
            static_cast<DataEventsDemo*>(context)->Log(L"Selection cleared; no valid cell to read.");
    }

    void DataEventsDemo::Save()
    {
        if (!m_name || !m_email || !m_enabled || !m_level || !m_choice)
            return;
        if (!m_name->CommitInput() || !m_email->CommitInput())
        {
            Log(L"Validation failed. Model snapshot was NOT overwritten.");
            return;
        }
        m_savedName = m_name->Text();
        m_savedEmail = m_email->Text();
        m_savedEnabled = m_enabled->IsChecked();
        m_savedLevel = m_level->Value();
        m_savedChoice = m_choice->SelectedIndex();
        m_hasSnapshot = true;
        Log(L"Read all typed values into the local model snapshot. No file/database/network write.");
    }

    void DataEventsDemo::Restore()
    {
        if (!m_hasSnapshot)
        {
            Log(L"Create a snapshot first.");
            return;
        }
        m_name->SetText(m_savedName);
        m_email->SetText(m_savedEmail);
        m_enabled->SetChecked(m_savedEnabled);
        m_level->SetValue(m_savedLevel);
        m_choice->SetSelectedIndex(m_savedChoice);
        Log(L"Snapshot written back through typed setters; bindings updated automatically.");
    }

    void DataEventsDemo::Command(LUI::Button& sender, LUI::RoutedEventArgs&, void* context)
    {
        DataEventsDemo* self = static_cast<DataEventsDemo*>(context);
        if (sender.Name() == L"apiSave")
            self->Save();
        else if (sender.Name() == L"apiRestore")
            self->Restore();
        else if (sender.Name() == L"apiRefresh")
        {
            ++self->m_revision;
            if (self->m_grid)
                self->m_grid->RefreshDataSource();
            self->Log(L"Source revised and RefreshDataSource called; no data-row UI objects were created.");
        }
        else if (sender.Name() == L"apiShrink")
        {
            self->m_rows = self->m_rows > 5 ? 5 : 200;
            if (self->m_grid)
                self->m_grid->RefreshDataSource();
            self->Log(L"Source row count changed. Removed selected row clears selection.");
        }
    }
}
