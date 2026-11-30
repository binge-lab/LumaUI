#include <LumaUI/UI/Canvas.h>
#include <LumaKit/Core/Utility.h>

namespace LUI
{
    Size Canvas::MeasureOverride(const Size& availableSize)
    {
        float extentWidth = 0.0f;
        float extentHeight = 0.0f;
        for (LKT::usize i = 0; i < Children().Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(i));
            child->Measure(availableSize);
            extentWidth = LKT::Max(extentWidth, child->CanvasLeft() + child->DesiredSize().width);
            extentHeight = LKT::Max(extentHeight, child->CanvasTop() + child->DesiredSize().height);
        }
        return {LKT::Max(availableSize.width, extentWidth), LKT::Max(availableSize.height, extentHeight)};
    }

    void Canvas::ArrangeOverride(const Size& finalSize)
    {
        (void)finalSize;
        const Rect bounds = Bounds();
        for (LKT::usize i = 0; i < Children().Count(); ++i)
        {
            UIElement* child = static_cast<UIElement*>(Children().At(i));
            const Size desired = child->DesiredSize();
            child->Arrange(
                {bounds.x + child->CanvasLeft(), bounds.y + child->CanvasTop(), desired.width, desired.height});
        }
    }
}
