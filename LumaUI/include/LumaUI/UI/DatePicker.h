#pragma once

#include <LumaUI/UI/Control.h>

namespace LUI
{
    struct DateValue
    {
        int year = 0;
        int month = 0;
        int day = 0;
        bool IsValid() const noexcept;
    };

    class DatePicker final : public Control
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*DateChangedHandler)(DatePicker& sender, const DateValue& date, void* context);

        DatePicker();
        void SetDate(const DateValue& value);

        const DateValue& Date() const noexcept
        {
            return m_date;
        }

        bool SetValue(const LKT::String& value);
        LKT::String Value() const;
        void Clear();

        void SetDateChangedHandler(DateChangedHandler handler, void* context = nullptr) noexcept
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
        DateValue m_date{};
        DateChangedHandler m_changed = nullptr;
        void* m_changedContext = nullptr;
    };
}
