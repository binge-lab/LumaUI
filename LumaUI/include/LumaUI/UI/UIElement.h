#pragma once

#include <LumaUI/Graphics/Geometry.h>
#include <LumaUI/Graphics/Color.h>
#include <LumaUI/Graphics/StrokeStyle.h>
#include <LumaUI/Core/Events.h>
#include <LumaUI/Core/Binding.h>
#include <LumaUI/Core/Theme.h>
#include <LumaKit/Text/String.h>
#include <LumaKit/Collections/PointerArray.h>

struct ID2D1Geometry;

namespace LUI
{
    // Auto delegates to the control's point-aware cursor and then its visual parent.
    enum class CursorKind
    {
        Auto,
        Arrow,
        Hand,
        IBeam,
        SizeWE,
        SizeNS,
        SizeNWSE,
        SizeNESW,
        SizeAll,
        Cross,
        Wait,
        No
    };

    enum class HorizontalAlignment
    {
        Stretch,
        Left,
        Center,
        Right
    };
    enum class VerticalAlignment
    {
        Stretch,
        Top,
        Center,
        Bottom
    };

    // Applies only within Window.Caption. Auto keeps interactive controls in the
    // client area and lets caption background/title regions drag the Window.
    enum class CaptionHitTest
    {
        Auto,
        Drag,
        Client
    };

    class RenderContext;
    class Badge;
    class Window;
    class Brush;

    class UIElement
    {
    public:
        UIElement() = default;
        virtual ~UIElement();

        typedef void (*InputEventHandler)(UIElement& sender, InputEventKind kind,
                                         const RoutedEventArgs& args, void* context);
        typedef void (*PropertyChangedHandler)(UIElement& sender, const LKT::String& property, void* context);

        // Optional callbacks are non-owning and UI-thread-affine. They must not
        // synchronously delete the sender/tree; defer structural edits via Dispatcher.
        void SetInputEventHandler(InputEventHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_inputEventHandler = handler;
                m_inputEventContext = context;
            }
        }

        void SetPropertyChangedHandler(PropertyChangedHandler handler, void* context = nullptr) noexcept
        {
            if (CheckAccess())
            {
                m_propertyChangedHandler = handler;
                m_propertyChangedContext = context;
            }
        }

        void NotifyInputEvent(InputEventKind kind, const RoutedEventArgs& args)
        {
            if (!m_inputEventHandler || m_notifyingInput)
                return;
            m_notifyingInput = true;
            m_inputEventHandler(*this, kind, args, m_inputEventContext);
            m_notifyingInput = false;
        }


        void Measure(const Size& availableSize);
        void Arrange(const Rect& finalRect);
        virtual void Render(RenderContext& context);
        // Whether a direct child participates in the current presented page.
        virtual bool PresentsChild(const UIElement*) const noexcept
        {
            return true;
        }
        virtual UIElement* HitTest(Point point);
        void SetCursor(CursorKind value) noexcept;

        CursorKind Cursor() const noexcept
        {
            return m_cursor;
        }

        void SetCaptionHitTest(CaptionHitTest value) noexcept
        {
            if (!CheckAccess() || m_captionHitTest == value ||
                (value != CaptionHitTest::Auto && value != CaptionHitTest::Drag &&
                 value != CaptionHitTest::Client))
                return;
            m_captionHitTest = value;
            InvalidateCursor();
            NotifyPropertyChanged(L"CaptionHitTest");
        }

        CaptionHitTest CaptionHitTestValue() const noexcept
        {
            return m_captionHitTest;
        }

        virtual CursorKind QueryCursor(Point point) const noexcept
        {
            (void)point;
            return CursorKind::Auto;
        }

        // Auto preserves the cursor acquired on mouse-down. Authoring drag tools
        // may explicitly report a live accept/reject cursor without changing the
        // captured hit target or replaying mouse input.
        virtual CursorKind QueryCapturedCursor(Point point) const noexcept
        {
            (void)point;
            return CursorKind::Auto;
        }

        virtual bool IsInputEnabled() const noexcept
        {
            return true;
        }

        // Decorative zones may remain hit-testable for hover/leave, but must not
        // take keyboard focus, pointer capture, or a click/double-click action.
        virtual bool AcceptsPointerAction(Point point) const noexcept
        {
            (void)point;
            return true;
        }

        void InvalidateCursor() noexcept;
        virtual UIElement* FindName(const LKT::String& name);
        virtual void CollectFocusable(LKT::PointerArray& elements);

        virtual bool ProcessAccessKey(wchar_t key)
        {
            (void)key;
            return false;
        }

