#pragma once
#include <LumaUI/UI/Panel.h>

namespace LUI
{
    class FloatPanel;
    class ScrollViewer;
    class TextBlock;
    class Button;
    class Icon;

    // Optional composition used by FloatPanel. It owns no window, timers or popup
    // state; applications can supply an arbitrary child layout instead.
    class FloatPanelContent final : public Panel
    {
    public:
        explicit FloatPanelContent(FloatPanel& owner);
        void Update();
        UIElement* InitialFocus() const noexcept;

    protected:
        Size MeasureOverride(const Size& available) override;
        void ArrangeOverride(const Size& size) override;
        void OnRender(RenderContext& context) override;

    private:
        static void ConfirmClicked(Button&, RoutedEventArgs&, void* context);
        static void CancelClicked(Button&, RoutedEventArgs&, void* context);
        static void CloseClicked(Button&, RoutedEventArgs&, void* context);
        static void ActionClicked(Button&, RoutedEventArgs&, void* context);
        float MeasureActions(float width);
        FloatPanel* m_owner;
        ScrollViewer* m_message;
        TextBlock* m_title;
        TextBlock* m_description;
        Button* m_ok;
        Button* m_cancel;
        Button* m_close;
        Button* m_action;
        Icon* m_icon;
        float m_actionsHeight = 0.0f;
        float m_textWidth = 0.0f;
        bool m_stacked = false;
        bool m_showClose = false;
    };
}
