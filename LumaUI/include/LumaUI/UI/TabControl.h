#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/TabItem.h>
#include <LumaKit/Text/String.h>

namespace LUI
{
    class TabControl final : public Panel
    {
    public:
        bool PresentsChild(const UIElement* child) const noexcept override
        {
            return ChildAt(static_cast<LKT::usize>(SelectedIndex())) == child;
        }
        typedef void (*HeaderHoverChangedHandler)(TabControl& sender, int oldIndex, int newIndex, void* context);

        void SetHeaderHoverChangedHandler(HeaderHoverChangedHandler handler, void* context = nullptr) noexcept
        {
            m_headerHoverChanged = handler;
            m_headerHoverContext = context;
        }

        int HoveredHeaderIndex() const noexcept
        {
            return m_hoverHeader.index;
        }
        TabHeaderPart HoveredHeaderPart() const noexcept
        {
            return m_hoverHeader.part;
        }
        CursorKind QueryCursor(Point point) const noexcept override;
        bool AcceptsPointerAction(Point point) const noexcept override;
        void OnMouseEnter(MouseEventArgs& args) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseUp(MouseEventArgs& args) override;
        void OnMouseCaptureLost() override;
        void OnOwnedPopupClosed() override;

        bool WantsPopupOwnerPointerRouting() const noexcept override
        {
            return true;
        }
        void SetHoverBackColor(const Color& value) override
        {
            if (CheckAccess())
            {
                m_headerAppearance.hoverBack = value;
                m_headerAppearance.hasHoverBack = true;
                InvalidateVisual();
            }
        }

