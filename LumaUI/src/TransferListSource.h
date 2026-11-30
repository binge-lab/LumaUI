#pragma once

#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/TransferItem.h>

namespace LUI
{
    class Transfer;
    class TransferListSource final : public IListViewSource
    {
    public:
        Transfer* owner = nullptr;
        bool target = false;
        LKT::PointerArray rows;
        unsigned int page = 0;
        unsigned int pageCount = 1;
        unsigned int filteredCount = 0;
        LKT::String query;
        int ItemCount() const noexcept override;
        bool GetItemText(int index, int subItem, LKT::String& text) const override;
        TransferItem* ItemAt(int index) const noexcept;
    };
}
