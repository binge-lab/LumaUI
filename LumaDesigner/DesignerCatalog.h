#pragma once
#include "DesignerMarkup.h"

struct DesignerControlInfo
{
    const wchar_t* category;
    const wchar_t* tag;
    const wchar_t* label;
    const wchar_t* xml; // $NAME$ is replaced by a collision-free source Name.
};

enum class DesignerValueKind
{
    Text, Number, NonNegative, Dimension, Integer, Boolean, Choice, Color, Thickness, PlacementTarget
};

struct DesignerPropertyInfo
{
    const wchar_t* types; // * = all visual elements. Window is listed explicitly.
    const wchar_t* category;
    const wchar_t* name;
    const wchar_t* defaultValue;
    DesignerValueKind kind;
    const wchar_t* choices;
};

class DesignerCatalog final
{
public:
    static int Count();
    static const DesignerControlInfo* At(int index);
    static bool IsVisual(const LKT::String& tag);
    static bool CanContain(const LKT::String& parent, const LKT::String& child);
    static bool CanInsert(const DesignerMarkup& model, int parent, const LKT::String& child, int moving = -1);
    static LKT::String Instantiate(int index, const LKT::String& name);
    static int PropertyCount();
    static const DesignerPropertyInfo* PropertyAt(int index);
    static bool Supports(const DesignerPropertyInfo& property, const LKT::String& tag);
    static const DesignerPropertyInfo* Property(const LKT::String& tag, const wchar_t* name);
    static bool Validate(const DesignerPropertyInfo& property, const LKT::String& value, LKT::String& error);
};