        virtual bool GetFocusVisual(Rect& rect, float& cornerRadius) const noexcept;
        virtual void GetFocusVisualStyle(Color& color, float& thickness, StrokeStyle& strokeStyle) const noexcept;

        virtual float FocusVisualPadding() const noexcept
        {
            return 2.0f;
        }

        virtual bool UsesCustomFocusVisual() const noexcept
        {
            return false;
        }

        // Conservative render-occlusion contract. Returns true only when this element
        // guarantees fully opaque rectangular coverage of the returned area.
        virtual bool ProvidesOpaqueCoverage(Rect& coverage) const noexcept
        {
            (void)coverage;
            return false;
        }

        bool WasRenderedInCurrentWindowPass() const noexcept;
        // Animation-only invalidation. Logical time/state may continue advancing while
        // an element is clipped/occluded, but it must not wake the whole HWND until the
        // element participates in the current render pass again.
        void InvalidateAnimationVisual();

        const Size& DesiredSize() const noexcept
        {
            return m_desiredSize;
        }

        const Rect& Bounds() const noexcept
        {
            return m_bounds;
        }

        // Conservative paint bounds only; attached Badge decorations do not alter layout or hit testing.
        Rect AdornedBounds() const noexcept;

        void SetName(const LKT::String& name);
        void SetName(LKT::String&& name);

        const LKT::String& Name() const noexcept
        {
            return m_name;
        }

        void SetToolTip(const LKT::String& value);

        void SetToolTip(const wchar_t* value)
        {
            SetToolTip(LKT::String(value));
        }

        const LKT::String& ToolTipText() const noexcept
        {
            return m_toolTip;
        }

        void SetToolTipDelay(unsigned int value) noexcept
        {
            if (CheckAccess())
                m_toolTipDelay = value;
        }

        unsigned int ToolTipDelay() const noexcept
        {
            return m_toolTipDelay;
        }

        void SetWidth(float value) noexcept;
        void SetHeight(float value) noexcept;

        float Width() const noexcept
        {
            return m_width;
        }

        float Height() const noexcept
        {
            return m_height;
        }

        void SetMargin(const Thickness& value) noexcept;

        const Thickness& Margin() const noexcept
        {
            return m_margin;
        }

        void SetOpacity(float value) noexcept;

        float Opacity() const noexcept
        {
            return m_opacity;
        }

        // Common appearance contract. UIElement exposes the vocabulary; Control provides
        // the normal interactive implementation. Non-control visuals may override only the
        // parts they support (for example Panel implements Back/BackBrush).
        virtual void SetBackColor(const Color& value);
        virtual void SetHoverBackColor(const Color& value);
        virtual void SetPressedBackColor(const Color& value);
        virtual void SetFocusBackColor(const Color& value);
        virtual void SetDisabledBackColor(const Color& value);
        // Takes ownership of brush. The base implementation deletes unsupported brushes.
        virtual void SetBackBrush(Brush* brush);

        virtual const Brush* BackBrush() const noexcept
        {
            return nullptr;
        }

        virtual Color BackColor() const noexcept
        {
            return Color::Transparent();
        }

        virtual Color HoverBackColor() const noexcept
        {
            return Color::Transparent();
        }

        virtual Color PressedBackColor() const noexcept
        {
            return Color::Transparent();
        }

        virtual Color FocusBackColor() const noexcept
        {
            return Color::Transparent();
        }

        virtual Color DisabledBackColor() const noexcept
        {
            return Color::Transparent();
        }

        virtual void SetBorderEnabled(bool value) noexcept
        {
            (void)value;
        }

        virtual bool BorderEnabled() const noexcept
        {
            return false;
        }

        virtual void SetBorderColor(const Color& value) noexcept
        {
            (void)value;
        }

        virtual void SetHoverBorderColor(const Color& value) noexcept
        {
            (void)value;
        }

        virtual void SetPressedBorderColor(const Color& value) noexcept
        {
            (void)value;
        }

        virtual void SetDisabledBorderColor(const Color& value) noexcept
        {
            (void)value;
        }

        virtual void SetBorderThickness(float value) noexcept
        {
            (void)value;
        }

        virtual void SetBorderStyle(StrokeStyle value) noexcept
        {
            (void)value;
        }

        virtual float BorderThickness() const noexcept
        {
            return 0.0f;
        }

        virtual StrokeStyle BorderStyle() const noexcept
        {
            return StrokeStyle::Solid;
        }

        virtual void SetCornerRadius(float value) noexcept
        {
            (void)value;
        }

        virtual float CornerRadius() const noexcept
        {
            return 0.0f;
        }

