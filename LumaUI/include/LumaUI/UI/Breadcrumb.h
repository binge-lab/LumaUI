#pragma once

#include <LumaUI/UI/Panel.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Text/StringArray.h>

namespace LUI
{
    class TextBox;
    class ListView;

    class Breadcrumb final : public Panel
    {
    public:
        CursorKind QueryCursor(Point point) const noexcept override;
        typedef void (*SegmentClickHandler)(Breadcrumb& sender, int index, const LKT::String& path, void* context);
        typedef void (*PathCommittedHandler)(Breadcrumb& sender, const LKT::String& path, void* context);
        Breadcrumb();
        void SetPath(const LKT::String& value);

        void SetPath(const wchar_t* value)
        {
            SetPath(LKT::String(value));
        }

        void SetEditable(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_editable = value;
                if (!value && m_editing)
                    CancelEdit();
            }
        }

        bool Editable() const noexcept
        {
            return m_editable;
        }

        bool IsEditing() const noexcept
        {
            return m_editing;
        }

        void BeginEdit();
        void CommitEdit();
        void CancelEdit();

        void SetShowRootIcon(bool value) noexcept
        {
            if (CheckAccess())
            {
                m_showRootIcon = value;
                InvalidateLayout();
                InvalidateVisual();
            }
        }

        void SetRootIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_rootIcon = value;
                InvalidateVisual();
            }
        }

        void SetRootIcon(const wchar_t* value)
        {
            SetRootIcon(LKT::String(value));
        }

        void SetSeparatorIcon(const LKT::String& value)
        {
            if (CheckAccess())
            {
                m_separatorIcon = value;
                InvalidateVisual();
            }
        }

        void SetSeparatorIcon(const wchar_t* value)
        {
            SetSeparatorIcon(LKT::String(value));
        }

        void SetSegmentClickHandler(SegmentClickHandler handler, void* context = nullptr) noexcept
        {
            m_click = handler;
            m_context = context;
        }

        void SetPathCommittedHandler(PathCommittedHandler handler, void* context = nullptr) noexcept
        {
            m_committed = handler;
            m_committedContext = context;
        }

        const LKT::String& Path() const noexcept
        {
            return m_path;
        }

        int SegmentCount() const noexcept
        {
            return static_cast<int>(m_segments.Count());
        }

        LKT::String PathThrough(int index) const;
        UIElement* HitTest(Point point) override;
        void CollectFocusable(LKT::PointerArray& elements) override;
        void OnMouseMove(MouseEventArgs& args) override;
        void OnMouseLeave(MouseEventArgs& args) override;
        void OnMouseDown(MouseEventArgs& args) override;
        void OnMouseDoubleClick(MouseEventArgs& args) override;
        void OnKeyDown(KeyEventArgs& args) override;
        bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept override;

    protected:
        Size MeasureOverride(const Size& availableSize) override;
        void ArrangeOverride(const Size& finalSize) override;
        void OnRender(RenderContext& context) override;

    private:
        void ParsePath();
        float SegmentWidth(int index) const noexcept;
        int FirstVisibleIndex() const noexcept;
        int SegmentAt(Point point) const noexcept;
        int ChevronAt(Point point) const noexcept;
        Rect SegmentBodyRect(int index) const noexcept;
        Rect ChevronRect(int index) const noexcept;
        Rect SegmentItemRect(int index) const noexcept;
        void OpenFolderMenu(int index);
        void CloseFolderMenu();
        static void FolderInvoked(ListView& sender, int index, const LKT::String& value, void* context);
        LKT::String m_path;
        LKT::StringArray m_segments;
        LKT::String m_rootIcon = L"Home";
        LKT::String m_separatorIcon = L"Right";
        bool m_showRootIcon = true;
        bool m_editable = false;
        bool m_editing = false;
        int m_hoverIndex = -1;
        int m_hoverChevronIndex = -1;
        int m_openChevronIndex = -1;
        int m_keyboardIndex = -1;
        TextBox* m_editor = nullptr;
        SegmentClickHandler m_click = nullptr;
        void* m_context = nullptr;
        PathCommittedHandler m_committed = nullptr;
        void* m_committedContext = nullptr;
    };
}
