#pragma once

#include <LumaUI/UI/ItemsControl.h>

namespace LUI
{
    class Selector : public ItemsControl
    {
    public:
        typedef void (*SelectionChangedHandler)(Selector& sender, int oldIndex, int newIndex, void* context);

        Selector()
        {
            SetFocusable(true);
        }

        ~Selector() override = default;

        virtual bool SetSelectedIndex(int index);

        int SelectedIndex() const noexcept
        {
            return m_selectedIndex;
        }

        const LKT::String* SelectedItem() const noexcept;

        void SetSelectionChangedHandler(SelectionChangedHandler handler, void* context = nullptr) noexcept
        {
            if (!CheckAccess())
                return;
            m_selectionChanged = handler;
            m_selectionContext = context;
        }

    protected:
        int m_selectedIndex = -1;
        SelectionChangedHandler m_selectionChanged = nullptr;
        void* m_selectionContext = nullptr;
    };
}