        void SetHorizontalAlignment(HorizontalAlignment value) noexcept
        {
            if (CheckAccess())
            {
                m_horizontalAlignment = value;
                InvalidateLayout();
            }
        }

        void SetVerticalAlignment(VerticalAlignment value) noexcept
        {
            if (CheckAccess())
            {
                m_verticalAlignment = value;
                InvalidateLayout();
            }
        }

        HorizontalAlignment GetHorizontalAlignment() const noexcept
        {
            return m_horizontalAlignment;
        }

        VerticalAlignment GetVerticalAlignment() const noexcept
        {
            return m_verticalAlignment;
        }

        // Unified visual clipping. Rectangles use the lightweight axis-aligned Direct2D
        // clip; rounded/custom bounds use a cached Direct2D geometry mask.
        void SetClipToBounds(bool value) noexcept
        {
            if (CheckAccess() && m_clipToBounds != value)
            {
                m_clipToBounds = value;
                InvalidateVisual();
            }
        }

        bool ClipToBounds() const noexcept
        {
            return m_clipToBounds;
        }

        void SetClipCornerRadius(float value) noexcept
        {
            if (CheckAccess())
            {
                m_clipCornerRadius = value < 0.0f ? -1.0f : value;
                InvalidateClipGeometry();
                InvalidateVisual();
            }
        }

        float ClipCornerRadius() const noexcept;
        // Optional SVG path clip available to every UIElement. The path uses the supplied
        // viewBox and is scaled to the arranged Bounds(). This is intentionally a clip
        // description, not a second rendering tree.
        void SetClipPath(const LKT::String& value);

        void SetClipPath(const wchar_t* value)
        {
            SetClipPath(LKT::String(value));
        }

        const LKT::String& ClipPath() const noexcept
        {
            return m_clipPath;
        }

        void SetClipPathViewBox(float width, float height) noexcept;

        float ClipPathViewBoxWidth() const noexcept
        {
            return m_clipPathViewBoxWidth;
        }

        float ClipPathViewBoxHeight() const noexcept
        {
            return m_clipPathViewBoxHeight;
        }

        void SetParent(UIElement* parent) noexcept
        {
            if (CheckAccess())
                m_parent = parent;
        }

        UIElement* Parent() const noexcept
        {
            return m_parent;
        }

        void SetFocusable(bool value) noexcept
        {
            if (CheckAccess())
                m_focusable = value;
        }

        bool Focusable() const noexcept
        {
            return m_focusable;
        }

        void SetIsTabStop(bool value) noexcept
        {
            if (CheckAccess())
                m_isTabStop = value;
        }

        bool IsTabStop() const noexcept
        {
            return m_isTabStop;
        }

        void SetTabIndex(int value) noexcept
        {
            if (CheckAccess())
                m_tabIndex = value < 0 ? 0 : value;
        }

        int TabIndex() const noexcept
        {
            return m_tabIndex;
        }

        bool IsFocused() const noexcept
        {
            return m_isFocused;
        }

        bool IsPointerWithin() const noexcept
        {
            return m_isPointerWithin;
        }

        bool IsPressed() const noexcept
        {
            return m_isPressed;
        }

        virtual void SetFocusBorderColor(const Color& value) noexcept
        {
            if (CheckAccess())
            {
                m_focusBorderColor = value;
                m_focusBorderColorExplicit = true;
                InvalidateVisual();
            }
        }

        virtual void SetFocusBorderThickness(float value) noexcept
        {
            if (CheckAccess())
            {
                m_focusBorderThickness = value < 0.0f ? 0.0f : value;
                InvalidateVisual();
            }
        }

        virtual void SetFocusBorderStyle(StrokeStyle value) noexcept
        {
            if (CheckAccess())
            {
                m_focusBorderStyle = value;
                InvalidateVisual();
            }
        }

        const Color& FocusBorderColor() const noexcept
        {
            return m_focusBorderColor;
        }

        float FocusBorderThickness() const noexcept
        {
            return m_focusBorderThickness;
        }

        StrokeStyle FocusBorderStyle() const noexcept
        {
            return m_focusBorderStyle;
        }

        bool Focus();
        bool CheckAccess() const noexcept;

        void SetGridRow(int value) noexcept
        {
            if (CheckAccess())
                m_gridRow = value < 0 ? 0 : value;
        }

        void SetGridColumn(int value) noexcept
        {
            if (CheckAccess())
                m_gridColumn = value < 0 ? 0 : value;
        }

        void SetGridRowSpan(int value) noexcept
        {
            if (CheckAccess())
                m_gridRowSpan = value < 1 ? 1 : value;
        }

