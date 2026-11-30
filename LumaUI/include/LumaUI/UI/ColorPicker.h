#pragma once

#include <LumaUI/UI/Control.h>

namespace LUI
{
    class ColorPicker final : public Control
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*ColorChangedHandler)(ColorPicker& sender, const Color& color, void* context);

        ColorPicker();
        void SetColor(const Color& value);

        const Color& SelectedColor() const noexcept
        {
            return m_color;
        }

        void SetValue(const LKT::String& value);
        LKT::String Value() const;

        void SetColorChangedHandler(ColorChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_changed = handler;
                m_changedContext = context;
            }
        }

        void SetOpen(bool value);
        bool IsOpen() const noexcept;

        void OnMouseDown(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void OnRender(RenderContext& context) override;

    private:
        Color m_color = Color::FromRgb(124, 58, 237);
        ColorChangedHandler m_changed = nullptr;
        void* m_changedContext = nullptr;
    };
}
