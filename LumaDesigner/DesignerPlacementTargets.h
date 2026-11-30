#pragma once
#include "DesignerMarkup.h"

// Source-model operations for FloatPanel's placement association. This does not
// reparent the panel: ownership always remains in Window.FloatPanels. Every edit
// is built as a candidate source string and committed by DesignerApp atomically.
class DesignerPlacementTargets final
{
public:
    static bool IsTarget(const DesignerMarkup& model, int node);
    static bool CanAssign(const DesignerMarkup& model, int panel, int target, LKT::String& error);
    static LKT::String ReferenceName(const DesignerNode& panel);
    static LKT::String Label(const DesignerMarkup& model, int node);
    static bool Assign(const DesignerMarkup& model, int panel, int target,
                       LKT::String& output, LKT::String& error);
    static bool Insert(const DesignerMarkup& model, int target, const LKT::String& fragment,
                       LKT::String& output, int& selection, LKT::String& error);
};
