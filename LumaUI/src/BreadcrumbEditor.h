#pragma once
#include <LumaUI/UI/TextBox.h>

namespace LUI
{
    class Breadcrumb;

    class BreadcrumbEditor final : public TextBox
    {
    public:
        explicit BreadcrumbEditor(Breadcrumb* owner);
        void OnKeyDown(KeyEventArgs& args) override;
        void OnLostFocus(FocusEventArgs& args) override;

    private:
        Breadcrumb* m_owner = nullptr;
    };
}
