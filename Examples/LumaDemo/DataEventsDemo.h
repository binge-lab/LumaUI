#pragma once
#include <LumaUI/Window/Window.h>
#include <LumaUI/Core/Property.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/CheckBox.h>
#include <LumaUI/UI/Slider.h>
#include <LumaUI/UI/ComboBox.h>
#include <LumaUI/UI/DataGrid.h>
#include <LumaUI/UI/Button.h>

namespace LumaDemo
{
    // Explicit UI/model synchronization example. The source is borrowed by DataGrid
    // and detached before destruction. No database/network request is performed.
    class DataEventsDemo final : public LUI::IDataGridSource
    {
    public:
        ~DataEventsDemo();
        void Attach(LUI::Window& window);
        int RowCount() const noexcept override
        {
            return m_rows;
        }
        bool GetCellText(int row, int column, LKT::String& text) const override;

    private:
        static void Command(LUI::Button& sender, LUI::RoutedEventArgs&, void* context);
        static void Changed(LUI::UIElement& sender, const LKT::String& property, void* context);
        static void Input(LUI::UIElement& sender, LUI::InputEventKind kind,
                          const LUI::RoutedEventArgs& args, void* context);
        static void Selected(LUI::DataGrid& sender, int oldIndex, int newIndex, void* context);
        void Log(const LKT::String& message);
        void Save();
        void Restore();
        LUI::Window* m_window = nullptr;
        LUI::TextBox* m_name = nullptr;
        LUI::TextBox* m_email = nullptr;
        LUI::CheckBox* m_enabled = nullptr;
        LUI::Slider* m_level = nullptr;
        LUI::ComboBox* m_choice = nullptr;
        LUI::DataGrid* m_grid = nullptr;
        LUI::TextBlock* m_log = nullptr;
        LUI::Button* m_buttons[4]{};
        LKT::String m_savedName;
        LKT::String m_savedEmail;
        bool m_savedEnabled = false;
        double m_savedLevel = 0.0;
        int m_savedChoice = -1;
        bool m_hasSnapshot = false;
        int m_rows = 200;
        int m_revision = 1;
        unsigned int m_events = 0;
    };
}
