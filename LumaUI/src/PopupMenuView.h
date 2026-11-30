#pragma once

#include <LumaUI/UI/Control.h>
#include <LumaUI/UI/PopupMenu.h>

namespace LUI
{
    // Private windowless presenter. Only open columns contribute to bounds/hit testing.
    class PopupMenuView final : public Control
    {
    public:
        PopupMenuView();
        ~PopupMenuView() override;
        void AttachToWindow(Window* window) override;
        void OnMasterAnimationTick(unsigned long long now) override;

        void SetCallbackOwner(UIElement* owner) noexcept
        {
            m_callbackOwner = owner;
        }

        bool Initialize(const PopupMenu& source, PopupMenu::CommandHandler handler, void* context);
        void SetPointAnchor(Point point) noexcept;
        void SetAdjacentAnchor(const Rect& anchor, PopupMenuPlacement placement, float gap) noexcept;
        void PreserveEditorFocus(UIElement* editor);

        bool WantsPopupKeyboardRouting() const noexcept override
        {
            return m_editOwner != nullptr;
        }

        bool ResolvePopupBounds(const Rect& viewport, Rect& bounds) override;
        bool ContainsPopupPoint(Point point) const noexcept override;
        UIElement* HitTest(Point point) override;

        bool GetFocusVisual(Rect&, float&) const noexcept override
        {
            return false;
        }

        CursorKind QueryCursor(Point point) const noexcept override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseWheel(MouseWheelEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        bool ProcessAccessKey(wchar_t key) override;

    protected:
        Size MeasureOverride(const Size& available) override;
        void OnRender(RenderContext& context) override;

    private:
        static constexpr int MaxDepth = 16;
        static constexpr float ColumnWidth = 270.0f;
        static constexpr float RowHeight = 32.0f;
        static constexpr float SeparatorHeight = 9.0f;
        static constexpr float Padding = 4.0f;
        static float MenuHeight(const PopupMenu& menu) noexcept;
        static float RowOffset(const PopupMenu& menu, int index) noexcept;
        static bool CopyMenu(PopupMenu& destination, const PopupMenu& source);
        static Rect FitPoint(Point anchor, Size size, const Rect& viewport) noexcept;
        static Rect FitAdjacent(
            const Rect& anchor, PopupMenuPlacement placement, float gap, Size size, const Rect& viewport) noexcept;
        Rect ItemsRect(int level) const noexcept;
        int HitIndex(Point point, int& levelOut) const noexcept;
        int FirstSelectable(const PopupMenu& menu) const noexcept;
        int NextSelectable(const PopupMenu& menu, int current, int direction) const noexcept;
        void EnsureVisible(int level, int index);
        void CloseLevelsAfter(int level);
        void OpenSubmenu(int level, int itemIndex, const PopupMenu* submenu, bool keyboard);
        void Activate(int level, int index);
        void Relayout();
        void EnterKeyboardMode();
        void NotifyPath();
        bool CallbacksValid() const noexcept;
        void ApplyHover(int level, int index);
        int m_pendingLevel = -1, m_pendingIndex = -1;
        unsigned long long m_hoverDue = 0;
        UIElement* m_callbackOwner = nullptr;

        PopupMenu m_root;
        const PopupMenu* m_levels[MaxDepth]{};
        Rect m_columns[MaxDepth]{};
        int m_hovered[MaxDepth]{};
        int m_parentIndex[MaxDepth]{};
        float m_scroll[MaxDepth]{};
        bool m_opensLeft[MaxDepth]{};
        int m_openDepth = 0;
        int m_keyboardLevel = 0;
        int m_wheelRemainder = 0;
        int m_wheelLevel = -1;
        Point m_point{};
        Rect m_anchor{};
        Rect m_viewport{};
        Rect m_union{};
        PopupMenuPlacement m_placement = PopupMenuPlacement::Bottom;
        float m_gap = 0.0f;
        bool m_adjacent = false;
        bool m_keyboardInput = false;
        bool m_haveKeyboardPointer = false;
        Point m_keyboardPointer{};
        UIElement* m_editOwner = nullptr;
        PopupMenu::CommandHandler m_handler = nullptr;
        void* m_context = nullptr;
    };
}