        void SetGridColumnSpan(int value) noexcept
        {
            if (CheckAccess())
                m_gridColumnSpan = value < 1 ? 1 : value;
        }

        int GridRow() const noexcept
        {
            return m_gridRow;
        }

        int GridColumn() const noexcept
        {
            return m_gridColumn;
        }

        int GridRowSpan() const noexcept
        {
            return m_gridRowSpan;
        }

        int GridColumnSpan() const noexcept
        {
            return m_gridColumnSpan;
        }

        void SetCanvasLeft(float value) noexcept
        {
            if (CheckAccess())
                m_canvasLeft = value;
        }

        void SetCanvasTop(float value) noexcept
        {
            if (CheckAccess())
                m_canvasTop = value;
        }

        float CanvasLeft() const noexcept
        {
            return m_canvasLeft;
        }

        float CanvasTop() const noexcept
        {
            return m_canvasTop;
        }

        void AddBinding(const BindingSpec& spec);

        LKT::usize BindingCount() const noexcept
        {
            return m_bindings.Count();
        }

        const BindingSpec* BindingAt(LKT::usize index) const noexcept;

        bool BeginAnimation(const LKT::String& property, double to, unsigned int durationMs);
        void NotifyPropertyChanged(const wchar_t* property);
        void NotifyPropertyChanged(const LKT::String& property);

        virtual void AttachToWindow(Window* window);

        virtual void OnMasterAnimationTick(unsigned long long now)
        {
            (void)now;
        }

        Color ResolveThemeColor(ThemeColorRole role, const Color& fallback) const noexcept;

        Window* OwningWindow() const noexcept
        {
            return m_window;
        }

        void InvalidateVisual();
        void InvalidateLayout();

        // Automation uses the same logical visual tree instead of a second accessibility tree.
        virtual LKT::usize AutomationChildCount() const noexcept
        {
            return 0;
        }

        virtual UIElement* AutomationChildAt(LKT::usize index) const noexcept
        {
            (void)index;
            return nullptr;
        }

        virtual void OnPointerWithinChanged(bool value)
        {
            (void)value;
        }

        virtual void OnMouseEnter(MouseEventArgs& args)
        {
            (void)args;
        }

        virtual void OnMouseLeave(MouseEventArgs& args)
        {
            (void)args;
        }

        virtual void OnMouseMove(MouseEventArgs& args)
        {
            (void)args;
        }

        virtual void OnMouseDown(MouseEventArgs& args)
        {
            (void)args;
        }

        virtual void OnMouseUp(MouseEventArgs& args)
        {
            (void)args;
        }

        virtual void OnMouseCaptureLost()
        {
        }

        virtual void OnMouseDoubleClick(MouseEventArgs& args)
        {
            (void)args;
        }

        virtual void OnMouseWheel(MouseWheelEventArgs& args)
        {
            (void)args;
        }

        // Focused control gets first refusal for its standard edit shortcuts.
        virtual void OnPreviewKeyDown(KeyEventArgs& args)
        {
            (void)args;
        }

        virtual void OnContextMenu(ContextMenuEventArgs& args)
        {
            (void)args;
        }

        virtual bool WantsPopupKeyboardRouting() const noexcept
        {
            return false;
        }

        virtual void OnKeyDown(KeyEventArgs& args)
        {
            (void)args;
        }

        virtual void OnKeyUp(KeyEventArgs& args)
        {
            (void)args;
        }

        virtual void OnTextInput(TextInputEventArgs& args)
        {
            (void)args;
        }

        virtual void OnImeComposition(ImeCompositionEventArgs& args)
        {
            (void)args;
        }

        virtual void OnGotFocus(FocusEventArgs& args)
        {
            (void)args;
        }

        virtual void OnLostFocus(FocusEventArgs& args)
        {
            (void)args;
        }

        virtual void OnOwnedPopupClosed()
        {
        }

        // Optional preferred geometry for a windowless popup owned by this element.
        virtual bool GetOwnedPopupBounds(Rect& bounds)
        {
            (void)bounds;
            return false;
        }

        // Popup content may own placement independently of its focus/lifetime owner.
        // viewport is the client content area in DIPs (excluding a custom caption).
        virtual bool ResolvePopupBounds(const Rect& viewport, Rect& bounds)
        {
            (void)viewport;
            (void)bounds;
            return false;
        }

        // A hierarchical popup can have holes in its bounding rectangle. Those holes
        // are outside-click areas, not invisible menu rows or an input-blocking sheet.
        virtual bool ContainsPopupPoint(Point point) const noexcept
        {
            return Bounds().Contains(point);
        }

