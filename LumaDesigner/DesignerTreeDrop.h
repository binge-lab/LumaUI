#pragma once
#include "DesignerMarkup.h"

enum class DesignerTreeDropMode { Child, Before, After };

struct DesignerTreeDropTarget
{
    int hit = -1;
    int parent = -1;
    int before = -1;
    bool placementTarget = false;
    DesignerTreeDropMode mode = DesignerTreeDropMode::Child;
    LKT::String error;
};

// A tree drop is explicit: the middle of the row is a CHILD operation, never an
// implicit "nearest ancestor" operation. Row edges request sibling placement.
class DesignerTreeDrop final
{
public:
    static DesignerTreeDropTarget Resolve(const DesignerMarkup& model, int moving, int hit,
                                          DesignerTreeDropMode mode);
    static bool Move(const DesignerMarkup& model, int moving, const DesignerTreeDropTarget& target,
                     LKT::String& output, int& selection, LKT::String& error);
};