        Color HoverBackColor() const noexcept override
        {
            return m_headerAppearance.hoverBack;
        }
        void SetHoverTextColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_headerAppearance.hoverText = value;
                m_headerAppearance.hasHoverText = true;
                InvalidateVisual();
            }
        }

        Color HoverTextColor() const noexcept
        {
            return m_headerAppearance.hoverText;
        }
        void SetHoverBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_headerAppearance.hoverBorder = value;
                m_headerAppearance.hasHoverBorder = true;
                InvalidateVisual();
            }
        }

        Color HoverBorderColor() const noexcept
        {
            return m_headerAppearance.hoverBorder;
        }
        void SetPressedBackColor(const Color& value) override
        {
            if (CheckAccess())
            {
                m_headerAppearance.pressedBack = value;
                m_headerAppearance.hasPressedBack = true;
                InvalidateVisual();
            }
        }

        Color PressedBackColor() const noexcept override
        {
            return m_headerAppearance.pressedBack;
        }
        void SetPressedTextColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_headerAppearance.pressedText = value;
                m_headerAppearance.hasPressedText = true;
                InvalidateVisual();
            }
        }

        Color PressedTextColor() const noexcept
        {
            return m_headerAppearance.pressedText;
        }
        void SetPressedBorderColor(const Color& value) noexcept override
        {
            if (CheckAccess())
            {
                m_headerAppearance.pressedBorder = value;
                m_headerAppearance.hasPressedBorder = true;
                InvalidateVisual();
            }
        }

        Color PressedBorderColor() const noexcept
        {
            return m_headerAppearance.pressedBorder;
        }
        const TabHeaderAppearance& HeaderAppearance() const noexcept
        {
            return m_headerAppearance;
        }
        typedef void (*SelectionChangedHandler)(TabControl& sender, int oldIndex, int newIndex, void* context);
        typedef TabItem* (*AddRequestedHandler)(TabControl& sender, void* context);
        typedef bool (*CloseRequestedHandler)(TabControl& sender, int index, void* context);
        typedef void (*HeaderMenuInvokedHandler)(
            TabControl& sender, int tabIndex, int menuIndex, const LKT::String& text, void* context);
        TabControl();
        void SetSelectedIndex(int value);

        int SelectedIndex() const noexcept
        {
            return m_selectedIndex;
        }
        void SetHeaderHeight(float value) noexcept
        {
            if (CheckAccess())
            {
                m_headerHeight = value < 28.0f ? 28.0f : value;
                InvalidateLayout();
            }
        }

        void SetHeaderMinWidth(float value) noexcept
        {
            if (CheckAccess())
            {
                m_headerMinWidth = value < 48.0f ? 48.0f : value;
                InvalidateLayout();
            }
        }

        void SetHeaderWidth(float value) noexcept
        {
            if (CheckAccess())
            {
                m_fixedHeaderWidth = value > 0.0f ? value : -1.0f;
                InvalidateLayout();
            }
        }

        float HeaderWidth() const noexcept
        {
            return m_fixedHeaderWidth;
        }
        void SetTabType(TabType value) noexcept
        {
            if (CheckAccess())
            {
                m_type = value;
                m_selectionIndicatorValid = false;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetPlacement(TabPlacement value) noexcept
        {
            if (CheckAccess())
            {
                m_placement = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetTabSize(TabSize value) noexcept
        {
            if (CheckAccess())
            {
                m_size = value;
                m_headerHeight = value == TabSize::Small ? 32.0f : (value == TabSize::Large ? 48.0f : 40.0f);
                InvalidateLayout();
            }
        }

        void SetCentered(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_centered = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetEditable(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_editable = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetShowAddButton(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showAddButton = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        bool Editable() const noexcept
        {
            return m_editable;
        }
        bool ShowAddButton() const noexcept
        {
            return m_showAddButton;
        }
        TabItem* AddTab(TabItem* item);
        TabItem* AddTab(const LKT::String& header);
        bool CloseTab(int index);

        float HeaderMinWidth() const noexcept
        {
            return m_headerMinWidth;
        }
        TabType TypeMode() const noexcept
        {
            return m_type;
        }
        TabPlacement Placement() const noexcept
        {
            return m_placement;
        }
        float SelectionIndicatorX() const noexcept
        {
            return m_selectionX;
        }
        float SelectionIndicatorY() const noexcept
        {
            return m_selectionY;
        }
        float SelectionIndicatorWidth() const noexcept
        {
            return m_selectionWidth;
        }
        float SelectionIndicatorHeight() const noexcept
        {
            return m_selectionHeight;
        }
        void SetSelectionIndicatorX(float value) noexcept
        {
            m_selectionX = value;
            InvalidateVisual();
        }

        void SetSelectionIndicatorY(float value) noexcept
        {
            m_selectionY = value;
            InvalidateVisual();
        }

        void SetSelectionIndicatorWidth(float value) noexcept
        {
            m_selectionWidth = value;
            InvalidateVisual();
        }

        void SetSelectionIndicatorHeight(float value) noexcept
        {
            m_selectionHeight = value;
            InvalidateVisual();
        }

        void SetSelectionChangedHandler(SelectionChangedHandler handler, void* context = nullptr) noexcept
        {
            m_changed = handler;
            m_context = context;
        }

        void SetAddRequestedHandler(AddRequestedHandler handler, void* context = nullptr) noexcept
        {
            m_addRequested = handler;
            m_addContext = context;
        }

        void SetCloseRequestedHandler(CloseRequestedHandler handler, void* context = nullptr) noexcept
        {
            m_closeRequested = handler;
            m_closeContext = context;
        }

        void SetHeaderMenuInvokedHandler(HeaderMenuInvokedHandler handler, void* context = nullptr) noexcept
        {
            m_headerMenuInvoked = handler;
            m_headerMenuContext = context;
        }

        UIElement* HitTest(Point point) override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        bool ProcessAccessKey(wchar_t key) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        TabHeaderHit HeaderHitAt(Point point) const noexcept;
        bool HeaderHitEnabled(const TabHeaderHit& hit) const noexcept;
        void SetHeaderHover(const TabHeaderHit& hit);
        void QueueHeaderPointerRefresh() noexcept;
        bool HeaderHitPressed(const TabHeaderHit& hit) const noexcept;
        Rect HeaderIconRect(int index) const noexcept;
        TabHeaderAppearance ResolveHeaderAppearance(int index) const noexcept;
        float HeaderBackAlpha() const noexcept;
        void PaintHeaderBack(RenderContext& context,
                             const Rect& rect,
                             int index,
                             bool selected,
                             bool hot,
                             bool pressed,
                             bool auxiliary) const;
        void PaintHeaderGap(RenderContext& context, const Rect& area, const Rect& cut) const;
        Color HeaderStateText(int index, bool selected, bool hot, bool pressed, bool enabled) const noexcept;
        Color HeaderStateBorder(int index, bool hot, bool pressed) const noexcept;
        void PaintHeaderButton(RenderContext& context,
                               const Rect& rect,
                               const wchar_t* icon,
                               const TabHeaderHit& hit,
                               bool enabled,
                               bool selected,
                               bool menuOpen = false) const;
        TabHeaderHit m_hoverHeader{};
        TabHeaderHit m_pressedHeader{};
        TabItem* m_pressedHeaderItem = nullptr; // Identity check prevents a close from hitting a replacement tab.
        HeaderHoverChangedHandler m_headerHoverChanged = nullptr;
        void* m_headerHoverContext = nullptr;
        TabHeaderAppearance m_headerAppearance;
        int HeaderIndexAt(Point point) const noexcept;
        int HeaderColumnCount() const noexcept;
        int HeaderRowCount() const noexcept;
        float HeaderAreaExtent() const noexcept;
        Rect HeaderStripRect() const noexcept;
        Rect HeaderRect(int index) const noexcept;
        Rect HeaderViewportRect() const noexcept;
        float HeaderContentLength() const noexcept;
        float HeaderItemExtent(int index) const noexcept;
        float HeaderItemStart(int index) const noexcept;
        float MaximumHeaderScroll() const noexcept;
        void ClampHeaderScroll() noexcept;
        void EnsureSelectedHeaderVisible() noexcept;
        bool HeaderOverflow() const noexcept;
        Rect HeaderScrollBackwardRect() const noexcept;
        Rect HeaderScrollForwardRect() const noexcept;
        int AdjacentEnabledTabIndex(int from, int direction) const noexcept;
        int PageEnabledTabIndex(int from, int direction) const noexcept;
        bool MoveSelectedTab(int direction);
        bool MoveSelectedTabPage(int from, int direction);
        void ClearHeaderClickState() noexcept;
        Rect HeaderCloseRect(int index) const noexcept;
        Rect HeaderMenuButtonRect(int index) const noexcept;
        void ShowHeaderMenu(int index);
        static void OnHeaderMenuCommand(unsigned int commandId, void* context);
        Rect AddButtonRect() const noexcept;
        Rect ContentRect() const noexcept;
        Rect IndicatorTargetRect(int index) const noexcept;
        void SyncSelectionIndicator(bool animate);
        int m_selectedIndex = 0;
        float m_headerHeight = 40.0f;
        float m_headerMinWidth = 72.0f;
        float m_fixedHeaderWidth = -1.0f;
        float m_selectionX = 0.0f;
        float m_selectionY = 0.0f;
        float m_selectionWidth = 0.0f;
        float m_selectionHeight = 0.0f;
        bool m_selectionIndicatorValid = false;
        bool m_centered = false;
        bool m_editable = false;
        bool m_showAddButton = true;
        float m_headerScrollOffset = 0.0f;
        TabType m_type = TabType::Line;
        TabPlacement m_placement = TabPlacement::Top;
        TabSize m_size = TabSize::Middle;
        unsigned long long m_selectionAnimationUntil = 0;
        SelectionChangedHandler m_changed = nullptr;
        void* m_context = nullptr;
        AddRequestedHandler m_addRequested = nullptr;
        void* m_addContext = nullptr;
        CloseRequestedHandler m_closeRequested = nullptr;
        void* m_closeContext = nullptr;
        HeaderMenuInvokedHandler m_headerMenuInvoked = nullptr;
        void* m_headerMenuContext = nullptr;
        int m_openHeaderMenu = -1;
        int m_lastHeaderStepDirection = 0;
        int m_lastHeaderStepBaseIndex = -1;
        unsigned long long m_lastHeaderStepTick = 0;
    };
}
