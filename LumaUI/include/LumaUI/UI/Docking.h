#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

namespace LUI
{
    enum class DockSide
    {
        Left,
        Right,
        Top,
        Bottom,
        Center,
        Float
    };

    class DockManager;

    class DockPane final : public Panel
    {
    public:
        DockPane();

        void SetTitle(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_title = value;
                InvalidateVisual();
            }
        }

        void SetTitle(const wchar_t* value)
        {
            SetTitle(LKT::String(value));
        }

        const LKT::String& Title() const noexcept
        {
            return m_title;
        }

        void SetDockSide(DockSide value) noexcept
        {
            if (CheckAccess())
            {
                m_side = value;
                InvalidateLayout();
            }
        }

        DockSide Side() const noexcept
        {
            return m_side;
        }

        void SetPreferredSize(float value) noexcept
        {
            if (CheckAccess())
            {
                m_preferredSize = value < 96.0f ? 96.0f : value;
                InvalidateLayout();
            }
        }

        float PreferredSize() const noexcept
        {
            return m_preferredSize;
        }

        void SetFloatRect(const Rect& value) noexcept
        {
            if (CheckAccess())
                m_floatRect = value;
        }

        const Rect& FloatRect() const noexcept
        {
            return m_floatRect;
        }

        void SetClosable(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_closable = value;
                InvalidateVisual();
            }
        }

        void SetPinnable(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_pinnable = value;
                InvalidateVisual();
            }
        }

        bool Closable() const noexcept
        {
            return m_closable;
        }

        bool Pinnable() const noexcept
        {
            return m_pinnable;
        }

        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        friend class DockManager;
        Rect TitleRect() const noexcept;
        Rect CloseRect() const noexcept;
        Rect PinRect() const noexcept;
        LKT::String m_title = L"Dock Pane";
        DockSide m_side = DockSide::Left;
        float m_preferredSize = 240.0f;
        Rect m_floatRect{80.0f, 70.0f, 320.0f, 220.0f};
        bool m_closable = true;
        bool m_pinnable = true;
        bool m_dragging = false;
        Point m_dragStart{};
    };

    class DockManager final : public Panel
    {
    public:
        DockManager();
        ~DockManager() override;
        void BeginDockDrag(DockPane* pane, Point point) noexcept;
        void UpdateDockDrag(Point point) noexcept;
        void EndDockDrag(Point point) noexcept;
        void CancelDockDrag() noexcept;

        DockPane* ActiveDragPane() const noexcept
        {
            return m_dragPane;
        }

        DockSide PreviewSide() const noexcept
        {
            return m_previewSide;
        }

        bool ClosePane(DockPane* pane);

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        DockSide SideAt(Point point) const noexcept;
        Rect PreviewRect(DockSide side) const noexcept;
        DockPane* m_dragPane = nullptr;
        DockSide m_previewSide = DockSide::Float;
        Point m_lastDrag{};
        LKT::PointerArray m_retiredPanes;
    };
}
