#include "TransferListSource.h"

namespace LUI
{
    int TransferListSource::ItemCount() const noexcept
    {
        return static_cast<int>(rows.Count());
    }

    TransferItem* TransferListSource::ItemAt(int index) const noexcept
    {
        return index >= 0 && static_cast<LKT::usize>(index) < rows.Count() ?
            static_cast<TransferItem*>(rows.At(static_cast<LKT::usize>(index))) : nullptr;
    }

    bool TransferListSource::GetItemText(int index, int subItem, LKT::String& text) const
    {
        const TransferItem* item = ItemAt(index);
        if (!item)
            return false;
        text = subItem == 0 ? item->title : item->description;
        return true;
    }
}