        virtual bool KeepOwnedPopupOnPointerDown() const noexcept
        {
            return false;
        }

        virtual bool WantsPopupOwnerPointerRouting() const noexcept
        {
            return false;
        }

        virtual bool GetTextInputCaretRect(Rect& rect) const
        {
            (void)rect;
            return false;
        }

    protected:
        // Visual geometry is the single source of truth for non-rectangular clipping.
        // The default implementation builds a rounded-rectangle geometry from Bounds()
        // and ClipCornerRadius(); shape controls may override it with a PathGeometry.
        virtual ID2D1Geometry* BuildClipGeometry(RenderContext& context) const;

        virtual bool HasCustomClipGeometry() const noexcept
        {
            return !m_clipPath.IsEmpty();
        }

        ID2D1Geometry* EnsureClipGeometry(RenderContext& context);

        ID2D1Geometry* CachedClipGeometry() const noexcept
        {
            return m_cachedClipGeometry;
        }

        bool IsPointInsideVisualClip(Point point) const noexcept;

        virtual float VisualCornerRadius() const noexcept
        {
            return 0.0f;
        }

        void InvalidateClipGeometry() noexcept;

        // Unified appearance render stages. UIElement owns opacity/clip ordering; Control
        // implements interactive Back and Border stages, while concrete controls normally
        // customize Control's state resolver or stage renderers.
        virtual void OnRenderBack(RenderContext& context)
        {
            (void)context;
        }

        virtual void OnRenderBorder(RenderContext& context)
        {
            (void)context;
        }

        virtual Size MeasureOverride(const Size& availableSize);
        virtual void ArrangeOverride(const Size& finalSize);
        virtual void OnRender(RenderContext& context);

    private:
        friend class Window;

        void SetFocusedInternal(bool value) noexcept
        {
            m_isFocused = value;
        }

        void SetPointerWithinInternal(bool value) noexcept
        {
            m_isPointerWithin = value;
        }

        void SetPressedInternal(bool value) noexcept
        {
            m_isPressed = value;
        }

        InputEventHandler m_inputEventHandler = nullptr;
        void* m_inputEventContext = nullptr;
        PropertyChangedHandler m_propertyChangedHandler = nullptr;
        void* m_propertyChangedContext = nullptr;
        bool m_notifyingInput = false;
        bool m_notifyingProperty = false;
        CursorKind m_cursor = CursorKind::Auto;
        CaptionHitTest m_captionHitTest = CaptionHitTest::Auto;
        LKT::String m_name;
        LKT::String m_toolTip;
        Size m_desiredSize{};
        Rect m_bounds{};
        Thickness m_margin{};
        float m_width = -1.0f;
        float m_height = -1.0f;
        float m_opacity = 1.0f;
        HorizontalAlignment m_horizontalAlignment = HorizontalAlignment::Stretch;
        VerticalAlignment m_verticalAlignment = VerticalAlignment::Stretch;
        bool m_clipToBounds = false;
        float m_clipCornerRadius = -1.0f;
        LKT::String m_clipPath;
        float m_clipPathViewBoxWidth = 100.0f;
        float m_clipPathViewBoxHeight = 100.0f;
        ID2D1Geometry* m_cachedClipGeometry = nullptr;
        Rect m_cachedClipBounds{};
        float m_cachedClipRadius = -1.0f;
        UIElement* m_parent = nullptr;
        Window* m_window = nullptr;
        bool m_focusable = false;
        bool m_isTabStop = true;
        int m_tabIndex = 0;
        bool m_isFocused = false;
        bool m_isPointerWithin = false;
        bool m_isPressed = false;
        Color m_focusBorderColor = Color::FromRgb(34, 211, 238);
        bool m_focusBorderColorExplicit = false;
        float m_focusBorderThickness = 2.0f;
        StrokeStyle m_focusBorderStyle = StrokeStyle::Solid;
        unsigned int m_toolTipDelay = 600;
        int m_gridRow = 0;
        int m_gridColumn = 0;
        int m_gridRowSpan = 1;
        int m_gridColumnSpan = 1;
        float m_canvasLeft = 0.0f;
        float m_canvasTop = 0.0f;
        LKT::PointerArray m_bindings;
        friend class Badge;
        bool RegisterBadge(Badge* badge);
        void UnregisterBadge(Badge* badge) noexcept;
        void DetachBadges() noexcept;
        void RenderBadges(RenderContext& context);
        LKT::PointerArray m_attachedBadges;
        unsigned long long m_lastRenderedPassId = 0;
    };
}
