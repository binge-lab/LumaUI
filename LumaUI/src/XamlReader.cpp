#include <LumaUI/Xaml/XamlReader.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/Core/Property.h>
#include <LumaUI/Core/Resources.h>
#include <LumaUI/Core/Binding.h>
#include <LumaUI/Core/Animation.h>
#include <LumaUI/UI/StackPanel.h>
#include <LumaUI/UI/WrapPanel.h>
#include <LumaUI/UI/Grid.h>
#include <LumaUI/UI/Canvas.h>
#include <LumaUI/UI/ScrollViewer.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/Icon.h>
#include <LumaUI/UI/ImageControl.h>
#include <LumaUI/UI/FloatPanel.h>
#include <LumaUI/UI/Badge.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/CodeEditor.h>
#include <LumaUI/UI/CheckBox.h>
#include <LumaUI/UI/ItemsControl.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/ComboBox.h>
#include <LumaUI/UI/AutoComplete.h>
#include <LumaUI/UI/ColorPicker.h>
#include <LumaUI/UI/DatePicker.h>
#include <LumaUI/UI/TreeView.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaUI/UI/Navigation.h>
#include <LumaUI/UI/DataGrid.h>
#include <LumaUI/UI/Border.h>
#include <LumaUI/UI/SplitterPanel.h>
#include <LumaUI/UI/Splitter.h>
#include <LumaUI/UI/Separator.h>
#include <LumaUI/UI/RadioButton.h>
#include <LumaUI/UI/RadioGroup.h>
#include <LumaUI/UI/ToggleSwitch.h>
#include <LumaUI/UI/Slider.h>
#include <LumaUI/UI/ProgressBar.h>
#include <LumaUI/UI/GroupBox.h>
#include <LumaUI/UI/TabItem.h>
#include <LumaUI/UI/TabControl.h>
#include <LumaUI/UI/AnchorItem.h>
#include <LumaUI/UI/Anchor.h>
#include <LumaUI/UI/Breadcrumb.h>
#include <LumaUI/UI/Carousel.h>
#include <LumaUI/UI/Rate.h>
#include <LumaUI/UI/TimelineItem.h>
#include <LumaUI/UI/Timeline.h>
#include <LumaUI/UI/Docking.h>
#include <LumaUI/UI/Watermark.h>
#include <LumaUI/UI/Map.h>
#include <LumaUI/UI/Panel.h>
#include <LumaUI/UI/Collapse.h>
#include <LumaUI/Graphics/Brush.h>
#include <LumaKit/Text/StringUtil.h>
#include <wchar.h>
#include <wctype.h>
#include <LumaKit/Collections/PointerArray.h>
#include <LumaKit/Core/Utility.h>
#include <LumaKit/IO/File.h>
#include <LumaKit/IO/Path.h>
#include "XamlValidation.h"

#include <Windows.h>
#include <Shlwapi.h>
#include <XmlLite.h>

#pragma comment(lib, "xmllite.lib")
#pragma comment(lib, "shlwapi.lib")

namespace
{
    // XmlLite is synchronous; nested loads restore the previous per-thread options.
    thread_local const LUI::XamlWindowLoadOptions* currentLoadOptions = nullptr;
    class LoadOptionsScope
    {
    public:
        explicit LoadOptionsScope(const LUI::XamlWindowLoadOptions* options)
            : previous(currentLoadOptions)
        {
            currentLoadOptions = options;
        }
        ~LoadOptionsScope() { currentLoadOptions = previous; }
    private:
        const LUI::XamlWindowLoadOptions* previous;
    };

    struct Attribute
    {
        LKT::String name;
        LKT::String value;
        mutable bool consumed = false;
    };

    class AttributeList final
    {
    public:
        AttributeList() noexcept = default;

        ~AttributeList()
        {
            Clear();
        }

        AttributeList(const AttributeList&) = delete;
        AttributeList& operator=(const AttributeList&) = delete;

        bool Add(const wchar_t* name, UINT nameLength, const wchar_t* value, UINT valueLength)
        {
            Attribute* item = new Attribute();
            if (!item)
                return false;
            item->name.Assign(name, nameLength);
            item->value.Assign(value, valueLength);
            if (!m_items.Add(item))
            {
                delete item;
                return false;
            }
            return true;
        }

        LKT::usize Count() const noexcept
        {
            return m_items.Count();
        }

        const Attribute* At(LKT::usize index) const noexcept
        {
            return static_cast<const Attribute*>(m_items.At(index));
        }

        void Clear() noexcept
        {
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
                delete static_cast<Attribute*>(m_items.At(i));
            m_items.Clear();
        }

    private:
        LKT::PointerArray m_items;
    };

    struct PendingAnimation
    {
        LKT::String targetName;
        LKT::String property;
        double from = 0.0;
        double to = 0.0;
        unsigned int duration = 250;
        LUI::EasingMode easing = LUI::EasingMode::EaseInOut;
        bool hasFrom = false;
        bool autoReverse = false;
    };

    class PendingAnimationList final
    {
    public:
        PendingAnimationList() noexcept = default;

        ~PendingAnimationList()
        {
            Clear();
        }

        PendingAnimationList(const PendingAnimationList&) = delete;
        PendingAnimationList& operator=(const PendingAnimationList&) = delete;

        PendingAnimation* Add()
        {
            PendingAnimation* item = new PendingAnimation();
            if (!item)
                return nullptr;
            if (!m_items.Add(item))
            {
                delete item;
                return nullptr;
            }
            return item;
        }

        LKT::usize Count() const noexcept
        {
            return m_items.Count();
        }

        PendingAnimation* At(LKT::usize index) const noexcept
        {
            return static_cast<PendingAnimation*>(m_items.At(index));
        }

        void Clear() noexcept
        {
            for (LKT::usize i = 0; i < m_items.Count(); ++i)
                delete static_cast<PendingAnimation*>(m_items.At(i));
            m_items.Clear();
        }

    private:
        LKT::PointerArray m_items;
    };

    void SetError(LKT::String* error, const LKT::String& message)
    {
        if (error)
            *error = message;
        if (currentLoadOptions && currentLoadOptions->diagnostic)
            currentLoadOptions->diagnostic->message = message;
    }

    LKT::String LocalName(IXmlReader* reader)
    {
        const wchar_t* value = nullptr;
        UINT length = 0;
        return SUCCEEDED(reader->GetLocalName(&value, &length)) && value ? LKT::String(value, length) : LKT::String();
    }

    bool ReadAttributes(IXmlReader* reader, AttributeList& attributes)
    {
        attributes.Clear();
        if (reader->MoveToFirstAttribute() != S_OK)
            return true;

        do
        {
            const wchar_t* namespaceUri = nullptr;
            reader->GetNamespaceUri(&namespaceUri, nullptr);
            if (namespaceUri && wcscmp(namespaceUri, L"http://www.w3.org/2000/xmlns/") == 0)
                continue;
            const wchar_t* name = nullptr;
            const wchar_t* value = nullptr;
            UINT nameLength = 0;
            UINT valueLength = 0;
            if (SUCCEEDED(reader->GetLocalName(&name, &nameLength)) &&
                SUCCEEDED(reader->GetValue(&value, &valueLength)) && name && value)
            {
                if (!attributes.Add(name, nameLength, value, valueLength))
                {
                    reader->MoveToElement();
                    return false;
                }
            }
        } while (reader->MoveToNextAttribute() == S_OK);

        reader->MoveToElement();
        return true;
    }

    const LKT::String* FindAttribute(const AttributeList& attributes, const wchar_t* name)
    {
        for (LKT::usize i = 0; i < attributes.Count(); ++i)
        {
            const Attribute* item = attributes.At(i);
            if (item && LKT::StringUtil::EqualsIgnoreCase(item->name, name))
            {
                item->consumed = true;
                return &item->value;
            }
        }
        return nullptr;
    }

    bool ParseInt(const AttributeList& attributes, const wchar_t* name, int& value)
    {
        const LKT::String* item = FindAttribute(attributes, name);
        return item ? LKT::StringUtil::TryParseInt(*item, value) : false;
    }

    bool ParseFloat(const AttributeList& attributes, const wchar_t* name, float& value)
    {
        const LKT::String* item = FindAttribute(attributes, name);
        return item ? LKT::StringUtil::TryParseFloat(*item, value) : false;
    }

    bool ParseBool(const LKT::String& text, bool defaultValue = false)
    {
        if (LKT::StringUtil::EqualsIgnoreCase(text, L"True") || text == L"1" ||
            LKT::StringUtil::EqualsIgnoreCase(text, L"Yes"))
            return true;
        if (LKT::StringUtil::EqualsIgnoreCase(text, L"False") || text == L"0" ||
            LKT::StringUtil::EqualsIgnoreCase(text, L"No"))
            return false;
        return defaultValue;
    }

    bool ParseBool(const AttributeList& attributes, const wchar_t* name, bool& value)
    {
        const LKT::String* item = FindAttribute(attributes, name);
        if (!item)
            return false;
        value = ParseBool(*item, value);
        return true;
    }

    LUI::ThemeKind ParseThemeKind(const LKT::String& value)
    {
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"Light"))
            return LUI::ThemeKind::Light;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"OceanBlue") ||
            LKT::StringUtil::EqualsIgnoreCase(value, L"Ocean"))
            return LUI::ThemeKind::OceanBlue;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"NeonViolet") ||
            LKT::StringUtil::EqualsIgnoreCase(value, L"Neon"))
            return LUI::ThemeKind::NeonViolet;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"CrimsonEmber") ||
            LKT::StringUtil::EqualsIgnoreCase(value, L"Crimson"))
            return LUI::ThemeKind::CrimsonEmber;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"MintTeal") || LKT::StringUtil::EqualsIgnoreCase(value, L"Teal"))
            return LUI::ThemeKind::MintTeal;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"SunsetSurf") ||
            LKT::StringUtil::EqualsIgnoreCase(value, L"Sunset"))
            return LUI::ThemeKind::SunsetSurf;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"OrchidHaze") ||
            LKT::StringUtil::EqualsIgnoreCase(value, L"Orchid"))
            return LUI::ThemeKind::OrchidHaze;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"SolarBloom") ||
            LKT::StringUtil::EqualsIgnoreCase(value, L"Solar"))
            return LUI::ThemeKind::SolarBloom;
        if (LKT::StringUtil::EqualsIgnoreCase(value, L"PearlSilk") ||
            LKT::StringUtil::EqualsIgnoreCase(value, L"Pearl"))
            return LUI::ThemeKind::PearlSilk;
        return LUI::ThemeKind::Dark;
    }

    bool ApplyBindingOrProperty(LUI::UIElement& element,
                                const LKT::String& property,
                                const LKT::String& value,
                                const LUI::ResourceDictionary& resources)
    {
        LKT::String sourceName;
        LKT::String sourceProperty;
        int mode = 0;
        if (LUI::PropertyEngine::ParseBinding(value, sourceName, sourceProperty, mode))
        {
            LUI::BindingSpec spec{};
            spec.targetProperty = property;
            spec.elementName = sourceName;
            spec.sourceProperty = sourceProperty;
            spec.mode = static_cast<LUI::BindingMode>(mode);
            element.AddBinding(spec);
            return true;
        }
        return LUI::PropertyEngine::Set(element, property, value, &resources);
    }

    LUI::UIElement* NewElement(const LKT::String& name)
    {
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Collapse"))
            return new LUI::Collapse();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"CollapseItem"))
            return new LUI::CollapseItem();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"WrapPanel"))
            return new LUI::WrapPanel();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"StackPanel"))
            return new LUI::StackPanel();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Grid"))
            return new LUI::Grid();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"DockManager"))
            return new LUI::DockManager();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"DockPane"))
            return new LUI::DockPane();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Watermark"))
            return new LUI::Watermark();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Map"))
            return new LUI::Map();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Canvas"))
            return new LUI::Canvas();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"ScrollViewer"))
            return new LUI::ScrollViewer();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"TextBlock"))
            return new LUI::TextBlock();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Button"))
            return new LUI::Button();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Icon"))
            return new LUI::Icon();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"ImageControl") ||
            LKT::StringUtil::EqualsIgnoreCase(name, L"Image"))
            return new LUI::ImageControl();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"FloatPanel"))
            return new LUI::FloatPanel();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Badge"))
            return new LUI::Badge();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"TextBox") || LKT::StringUtil::EqualsIgnoreCase(name, L"Edit"))
            return new LUI::TextBox();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"CodeEditor"))
            return new LUI::CodeEditor();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"CheckBox"))
            return new LUI::CheckBox();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"ListView"))
            return new LUI::ListView();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"ComboBox"))
            return new LUI::ComboBox();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"AutoComplete"))
            return new LUI::AutoComplete();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"ColorPicker"))
            return new LUI::ColorPicker();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"DatePicker"))
            return new LUI::DatePicker();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"TreeView"))
            return new LUI::TreeView();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Navigation"))
            return new LUI::Navigation();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"MenuBar"))
            return new LUI::MenuBar();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"DataGrid"))
            return new LUI::DataGrid();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Border"))
            return new LUI::Border();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Separator"))
            return new LUI::Separator();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Splitter"))
            return new LUI::Splitter();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"SplitterPanel"))
            return new LUI::SplitterPanel();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"RadioButton"))
            return new LUI::RadioButton();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"RadioGroup"))
            return new LUI::RadioGroup();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"ToggleSwitch"))
            return new LUI::ToggleSwitch();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Slider"))
            return new LUI::Slider();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"ProgressBar"))
            return new LUI::ProgressBar();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"GroupBox"))
            return new LUI::GroupBox();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"TabControl"))
            return new LUI::TabControl();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"TabItem"))
            return new LUI::TabItem();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Anchor"))
            return new LUI::Anchor();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"AnchorItem"))
            return new LUI::AnchorItem();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Breadcrumb"))
            return new LUI::Breadcrumb();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Carousel"))
            return new LUI::Carousel();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Rate"))
            return new LUI::Rate();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Timeline"))
            return new LUI::Timeline();
        if (LKT::StringUtil::EqualsIgnoreCase(name, L"TimelineItem"))
            return new LUI::TimelineItem();
        return nullptr;
    }

    void ApplyAttributes(LUI::UIElement& element,
                         const LKT::String& elementName,
                         const AttributeList& attributes,
                         const LUI::ResourceDictionary& resources,
                         LKT::String* error)
    {
        const LKT::String* style = FindAttribute(attributes, L"Style");
        resources.ApplyStyle(element, elementName, style ? *style : LKT::String());
        if (const LKT::String* controlTemplate = FindAttribute(attributes, L"Template"))
            resources.ApplyTemplate(element, elementName, *controlTemplate);

        const bool isTextBox = dynamic_cast<LUI::TextBox*>(&element) != nullptr;
        const bool isCodeEditor = dynamic_cast<LUI::CodeEditor*>(&element) != nullptr;
        if (isTextBox)
        {
            // Resolve the mode before the mask to allow ValidationOnly compatibility.
            // Text itself is applied last, after ALL editing rules, including styles.
            if (const LKT::String* mode = FindAttribute(attributes, L"InputEditMode"))
                ApplyBindingOrProperty(element, L"InputEditMode", *mode, resources);
        }

        for (LKT::usize i = 0; i < attributes.Count(); ++i)
        {
            const Attribute* attribute = attributes.At(i);
            if (!attribute)
                continue;
            const LKT::String& name = attribute->name;
            const LKT::String& value = attribute->value;
            if (dynamic_cast<LUI::Collapse*>(&element) && (LKT::StringUtil::EqualsIgnoreCase(name, L"ActiveKeys") ||
                                                           LKT::StringUtil::EqualsIgnoreCase(name, L"ActiveKey")))
            {
                attribute->consumed = true;
                continue;
            }
            if (dynamic_cast<LUI::Navigation*>(&element) &&
                (LKT::StringUtil::EqualsIgnoreCase(name, L"SelectedKey") ||
                 LKT::StringUtil::EqualsIgnoreCase(name, L"SelectedKeys") ||
                 LKT::StringUtil::EqualsIgnoreCase(name, L"OpenKeys") ||
                 LKT::StringUtil::EqualsIgnoreCase(name, L"InlineCollapsed") ||
                 LKT::StringUtil::EqualsIgnoreCase(name, L"Collapsed")))
            {
                attribute->consumed = true;
                continue;
            }
            if (isTextBox && (LKT::StringUtil::EqualsIgnoreCase(name, L"Text") ||
                              LKT::StringUtil::EqualsIgnoreCase(name, L"InputEditMode") ||
                              LKT::StringUtil::EqualsIgnoreCase(name, L"CodeLanguage") ||
                              LKT::StringUtil::EqualsIgnoreCase(name, L"Language")))
                continue;
            if (isCodeEditor && LKT::StringUtil::EqualsIgnoreCase(name, L"Text"))
                continue;
            if (LKT::StringUtil::EqualsIgnoreCase(name, L"Style") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Template") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Items") || LKT::StringUtil::EqualsIgnoreCase(name, L"Rows") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Columns") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Orientation") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Spacing") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Grid.Row") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Grid.Column") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Grid.RowSpan") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Grid.ColumnSpan") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Canvas.Left") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"Canvas.Top") ||
                LKT::StringUtil::EqualsIgnoreCase(name, L"ShowScrollBars"))
                continue;
            if (ApplyBindingOrProperty(element, name, value, resources))
                attribute->consumed = true;
            else if (LKT::StringUtil::EqualsIgnoreCase(name, L"CaptionHitTest"))
            {
                SetError(error, L"CaptionHitTest requires Auto, Drag or Client.");
                return;
            }
        }

        if (isTextBox)
        {
            // Resolve code mode after input rules but before Text, independent
            // of XML attribute order. Incompatible modes report a load error.
            const LKT::String* language = FindAttribute(attributes, L"CodeLanguage");
            if (!language) language = FindAttribute(attributes, L"Language");
            if (language && !ApplyBindingOrProperty(element, L"CodeLanguage", *language, resources))
                SetError(error, L"CodeLanguage is invalid or incompatible with this input mode.");
        }
        if (isTextBox || isCodeEditor)
        {
            // Both editor forms apply initial source after their length/mode rules.
            if (const LKT::String* text = FindAttribute(attributes, L"Text"))
            {
                if (!ApplyBindingOrProperty(element, L"Text", *text, resources))
                    SetError(error, L"Text is invalid for the configured input rules or document length limit.");
            }
        }

        int integer = 0;
        float number = 0.0f;
        if (ParseInt(attributes, L"Grid.Row", integer))
            element.SetGridRow(integer);
        if (ParseInt(attributes, L"Grid.Column", integer))
            element.SetGridColumn(integer);
        if (ParseInt(attributes, L"Grid.RowSpan", integer))
            element.SetGridRowSpan(integer);
        if (ParseInt(attributes, L"Grid.ColumnSpan", integer))
            element.SetGridColumnSpan(integer);
        if (ParseFloat(attributes, L"Canvas.Left", number))
            element.SetCanvasLeft(number);
        if (ParseFloat(attributes, L"Canvas.Top", number))
            element.SetCanvasTop(number);

        if (LUI::FloatPanel* floating = dynamic_cast<LUI::FloatPanel*>(&element))
        {
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
                floating->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(*orientation, L"Horizontal")
                                             ? LUI::Orientation::Horizontal
                                             : LUI::Orientation::Vertical);
            if (ParseFloat(attributes, L"Spacing", number))
                floating->SetSpacing(number);
        }
        if (dynamic_cast<LUI::WrapPanel*>(&element))
        {
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
            {
                ApplyBindingOrProperty(element, L"Orientation", *orientation, resources);
            }
        }
        if (LUI::StackPanel* stack = dynamic_cast<LUI::StackPanel*>(&element))
        {
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
                stack->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(*orientation, L"Horizontal")
                                          ? LUI::Orientation::Horizontal
                                          : LUI::Orientation::Vertical);
            if (ParseFloat(attributes, L"Spacing", number))
                stack->SetSpacing(number);
        }

        if (LUI::Separator* separator = dynamic_cast<LUI::Separator*>(&element))
        {
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
                separator->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(*orientation, L"Vertical")
                                              ? LUI::Orientation::Vertical
                                              : LUI::Orientation::Horizontal);
            if (const LKT::String* resizable = FindAttribute(attributes, L"Resizable"))
                separator->SetResizable(ParseBool(*resizable));
            if (ParseFloat(attributes, L"MinimumPaneSize", number))
                separator->SetMinimumPaneSize(number);
        }
        if (LUI::Splitter* splitter = dynamic_cast<LUI::Splitter*>(&element))
        {
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
                splitter->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(*orientation, L"Vertical")
                                             ? LUI::Orientation::Vertical
                                             : LUI::Orientation::Horizontal);
            if (const LKT::String* lazy = FindAttribute(attributes, L"Lazy"))
                splitter->SetLazy(ParseBool(*lazy));
            if (ParseFloat(attributes, L"DividerSize", number))
                splitter->SetDividerSize(number);
            if (const LKT::String* show = FindAttribute(attributes, L"ShowCollapsibleIcon"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*show, L"Auto"))
                    splitter->SetShowCollapsibleIcon(LUI::SplitterCollapsibleIconMode::Auto);
                else if (LKT::StringUtil::EqualsIgnoreCase(*show, L"True") ||
                         LKT::StringUtil::EqualsIgnoreCase(*show, L"Always"))
                    splitter->SetShowCollapsibleIcon(LUI::SplitterCollapsibleIconMode::Always);
                else
                    splitter->SetShowCollapsibleIcon(LUI::SplitterCollapsibleIconMode::Never);
            }
        }
        if (LUI::SplitterPanel* pane = dynamic_cast<LUI::SplitterPanel*>(&element))
        {
            if (ParseFloat(attributes, L"Size", number))
                pane->SetPaneSize(number);
            if (ParseFloat(attributes, L"DefaultSize", number))
                pane->SetDefaultSize(number);
            if (ParseFloat(attributes, L"Min", number))
                pane->SetMinimumSize(number);
            if (ParseFloat(attributes, L"Max", number))
                pane->SetMaximumSize(number);
            if (const LKT::String* resizable = FindAttribute(attributes, L"Resizable"))
                pane->SetResizable(ParseBool(*resizable));
            if (const LKT::String* collapsible = FindAttribute(attributes, L"Collapsible"))
                pane->SetCollapsible(ParseBool(*collapsible));
            if (const LKT::String* collapsed = FindAttribute(attributes, L"Collapsed"))
                pane->SetCollapsed(ParseBool(*collapsed));
        }
        if (LUI::Slider* slider = dynamic_cast<LUI::Slider*>(&element))
        {
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
                slider->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(*orientation, L"Vertical")
                                           ? LUI::Orientation::Vertical
                                           : LUI::Orientation::Horizontal);
            if (const LKT::String* values = FindAttribute(attributes, L"Values"))
                slider->SetValues(*values);
            if (const LKT::String* disabled = FindAttribute(attributes, L"DisabledHandles"))
                slider->SetDisabledHandles(*disabled);
            if (const LKT::String* disabled = FindAttribute(attributes, L"Disabled"))
                if (wcschr(disabled->CStr(), L'|') != nullptr)
                    slider->SetDisabledHandles(*disabled);
            if (const LKT::String* marks = FindAttribute(attributes, L"Marks"))
                slider->SetMarks(*marks);
            if (const LKT::String* step = FindAttribute(attributes, L"Step"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*step, L"Null") ||
                    LKT::StringUtil::EqualsIgnoreCase(*step, L"None"))
                    slider->SetStepToMarksOnly(true);
            }
        }

        if (LUI::DockPane* pane = dynamic_cast<LUI::DockPane*>(&element))
        {
            if (const LKT::String* title = FindAttribute(attributes, L"Title"))
                pane->SetTitle(*title);
            if (const LKT::String* side = FindAttribute(attributes, L"Dock"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*side, L"Right"))
                    pane->SetDockSide(LUI::DockSide::Right);
                else if (LKT::StringUtil::EqualsIgnoreCase(*side, L"Top"))
                    pane->SetDockSide(LUI::DockSide::Top);
                else if (LKT::StringUtil::EqualsIgnoreCase(*side, L"Bottom"))
                    pane->SetDockSide(LUI::DockSide::Bottom);
                else if (LKT::StringUtil::EqualsIgnoreCase(*side, L"Center"))
                    pane->SetDockSide(LUI::DockSide::Center);
                else if (LKT::StringUtil::EqualsIgnoreCase(*side, L"Float"))
                    pane->SetDockSide(LUI::DockSide::Float);
                else
                    pane->SetDockSide(LUI::DockSide::Left);
            }
            if (ParseFloat(attributes, L"PreferredSize", number))
                pane->SetPreferredSize(number);
        }
        if (LUI::Watermark* wm = dynamic_cast<LUI::Watermark*>(&element))
        {
            if (const LKT::String* content = FindAttribute(attributes, L"Content"))
                wm->SetContent(*content);
            if (ParseFloat(attributes, L"FontSize", number))
                wm->SetFontSize(number);
            if (ParseFloat(attributes, L"Rotate", number))
                wm->SetRotate(number);
            if (ParseFloat(attributes, L"GapX", number))
                wm->SetGapX(number);
            if (ParseFloat(attributes, L"GapY", number))
                wm->SetGapY(number);
            if (ParseFloat(attributes, L"OffsetX", number))
                wm->SetOffsetX(number);
            if (ParseFloat(attributes, L"OffsetY", number))
                wm->SetOffsetY(number);
            if (const LKT::String* inherit = FindAttribute(attributes, L"Inherit"))
                wm->SetInherit(ParseBool(*inherit, true));
            if (const LKT::String* colorText = FindAttribute(attributes, L"WatermarkColor"))
            {
                LUI::Color color{};
                if (LUI::Color::TryParse(*colorText, color))
                    wm->SetWatermarkColor(color);
            }
        }

        if (LUI::Map* map = dynamic_cast<LUI::Map*>(&element))
        {
            if (ParseFloat(attributes, L"MinimumZoom", number))
                map->SetMinimumZoom(number);
            if (ParseFloat(attributes, L"MaximumZoom", number))
                map->SetMaximumZoom(number);
            if (ParseFloat(attributes, L"DrillZoomThreshold", number))
                map->SetDrillZoomThreshold(number);
            if (ParseFloat(attributes, L"WheelZoomFactor", number))
                map->SetWheelZoomFactor(number);
            if (const LKT::String* v = FindAttribute(attributes, L"ShowLabels"))
                map->SetShowLabels(ParseBool(*v, true));
            if (const LKT::String* v = FindAttribute(attributes, L"ShowAnchors"))
                map->SetShowAnchors(ParseBool(*v, true));
            if (const LKT::String* v = FindAttribute(attributes, L"ShowBreadcrumb"))
                map->SetShowBreadcrumb(ParseBool(*v, true));
        }

        if (LUI::Grid* grid = dynamic_cast<LUI::Grid*>(&element))
        {
            if (const LKT::String* rows = FindAttribute(attributes, L"Rows"))
            {
                LUI::GridLengthArray definitions;
                if (!LUI::Grid::ParseDefinitions(*rows, definitions))
                    SetError(error, LKT::String(L"Invalid Grid Rows definition: ") + *rows);
                else
                    grid->SetRows(definitions);
            }
            if (const LKT::String* columns = FindAttribute(attributes, L"Columns"))
            {
                LUI::GridLengthArray definitions;
                if (!LUI::Grid::ParseDefinitions(*columns, definitions))
                    SetError(error, LKT::String(L"Invalid Grid Columns definition: ") + *columns);
                else
                    grid->SetColumns(definitions);
            }
        }

        if (LUI::Border* border = dynamic_cast<LUI::Border*>(&element))
        {
            if (const LKT::String* colorText = FindAttribute(attributes, L"BorderColor"))
            {
                LUI::Color color{};
                if (LUI::Color::TryParse(*colorText, color))
                    border->SetBorderColor(color);
            }
        }

        if (LUI::TextBox* text = dynamic_cast<LUI::TextBox*>(&element))
        {
            if (const LKT::String* colorText = FindAttribute(attributes, L"BorderColor"))
            {
                LUI::Color color{};
                if (LUI::Color::TryParse(*colorText, color))
                    text->SetBorderColor(color);
            }
        }

        if (LUI::ItemsControl* items = dynamic_cast<LUI::ItemsControl*>(&element))
        {
            if (const LKT::String* list = FindAttribute(attributes, L"Items"))
            {
                const LKT::StringArray parts = LKT::StringUtil::Split(*list, L'|');
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    LKT::String item = LKT::StringUtil::Trim(parts[i]);
                    if (!item.IsEmpty())
                        items->AddItem(item);
                }
            }
        }

        if (LUI::ComboBox* combo = dynamic_cast<LUI::ComboBox*>(&element))
        {
            if (ParseInt(attributes, L"SelectedIndex", integer))
                combo->SetSelectedIndex(integer);
            if (const LKT::String* textValue = FindAttribute(attributes, L"Text"))
                combo->SetText(*textValue);
            if (const LKT::String* multi = FindAttribute(attributes, L"MultiSelect"))
                combo->SetMultiSelect(ParseBool(*multi));
            if (const LKT::String* mode = FindAttribute(attributes, L"Mode"))
                if (LKT::StringUtil::EqualsIgnoreCase(*mode, L"Multiple"))
                    combo->SetMultiSelect(true);
            if (const LKT::String* custom = FindAttribute(attributes, L"AllowCustomValues"))
                combo->SetAllowCustomValues(ParseBool(*custom));
        }

        if (LUI::TreeView* tree = dynamic_cast<LUI::TreeView*>(&element))
        {
            if (const LKT::String* v = FindAttribute(attributes, L"Checkable"))
                tree->SetCheckable(ParseBool(*v));
            if (const LKT::String* v = FindAttribute(attributes, L"CheckStrictly"))
                tree->SetCheckStrictly(ParseBool(*v));
            if (const LKT::String* v = FindAttribute(attributes, L"ShowLine"))
                tree->SetShowLine(ParseBool(*v));
            if (const LKT::String* v = FindAttribute(attributes, L"ShowIcon"))
                tree->SetShowIcon(ParseBool(*v));
            if (const LKT::String* v = FindAttribute(attributes, L"BlockNode"))
                tree->SetBlockNode(ParseBool(*v, true));
            if (const LKT::String* v = FindAttribute(attributes, L"Draggable"))
                tree->SetDraggable(ParseBool(*v));
            if (const LKT::String* v = FindAttribute(attributes, L"Virtual"))
                tree->SetVirtual(ParseBool(*v, true));
            if (const LKT::String* v = FindAttribute(attributes, L"SearchText"))
                tree->SetSearchText(*v);
            if (const LKT::String* v = FindAttribute(attributes, L"DirectoryMode"))
                tree->SetDirectoryMode(ParseBool(*v));
            if (const LKT::String* v = FindAttribute(attributes, L"ExpandAction"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*v, L"Click"))
                    tree->SetExpandAction(LUI::TreeExpandAction::Click);
                else if (LKT::StringUtil::EqualsIgnoreCase(*v, L"DoubleClick"))
                    tree->SetExpandAction(LUI::TreeExpandAction::DoubleClick);
                else
                    tree->SetExpandAction(LUI::TreeExpandAction::SwitcherOnly);
            }
            const LKT::String* collapsedIcon = FindAttribute(attributes, L"SwitcherCollapsedIcon");
            const LKT::String* expandedIcon = FindAttribute(attributes, L"SwitcherExpandedIcon");
            if (collapsedIcon || expandedIcon)
                tree->SetSwitcherIcons(collapsedIcon ? *collapsedIcon : LKT::String(L"Right"),
                                       expandedIcon ? *expandedIcon : LKT::String(L"Down"));

            if (const LKT::String* list = FindAttribute(attributes, L"Items"))
            {
                const LKT::StringArray parts = LKT::StringUtil::Split(*list, L'|');
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    LKT::String item = LKT::StringUtil::Trim(parts[i]);
                    if (!item.IsEmpty())
                        tree->AddNode(item);
                }
            }
        }

        if (LUI::MenuBar* menu = dynamic_cast<LUI::MenuBar*>(&element))
        {
            if (const LKT::String* list = FindAttribute(attributes, L"Items"))
            {
                const LKT::StringArray parts = LKT::StringUtil::Split(*list, L'|');
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    LKT::String item = LKT::StringUtil::Trim(parts[i]);
                    if (!item.IsEmpty())
                        menu->AddItem(static_cast<unsigned int>(100 + i), item);
                }
            }
        }

        if (LUI::ScrollViewer* scroll = dynamic_cast<LUI::ScrollViewer*>(&element))
        {
            if (const LKT::String* show = FindAttribute(attributes, L"ShowScrollBars"))
                scroll->SetShowScrollBars(ParseBool(*show, true));
        }

        if (LUI::Anchor* anchor = dynamic_cast<LUI::Anchor*>(&element))
        {
            if (const LKT::String* direction = FindAttribute(attributes, L"Direction"))
                anchor->SetDirection(LKT::StringUtil::EqualsIgnoreCase(*direction, L"Horizontal")
                                         ? LUI::AnchorDirection::Horizontal
                                         : LUI::AnchorDirection::Vertical);
            if (ParseFloat(attributes, L"TargetOffset", number))
                anchor->SetTargetOffset(number);
            if (const LKT::String* show = FindAttribute(attributes, L"ShowIndicator"))
                anchor->SetShowIndicator(ParseBool(*show, true));
        }
        if (LUI::AnchorItem* item = dynamic_cast<LUI::AnchorItem*>(&element))
        {
            if (const LKT::String* title = FindAttribute(attributes, L"Title"))
                item->SetTitle(*title);
            if (const LKT::String* target = FindAttribute(attributes, L"TargetName"))
                item->SetTargetName(*target);
            if (ParseFloat(attributes, L"TargetOffset", number))
                item->SetTargetOffset(number);
            if (ParseInt(attributes, L"Level", integer))
                item->SetLevel(integer);
        }
        if (LUI::Breadcrumb* breadcrumb = dynamic_cast<LUI::Breadcrumb*>(&element))
        {
            if (const LKT::String* path = FindAttribute(attributes, L"Path"))
                breadcrumb->SetPath(*path);
            if (const LKT::String* icon = FindAttribute(attributes, L"RootIcon"))
                breadcrumb->SetRootIcon(*icon);
            if (const LKT::String* icon = FindAttribute(attributes, L"SeparatorIcon"))
                breadcrumb->SetSeparatorIcon(*icon);
            if (const LKT::String* show = FindAttribute(attributes, L"ShowRootIcon"))
                breadcrumb->SetShowRootIcon(ParseBool(*show, true));
            if (const LKT::String* editable = FindAttribute(attributes, L"Editable"))
                breadcrumb->SetEditable(ParseBool(*editable));
        }
        if (LUI::Carousel* carousel = dynamic_cast<LUI::Carousel*>(&element))
        {
            if (ParseInt(attributes, L"SelectedIndex", integer))
                carousel->SetSelectedIndex(integer);
            if (const LKT::String* autoplay = FindAttribute(attributes, L"AutoPlay"))
                carousel->SetAutoPlay(ParseBool(*autoplay));
            if (ParseInt(attributes, L"AutoPlayInterval", integer) && integer > 0)
                carousel->SetAutoPlayInterval(static_cast<unsigned int>(integer));
            if (const LKT::String* loop = FindAttribute(attributes, L"Loop"))
                carousel->SetLoop(ParseBool(*loop, true));
            if (const LKT::String* dots = FindAttribute(attributes, L"Dots"))
                carousel->SetShowDots(ParseBool(*dots, true));
            if (const LKT::String* arrows = FindAttribute(attributes, L"Arrows"))
                carousel->SetShowArrows(ParseBool(*arrows, true));
            if (const LKT::String* effect = FindAttribute(attributes, L"Effect"))
                carousel->SetEffect(LKT::StringUtil::EqualsIgnoreCase(*effect, L"None") ? LUI::CarouselEffect::None
                                                                                        : LUI::CarouselEffect::Fade);
            if (const LKT::String* position = FindAttribute(attributes, L"DotPosition"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*position, L"Top"))
                    carousel->SetDotPosition(LUI::CarouselDotPosition::Top);
                else if (LKT::StringUtil::EqualsIgnoreCase(*position, L"Left"))
                    carousel->SetDotPosition(LUI::CarouselDotPosition::Left);
                else if (LKT::StringUtil::EqualsIgnoreCase(*position, L"Right"))
                    carousel->SetDotPosition(LUI::CarouselDotPosition::Right);
                else
                    carousel->SetDotPosition(LUI::CarouselDotPosition::Bottom);
            }
        }
        if (LUI::Rate* rate = dynamic_cast<LUI::Rate*>(&element))
        {
            if (ParseInt(attributes, L"Count", integer))
                rate->SetCount(integer);
            if (ParseFloat(attributes, L"Value", number))
                rate->SetValue(number);
            if (const LKT::String* half = FindAttribute(attributes, L"AllowHalf"))
                rate->SetAllowHalf(ParseBool(*half));
            if (const LKT::String* clear = FindAttribute(attributes, L"AllowClear"))
                rate->SetAllowClear(ParseBool(*clear, true));
            if (const LKT::String* enabled = FindAttribute(attributes, L"IsEnabled"))
                rate->SetEnabled(ParseBool(*enabled, true));
            if (const LKT::String* icon = FindAttribute(attributes, L"Icon"))
                rate->SetIcon(*icon);
            if (ParseFloat(attributes, L"IconSize", number))
                rate->SetIconSize(number);
        }
        if (LUI::Timeline* timeline = dynamic_cast<LUI::Timeline*>(&element))
        {
            if (const LKT::String* mode = FindAttribute(attributes, L"Mode"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*mode, L"Alternate"))
                    timeline->SetMode(LUI::TimelineMode::Alternate);
                else if (LKT::StringUtil::EqualsIgnoreCase(*mode, L"End"))
                    timeline->SetMode(LUI::TimelineMode::End);
                else
                    timeline->SetMode(LUI::TimelineMode::Start);
            }
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
                timeline->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(*orientation, L"Horizontal")
                                             ? LUI::TimelineOrientation::Horizontal
                                             : LUI::TimelineOrientation::Vertical);
            if (const LKT::String* reverse = FindAttribute(attributes, L"Reverse"))
                timeline->SetReverse(ParseBool(*reverse));
            if (ParseFloat(attributes, L"ItemSpacing", number))
                timeline->SetItemSpacing(number);
        }
        if (LUI::TimelineItem* item = dynamic_cast<LUI::TimelineItem*>(&element))
        {
            if (const LKT::String* title = FindAttribute(attributes, L"Title"))
                item->SetTitle(*title);
            if (const LKT::String* text = FindAttribute(attributes, L"Text"))
                item->SetText(*text);
            if (const LKT::String* icon = FindAttribute(attributes, L"Icon"))
                item->SetIcon(*icon);
            if (const LKT::String* loading = FindAttribute(attributes, L"Loading"))
                item->SetLoading(ParseBool(*loading));
            if (const LKT::String* colorText = FindAttribute(attributes, L"DotColor"))
            {
                LUI::Color color{};
                if (LUI::Color::TryParse(*colorText, color))
                    item->SetDotColor(color);
            }
        }
        if (LUI::RadioGroup* radioGroup = dynamic_cast<LUI::RadioGroup*>(&element))
        {
            if (const LKT::String* block = FindAttribute(attributes, L"Block"))
                radioGroup->SetBlock(ParseBool(*block));
            if (const LKT::String* orientation = FindAttribute(attributes, L"Orientation"))
                radioGroup->SetOrientation(LKT::StringUtil::EqualsIgnoreCase(*orientation, L"Vertical")
                                               ? LUI::Orientation::Vertical
                                               : LUI::Orientation::Horizontal);
            if (const LKT::String* size = FindAttribute(attributes, L"RadioSize"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*size, L"Small"))
                    radioGroup->SetRadioSize(LUI::ButtonSize::Small);
                else if (LKT::StringUtil::EqualsIgnoreCase(*size, L"Large"))
                    radioGroup->SetRadioSize(LUI::ButtonSize::Large);
                else
                    radioGroup->SetRadioSize(LUI::ButtonSize::Middle);
            }
            if (ParseFloat(attributes, L"CornerRadius", number))
                radioGroup->SetCornerRadius(number);
        }
        if (LUI::RadioButton* radio = dynamic_cast<LUI::RadioButton*>(&element))
        {
            if (const LKT::String* size = FindAttribute(attributes, L"RadioSize"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*size, L"Small"))
                    radio->SetButtonSize(LUI::ButtonSize::Small);
                else if (LKT::StringUtil::EqualsIgnoreCase(*size, L"Large"))
                    radio->SetButtonSize(LUI::ButtonSize::Large);
                else
                    radio->SetButtonSize(LUI::ButtonSize::Middle);
            }
        }
        if (LUI::TabItem* item = dynamic_cast<LUI::TabItem*>(&element))
        {
            if (const LKT::String* icon = FindAttribute(attributes, L"Icon"))
                item->SetIcon(*icon);
            if (const LKT::String* enabled = FindAttribute(attributes, L"IsEnabled"))
                item->SetTabEnabled(ParseBool(*enabled, true));
            if (const LKT::String* closable = FindAttribute(attributes, L"Closable"))
                item->SetClosable(ParseBool(*closable, true));
            if (ParseFloat(attributes, L"HeaderWidth", number))
                item->SetHeaderWidth(number);
            if (const LKT::String* menu = FindAttribute(attributes, L"HeaderMenu"))
                item->SetHeaderMenu(*menu);
        }
        if (LUI::TabControl* tabs = dynamic_cast<LUI::TabControl*>(&element))
        {
            if (const LKT::String* type = FindAttribute(attributes, L"TabType"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*type, L"Card"))
                    tabs->SetTabType(LUI::TabType::Card);
                else
                    tabs->SetTabType(LUI::TabType::Line);
            }
            if (const LKT::String* placement = FindAttribute(attributes, L"TabPlacement"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*placement, L"Bottom"))
                    tabs->SetPlacement(LUI::TabPlacement::Bottom);
                else if (LKT::StringUtil::EqualsIgnoreCase(*placement, L"Left"))
                    tabs->SetPlacement(LUI::TabPlacement::Left);
                else if (LKT::StringUtil::EqualsIgnoreCase(*placement, L"Right"))
                    tabs->SetPlacement(LUI::TabPlacement::Right);
                else
                    tabs->SetPlacement(LUI::TabPlacement::Top);
            }
            if (const LKT::String* size = FindAttribute(attributes, L"TabSize"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*size, L"Small"))
                    tabs->SetTabSize(LUI::TabSize::Small);
                else if (LKT::StringUtil::EqualsIgnoreCase(*size, L"Large"))
                    tabs->SetTabSize(LUI::TabSize::Large);
                else
                    tabs->SetTabSize(LUI::TabSize::Middle);
            }
            if (const LKT::String* centered = FindAttribute(attributes, L"Centered"))
                tabs->SetCentered(ParseBool(*centered));
            if (ParseFloat(attributes, L"HeaderWidth", number))
                tabs->SetHeaderWidth(number);
            if (ParseFloat(attributes, L"HeaderMinWidth", number))
                tabs->SetHeaderMinWidth(number);
            if (const LKT::String* editable = FindAttribute(attributes, L"Editable"))
                tabs->SetEditable(ParseBool(*editable));
            if (const LKT::String* add = FindAttribute(attributes, L"ShowAddButton"))
                tabs->SetShowAddButton(ParseBool(*add, true));
        }

        if (LUI::ListView* listView = dynamic_cast<LUI::ListView*>(&element))
        {
            listView->BeginUpdate();
            if (const LKT::String* layout = FindAttribute(attributes, L"ListLayout"))
                listView->SetListLayout(LKT::StringUtil::EqualsIgnoreCase(*layout, L"SingleColumn")
                                            ? LUI::ListViewListLayout::SingleColumn
                                            : LUI::ListViewListLayout::MultiColumn);
            if (const LKT::String* view = FindAttribute(attributes, L"View"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*view, L"Icon") ||
                    LKT::StringUtil::EqualsIgnoreCase(*view, L"LargeIcon"))
                    listView->SetViewMode(LUI::ListViewMode::Icon);
                else if (LKT::StringUtil::EqualsIgnoreCase(*view, L"List") ||
                         LKT::StringUtil::EqualsIgnoreCase(*view, L"SmallIcon"))
                    listView->SetViewMode(LUI::ListViewMode::List);
                else if (LKT::StringUtil::EqualsIgnoreCase(*view, L"Tile"))
                    listView->SetViewMode(LUI::ListViewMode::Tile);
                else if (LKT::StringUtil::EqualsIgnoreCase(*view, L"Content"))
                    listView->SetViewMode(LUI::ListViewMode::Content);
                else
                    listView->SetViewMode(LUI::ListViewMode::Details);
            }
            if (const LKT::String* columns = FindAttribute(attributes, L"Columns"))
            {
                const LKT::StringArray definitions = LKT::StringUtil::Split(*columns, L'|');
                for (LKT::usize i = 0; i < definitions.Count(); ++i)
                {
                    const LKT::StringArray parts = LKT::StringUtil::Split(definitions[i], L':');
                    if (parts.Count() == 0)
                        continue;
                    LKT::String header = LKT::StringUtil::Trim(parts[0]);
                    float width = 140.0f;
                    if (parts.Count() > 1)
                    {
                        LKT::String widthText = LKT::StringUtil::Trim(parts[1]);
                        LKT::StringUtil::TryParseFloat(widthText, width);
                    }
                    if (!header.IsEmpty())
                        listView->AddColumn(header, width);
                }
            }
            if (const LKT::String* itemsText = FindAttribute(attributes, L"Items"))
            {
                const LKT::StringArray parts = LKT::StringUtil::Split(*itemsText, L'|');
                for (LKT::usize i = 0; i < parts.Count(); ++i)
                {
                    const LKT::String item = LKT::StringUtil::Trim(parts[i]);
                    if (!item.IsEmpty())
                        listView->AddItem(item);
                }
            }
            if (ParseFloat(attributes, L"RowHeight", number))
                listView->SetRowHeight(number);
            if (ParseFloat(attributes, L"HeaderHeight", number))
                listView->SetHeaderHeight(number);
            if (ParseFloat(attributes, L"GroupHeaderHeight", number))
                listView->SetGroupHeaderHeight(number);
            if (ParseFloat(attributes, L"FontSize", number))
                listView->SetFontSize(number);
            if (ParseFloat(attributes, L"IconSize", number))
                listView->SetIconSize(number);
            if (ParseFloat(attributes, L"IconCellWidth", number))
                listView->SetIconCellWidth(number);
            if (ParseFloat(attributes, L"IconCellHeight", number))
                listView->SetIconCellHeight(number);
            if (ParseFloat(attributes, L"ListCellWidth", number))
                listView->SetListCellWidth(number);
            if (ParseFloat(attributes, L"TileCellWidth", number))
                listView->SetTileCellWidth(number);
            if (ParseFloat(attributes, L"TileHeight", number))
                listView->SetTileHeight(number);
            if (ParseFloat(attributes, L"ContentHeight", number))
                listView->SetContentHeight(number);
            if (const LKT::String* gridLines = FindAttribute(attributes, L"GridLinesVisible"))
                listView->SetGridLinesVisible(ParseBool(*gridLines, true));
            if (const LKT::String* alternating = FindAttribute(attributes, L"AlternatingRows"))
                listView->SetAlternatingRows(ParseBool(*alternating, true));
            if (const LKT::String* sortDirection = FindAttribute(attributes, L"SortDirection"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*sortDirection, L"Ascending"))
                    listView->SetSortDirection(LUI::ListViewSortDirection::Ascending);
                else if (LKT::StringUtil::EqualsIgnoreCase(*sortDirection, L"Descending"))
                    listView->SetSortDirection(LUI::ListViewSortDirection::Descending);
                else
                    listView->SetSortDirection(LUI::ListViewSortDirection::None);
            }
            if (ParseInt(attributes, L"SortColumn", integer))
                listView->SetSortColumn(integer);
            if (const LKT::String* groupDirection = FindAttribute(attributes, L"GroupDirection"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*groupDirection, L"Ascending"))
                    listView->SetGroupDirection(LUI::ListViewGroupDirection::Ascending);
                else if (LKT::StringUtil::EqualsIgnoreCase(*groupDirection, L"Descending"))
                    listView->SetGroupDirection(LUI::ListViewGroupDirection::Descending);
                else
                    listView->SetGroupDirection(LUI::ListViewGroupDirection::None);
            }
            listView->EndUpdate();
            if (ParseInt(attributes, L"SelectedIndex", integer))
                listView->SetSelectedIndex(integer);
        }

        if (LUI::DataGrid* dataGrid = dynamic_cast<LUI::DataGrid*>(&element))
        {
            if (const LKT::String* columns = FindAttribute(attributes, L"Columns"))
            {
                const LKT::StringArray definitions = LKT::StringUtil::Split(*columns, L'|');
                for (LKT::usize i = 0; i < definitions.Count(); ++i)
                {
                    const LKT::StringArray parts = LKT::StringUtil::Split(definitions[i], L':');
                    if (parts.Count() == 0)
                        continue;
                    LKT::String header = LKT::StringUtil::Trim(parts[0]);
                    float width = 140.0f;
                    if (parts.Count() > 1)
                    {
                        LKT::String widthText = LKT::StringUtil::Trim(parts[1]);
                        LKT::StringUtil::TryParseFloat(widthText, width);
                    }
                    if (!header.IsEmpty())
                        dataGrid->AddColumn(header, width);
                }
            }
            if (ParseFloat(attributes, L"RowHeight", number))
                dataGrid->SetRowHeight(number);
            if (ParseFloat(attributes, L"HeaderHeight", number))
                dataGrid->SetHeaderHeight(number);
            if (ParseFloat(attributes, L"FontSize", number))
                dataGrid->SetFontSize(number);
            if (const LKT::String* gridLines = FindAttribute(attributes, L"GridLinesVisible"))
                dataGrid->SetGridLinesVisible(ParseBool(*gridLines, true));
            if (const LKT::String* alternating = FindAttribute(attributes, L"AlternatingRows"))
                dataGrid->SetAlternatingRows(ParseBool(*alternating, true));
            if (const LKT::String* resizable = FindAttribute(attributes, L"ColumnResizable"))
                dataGrid->SetColumnResizable(ParseBool(*resizable, true));
        }
        if (currentLoadOptions && currentLoadOptions->strictAttributes)
        {
            for (LKT::usize i = 0; i < attributes.Count(); ++i)
            {
                const Attribute* attribute = attributes.At(i);
                if (attribute && !attribute->consumed &&
                    !(dynamic_cast<LUI::Button*>(&element) && attribute->name == L"CommandId"))
                {
                    SetError(error, LKT::String(L"Unknown, read-only or invalid attribute on ") +
                             elementName + L": " + attribute->name);
                    return;
                }
            }
        }
    }

    int ReadTreeItem(IXmlReader* reader, LUI::TreeView& tree, int parent, LKT::String* error)
    {
        AttributeList attributes;
        if (!ReadAttributes(reader, attributes))
        {
            SetError(error, L"Out of memory while reading TreeViewItem attributes.");
            return -1;
        }

        const LKT::String* header = FindAttribute(attributes, L"Header");
        if (!header)
            header = FindAttribute(attributes, L"Text");
        if (!header)
        {
            SetError(error, L"TreeViewItem requires Header or Text.");
            return -1;
        }

        const int index = tree.AddNode(*header, parent);
        if (const LKT::String* disabled = FindAttribute(attributes, L"Disabled"))
            tree.SetNodeDisabled(index, ParseBool(*disabled));
        if (const LKT::String* disableCheckbox = FindAttribute(attributes, L"DisableCheckbox"))
            tree.SetNodeDisableCheckbox(index, ParseBool(*disableCheckbox));
        if (const LKT::String* selectable = FindAttribute(attributes, L"Selectable"))
            tree.SetNodeSelectable(index, ParseBool(*selectable, true));
        if (const LKT::String* icon = FindAttribute(attributes, L"Icon"))
            tree.SetNodeIcon(index, *icon);
        if (const LKT::String* leaf = FindAttribute(attributes, L"IsLeaf"))
            tree.SetNodeLeaf(index, ParseBool(*leaf));
        if (const LKT::String* expanded = FindAttribute(attributes, L"IsExpanded"))
            tree.SetNodeExpanded(index, ParseBool(*expanded, true));
        if (const LKT::String* selected = FindAttribute(attributes, L"IsSelected"))
            if (ParseBool(*selected))
                tree.SetSelectedIndex(index);

        if (reader->IsEmptyElement() != FALSE)
        {
            if (const LKT::String* checked = FindAttribute(attributes, L"IsChecked"))
                tree.SetNodeChecked(index, ParseBool(*checked));
            return index;
        }

        XmlNodeType type = XmlNodeType_None;
        while (reader->Read(&type) == S_OK)
        {
            if (type == XmlNodeType_Element)
            {
                if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"TreeViewItem"))
                {
                    SetError(error, L"TreeView only accepts nested TreeViewItem elements.");
                    return -1;
                }
                if (ReadTreeItem(reader, tree, index, error) < 0)
                    return -1;
            }
            else if (type == XmlNodeType_EndElement)
            {
                break;
            }
        }
        if (const LKT::String* checked = FindAttribute(attributes, L"IsChecked"))
            tree.SetNodeChecked(index, ParseBool(*checked));
        return index;
    }

    LKT::String NavigationAttribute(const AttributeList& attributes,
                                    const wchar_t* key,
                                    const LUI::ResourceDictionary& resources)
    {
        const LKT::String* value = FindAttribute(attributes, key);
        if (!value)
            return {};
        LKT::String result;
        return resources.ResolveValue(*value, result) ? result : *value;
    }

    bool ReadNavigationItem(IXmlReader* reader,
                            LUI::Navigation& nav,
                            const LKT::String& parent,
                            const LUI::ResourceDictionary& resources,
                            LKT::String* error,
                            int depth)
    {
        if (depth >= 16)
        {
            SetError(error, L"Navigation nesting exceeds 16 levels.");
            return false;
        }
        const LKT::String tag = LocalName(reader);
        AttributeList attributes;
        if (!ReadAttributes(reader, attributes))
        {
            SetError(error, L"Unable to read Navigation item attributes.");
            return false;
        }
        LUI::NavigationItemType type = LUI::NavigationItemType::Item;
        if (LKT::StringUtil::EqualsIgnoreCase(tag, L"NavigationSubMenu"))
            type = LUI::NavigationItemType::SubMenu;
        else if (LKT::StringUtil::EqualsIgnoreCase(tag, L"NavigationGroup"))
            type = LUI::NavigationItemType::Group;
        else if (LKT::StringUtil::EqualsIgnoreCase(tag, L"NavigationDivider"))
            type = LUI::NavigationItemType::Divider;
        else if (!LKT::StringUtil::EqualsIgnoreCase(tag, L"NavigationItem"))
        {
            SetError(error, L"Navigation only accepts NavigationItem/SubMenu/Group/Divider model elements.");
            return false;
        }
        if (const LKT::String* t = FindAttribute(attributes, L"Type"))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(*t, L"SubMenu"))
                type = LUI::NavigationItemType::SubMenu;
            else if (LKT::StringUtil::EqualsIgnoreCase(*t, L"Group"))
                type = LUI::NavigationItemType::Group;
            else if (LKT::StringUtil::EqualsIgnoreCase(*t, L"Divider"))
                type = LUI::NavigationItemType::Divider;
            else if (!LKT::StringUtil::EqualsIgnoreCase(*t, L"Item"))
            {
                SetError(error, L"Invalid Navigation item Type.");
                return false;
            }
        }
        const LKT::String key = NavigationAttribute(attributes, L"Key", resources);
        LKT::String label = NavigationAttribute(attributes, L"Label", resources);
        if (label.IsEmpty())
            label = NavigationAttribute(attributes, L"Text", resources);
        const LKT::String icon = NavigationAttribute(attributes, L"Icon", resources);
        LUI::NavigationItem* item = nullptr;
        if (type == LUI::NavigationItemType::Item)
            item = nav.AddItem(key, label, icon, parent);
        else if (type == LUI::NavigationItemType::SubMenu)
            item = nav.AddSubMenu(key, label, icon, parent);
        else if (type == LUI::NavigationItemType::Group)
            item = nav.AddGroup(key, label, parent);
        else
            item = nav.AddDivider(parent);
        if (!item)
        {
            SetError(error, L"Navigation requires unique, nonempty Key values and valid parent types.");
            return false;
        }
        item->SetTitle(NavigationAttribute(attributes, L"Title", resources));
        item->SetExtra(NavigationAttribute(attributes, L"Extra", resources));
        bool flag = false;
        if (ParseBool(attributes, L"Disabled", flag))
            item->SetEnabled(!flag);
        if (ParseBool(attributes, L"IsEnabled", flag))
            item->SetEnabled(flag);
        if (ParseBool(attributes, L"Danger", flag))
            item->SetDanger(flag);
        if (ParseBool(attributes, L"Selectable", flag))
            item->SetSelectable(flag);
        if (ParseBool(attributes, L"Dashed", flag))
            item->SetDashed(flag);
        if (const LKT::String* theme = FindAttribute(attributes, L"Theme"))
        {
            if (LKT::StringUtil::EqualsIgnoreCase(*theme, L"Light"))
                item->SetTheme(LUI::NavigationTheme::Light);
            else if (LKT::StringUtil::EqualsIgnoreCase(*theme, L"Dark"))
                item->SetTheme(LUI::NavigationTheme::Dark);
            else if (!LKT::StringUtil::EqualsIgnoreCase(*theme, L"Inherit"))
            {
                SetError(error, L"Invalid Navigation submenu Theme.");
                return false;
            }
        }
        if (reader->IsEmptyElement() == FALSE)
        {
            XmlNodeType node = XmlNodeType_None;
            bool ended = false;
            while (reader->Read(&node) == S_OK)
            {
                if (node == XmlNodeType_EndElement)
                {
                    ended = true;
                    break;
                }
                if (node != XmlNodeType_Element)
                    continue;
                if (type != LUI::NavigationItemType::SubMenu && type != LUI::NavigationItemType::Group)
                {
                    SetError(error, L"Only NavigationSubMenu/NavigationGroup may contain child items.");
                    return false;
                }
                if (!ReadNavigationItem(reader, nav, item->Key(), resources, error, depth + 1))
                    return false;
            }
            if (!ended)
            {
                SetError(error, L"Unterminated Navigation item.");
                return false;
            }
        }
        if (ParseBool(attributes, L"IsOpen", flag) && flag)
            if (!nav.SetItemOpen(item->Key(), true, false))
            {
                SetError(error, L"Only a valid NavigationSubMenu can be initially open.");
                return false;
            }
        if (ParseBool(attributes, L"IsSelected", flag) && flag)
        {
            LKT::StringArray selected = nav.Multiple() ? nav.SelectedKeys() : LKT::StringArray();
            selected.Add(item->Key());
            if (!nav.SetSelectedKeys(selected, false))
            {
                SetError(error, L"Invalid initially selected Navigation item.");
                return false;
            }
        }
        return true;
    }

    bool ReadNavigationContent(IXmlReader* reader,
                               LUI::Navigation& nav,
                               const AttributeList& attributes,
                               const LUI::ResourceDictionary& resources,
                               LKT::String* error)
    {
        nav.BeginUpdate();
        bool ok = true;
        if (reader->IsEmptyElement() == FALSE)
        {
            XmlNodeType node = XmlNodeType_None;
            bool ended = false;
            while (reader->Read(&node) == S_OK)
            {
                if (node == XmlNodeType_EndElement)
                {
                    ended = true;
                    break;
                }
                if (node != XmlNodeType_Element)
                    continue;
                if (!ReadNavigationItem(reader, nav, LKT::String(), resources, error, 0))
                {
                    ok = false;
                    break;
                }
            }
            if (!ended && ok)
            {
                SetError(error, L"Unterminated Navigation element.");
                ok = false;
            }
        }
        // Deferred until the keyed model exists; attribute order does not affect initial state.
        // Canonical Collapsed wins when both spellings are explicitly present.
        const wchar_t* keys[] = {L"SelectedKey", L"SelectedKeys", L"OpenKeys", L"InlineCollapsed", L"Collapsed"};
        if (ok)
            for (const wchar_t* key : keys)
                if (const LKT::String* value = FindAttribute(attributes, key))
                    if (!ApplyBindingOrProperty(nav, LKT::String(key), *value, resources))
                    {
                        SetError(error, LKT::String(L"Invalid Navigation state: ") + LKT::String(key));
                        ok = false;
                        break;
                    }
        nav.EndUpdate();
        return ok;
    }

    LUI::UIElement* ReadElement(IXmlReader* reader, const LUI::ResourceDictionary& resources, LKT::String* error)
    {
        const LKT::String elementName = LocalName(reader);
        LUI::UIElement* element = NewElement(elementName);
        if (!element)
        {
            SetError(error, LKT::String(L"Unsupported XAML element: ") + elementName);
            return nullptr;
        }

        AttributeList attributes;
        if (!ReadAttributes(reader, attributes))
        {
            delete element;
            SetError(error, L"Out of memory while reading XAML attributes.");
            return nullptr;
        }

        ApplyAttributes(*element, elementName, attributes, resources, error);
        if (error && !error->IsEmpty())
        {
            delete element;
            return nullptr;
        }

        if (LUI::Navigation* nav = dynamic_cast<LUI::Navigation*>(element))
        {
            if (!ReadNavigationContent(reader, *nav, attributes, resources, error))
            {
                delete element;
                return nullptr;
            }
            return element;
        }
        if (reader->IsEmptyElement() != FALSE)
        {
            if (LUI::Collapse* collapse = dynamic_cast<LUI::Collapse*>(element))
            {
                const LKT::String* keys = FindAttribute(attributes, L"ActiveKeys");
                if (!keys)
                    keys = FindAttribute(attributes, L"ActiveKey");
                if (keys && !collapse->SetActiveKeys(*keys))
                {
                    delete element;
                    SetError(error, L"An empty Collapse cannot activate unknown keys.");
                    return nullptr;
                }
            }
            return element;
        }

        LUI::Panel* panel = dynamic_cast<LUI::Panel*>(element);
        LUI::ScrollViewer* scroll = dynamic_cast<LUI::ScrollViewer*>(element);
        LUI::TreeView* tree = dynamic_cast<LUI::TreeView*>(element);
        bool scrollHasContent = false;
        XmlNodeType type = XmlNodeType_None;

        while (reader->Read(&type) == S_OK)
        {
            if (type == XmlNodeType_Element)
            {
                if (tree && LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"TreeViewItem"))
                {
                    if (ReadTreeItem(reader, *tree, -1, error) < 0)
                    {
                        delete element;
                        return nullptr;
                    }
                    continue;
                }

                if (LUI::TextBlock* alert = dynamic_cast<LUI::TextBlock*>(element))
                {
                    if (LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"TextBlock.Actions"))
                    {
                        if (reader->IsEmptyElement() != FALSE)
                            continue;
                        bool endActions = false;
                        XmlNodeType actionType = XmlNodeType_None;
                        while (reader->Read(&actionType) == S_OK)
                        {
                            if (actionType == XmlNodeType_EndElement)
                            {
                                endActions = true;
                                break;
                            }
                            if (actionType != XmlNodeType_Element)
                                continue;
                            if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Button"))
                            {
                                SetError(error, L"TextBlock.Actions accepts Button elements only.");
                                delete element;
                                return nullptr;
                            }
                            AttributeList actionAttributes;
                            if (!ReadAttributes(reader, actionAttributes))
                            {
                                delete element;
                                return nullptr;
                            }
                            int command = 0;
                            ParseInt(actionAttributes, L"CommandId", command);
                            LUI::UIElement* action = ReadElement(reader, resources, error);
                            LUI::Button* button = dynamic_cast<LUI::Button*>(action);
                            if (!button ||
                                !alert->AddAction(button, command < 0 ? 0u : static_cast<unsigned int>(command)))
                            {
                                delete action;
                                SetError(error, L"Unable to add TextBlock action.");
                                delete element;
                                return nullptr;
                            }
                        }
                        if (!endActions)
                        {
                            SetError(error, L"Unterminated TextBlock.Actions element.");
                            delete element;
                            return nullptr;
                        }
                        continue;
                    }
                }

                if (LUI::CollapseItem* item = dynamic_cast<LUI::CollapseItem*>(element))
                {
                    if (LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"CollapseItem.Extra"))
                    {
                        if (item->Extra())
                        {
                            delete element;
                            SetError(error, L"CollapseItem.Extra can be specified only once.");
                            return nullptr;
                        }
                        if (reader->IsEmptyElement() != FALSE)
                            continue;
                        bool extraRead = false;
                        XmlNodeType extraType = XmlNodeType_None;
                        while (reader->Read(&extraType) == S_OK)
                        {
                            if (extraType == XmlNodeType_EndElement)
                                break;
                            if (extraType != XmlNodeType_Element)
                                continue;
                            LUI::UIElement* extra = ReadElement(reader, resources, error);
                            if (!extra || extraRead || !item->SetExtra(extra))
                            {
                                delete extra;
                                delete element;
                                SetError(error, L"CollapseItem.Extra requires one content element.");
                                return nullptr;
                            }
                            extraRead = true;
                        }
                        continue;
                    }
                }

                LUI::UIElement* child = ReadElement(reader, resources, error);
                if (!child)
                {
                    delete element;
                    return nullptr;
                }

                if (dynamic_cast<LUI::Badge*>(child))
                {
                    delete child;
                    delete element;
                    SetError(error, L"Declare target-attached Badge elements in Window.Badges.");
                    return nullptr;
                }
                if (LUI::Collapse* collapse = dynamic_cast<LUI::Collapse*>(element))
                {
                    LUI::CollapseItem* item = dynamic_cast<LUI::CollapseItem*>(child);
                    if (!item || !collapse->AddItem(item))
                    {
                        delete child;
                        delete element;
                        SetError(error, L"Collapse accepts CollapseItem children with nonempty, unique Key values.");
                        return nullptr;
                    }
                }
                else if (panel)
                {
                    panel->AddChild(child);
                }
                else if (scroll && !scrollHasContent)
                {
                    scroll->SetContent(child);
                    scrollHasContent = true;
                }
                else
                {
                    delete child;
                    SetError(error, LKT::String(L"Element '") + elementName + L"' cannot contain this child content.");
                    delete element;
                    return nullptr;
                }
            }
            else if (type == XmlNodeType_EndElement)
            {
                break;
            }
        }
        if (LUI::Collapse* collapse = dynamic_cast<LUI::Collapse*>(element))
        {
            const LKT::String* keys = FindAttribute(attributes, L"ActiveKeys");
            if (!keys)
                keys = FindAttribute(attributes, L"ActiveKey");
            if (keys && !collapse->SetActiveKeys(*keys))
            {
                delete element;
                SetError(error,
                         L"Invalid Collapse ActiveKeys: unknown/duplicate key or multiple keys in accordion mode.");
                return nullptr;
            }
        }
        return element;
    }

    bool ReadStyle(IXmlReader* reader, LUI::ResourceDictionary& resources, LKT::String* error)
    {
        AttributeList attributes;
        if (!ReadAttributes(reader, attributes))
        {
            SetError(error, L"Out of memory while reading Style attributes.");
            return false;
        }

        LUI::Style* style = new LUI::Style();
        if (!style)
        {
            SetError(error, L"Unable to allocate Style.");
            return false;
        }

        if (const LKT::String* key = FindAttribute(attributes, L"Key"))
            style->SetKey(*key);
        if (const LKT::String* target = FindAttribute(attributes, L"TargetType"))
            style->SetTargetType(*target);
        if (const LKT::String* based = FindAttribute(attributes, L"BasedOn"))
            style->SetBasedOn(*based);
        if (style->TargetType().IsEmpty())
        {
            delete style;
            SetError(error, L"Style requires TargetType.");
            return false;
        }

        if (reader->IsEmptyElement() == FALSE)
        {
            XmlNodeType type = XmlNodeType_None;
            while (reader->Read(&type) == S_OK)
            {
                if (type == XmlNodeType_Element)
                {
                    if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Setter"))
                    {
                        delete style;
                        SetError(error, L"Style only accepts Setter children.");
                        return false;
                    }
                    AttributeList setter;
                    if (!ReadAttributes(reader, setter))
                    {
                        delete style;
                        SetError(error, L"Out of memory while reading Setter attributes.");
                        return false;
                    }
                    const LKT::String* property = FindAttribute(setter, L"Property");
                    const LKT::String* value = FindAttribute(setter, L"Value");
                    if (!property || !value)
                    {
                        delete style;
                        SetError(error, L"Setter requires Property and Value.");
                        return false;
                    }
                    style->AddSetter(*property, *value);
                }
                else if (type == XmlNodeType_EndElement)
                {
                    break;
                }
            }
        }

        resources.AddStyle(style);
        return true;
    }

    bool ReadTemplate(IXmlReader* reader, LUI::ResourceDictionary& resources, LKT::String* error)
    {
        AttributeList attributes;
        if (!ReadAttributes(reader, attributes))
        {
            SetError(error, L"Out of memory while reading ControlTemplate attributes.");
            return false;
        }

        LUI::ControlTemplate* controlTemplate = new LUI::ControlTemplate();
        if (!controlTemplate)
        {
            SetError(error, L"Unable to allocate ControlTemplate.");
            return false;
        }

        if (const LKT::String* key = FindAttribute(attributes, L"Key"))
            controlTemplate->SetKey(*key);
        if (const LKT::String* target = FindAttribute(attributes, L"TargetType"))
            controlTemplate->SetTargetType(*target);
        if (controlTemplate->Key().IsEmpty() || controlTemplate->TargetType().IsEmpty())
        {
            delete controlTemplate;
            SetError(error, L"ControlTemplate requires Key and TargetType.");
            return false;
        }

        if (reader->IsEmptyElement() == FALSE)
        {
            XmlNodeType type = XmlNodeType_None;
            while (reader->Read(&type) == S_OK)
            {
                if (type == XmlNodeType_Element)
                {
                    if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Setter"))
                    {
                        delete controlTemplate;
                        SetError(error, L"LumaUI ControlTemplate v1.1 uses Setter children.");
                        return false;
                    }
                    AttributeList setter;
                    if (!ReadAttributes(reader, setter))
                    {
                        delete controlTemplate;
                        SetError(error, L"Out of memory while reading Template Setter attributes.");
                        return false;
                    }
                    const LKT::String* property = FindAttribute(setter, L"Property");
                    const LKT::String* value = FindAttribute(setter, L"Value");
                    if (!property || !value)
                    {
                        delete controlTemplate;
                        SetError(error, L"Template Setter requires Property and Value.");
                        return false;
                    }
                    controlTemplate->AddSetter(*property, *value);
                }
                else if (type == XmlNodeType_EndElement)
                {
                    break;
                }
            }
        }

        resources.AddTemplate(controlTemplate);
        return true;
    }

    bool ReadResources(IXmlReader* reader, LUI::ResourceDictionary& resources, LKT::String* error)
    {
        XmlNodeType type = XmlNodeType_None;
        while (reader->Read(&type) == S_OK)
        {
            if (type == XmlNodeType_Element)
            {
                const LKT::String name = LocalName(reader);
                if (LKT::StringUtil::EqualsIgnoreCase(name, L"ResourceDictionary"))
                    continue;
                if (LKT::StringUtil::EqualsIgnoreCase(name, L"Style"))
                {
                    if (!ReadStyle(reader, resources, error))
                        return false;
                    continue;
                }
                if (LKT::StringUtil::EqualsIgnoreCase(name, L"ControlTemplate"))
                {
                    if (!ReadTemplate(reader, resources, error))
                        return false;
                    continue;
                }

                AttributeList attributes;
                if (!ReadAttributes(reader, attributes))
                {
                    SetError(error, L"Out of memory while reading resource attributes.");
                    return false;
                }
                const LKT::String* key = FindAttribute(attributes, L"Key");
                if (!key)
                {
                    SetError(error, L"Resource entry requires x:Key/Key.");
                    return false;
                }

                if (LKT::StringUtil::EqualsIgnoreCase(name, L"SolidColorBrush"))
                {
                    const LKT::String* color = FindAttribute(attributes, L"Color");
                    if (!color)
                    {
                        SetError(error, L"SolidColorBrush resource requires Color.");
                        return false;
                    }
                    resources.AddValue(*key, *color);
                }
                else if (LKT::StringUtil::EqualsIgnoreCase(name, L"LinearGradientBrush"))
                {
                    const LKT::String* startColor = FindAttribute(attributes, L"StartColor");
                    const LKT::String* endColor = FindAttribute(attributes, L"EndColor");
                    if (!startColor || !endColor)
                    {
                        SetError(error, L"LinearGradientBrush resource requires StartColor and EndColor.");
                        return false;
                    }

                    LKT::String encoded(L"LinearGradient(");
                    encoded.Append(*startColor);
                    encoded.Append(L",");
                    encoded.Append(*endColor);
                    const LKT::String* startX = FindAttribute(attributes, L"StartX");
                    const LKT::String* startY = FindAttribute(attributes, L"StartY");
                    const LKT::String* endX = FindAttribute(attributes, L"EndX");
                    const LKT::String* endY = FindAttribute(attributes, L"EndY");
                    if (startX || startY || endX || endY)
                    {
                        encoded.Append(L",");
                        encoded.Append(startX ? *startX : LKT::String(L"0"));
                        encoded.Append(L",");
                        encoded.Append(startY ? *startY : LKT::String(L"0"));
                        encoded.Append(L",");
                        encoded.Append(endX ? *endX : LKT::String(L"1"));
                        encoded.Append(L",");
                        encoded.Append(endY ? *endY : LKT::String(L"1"));
                    }
                    encoded.Append(L")");
                    resources.AddValue(*key, encoded);
                }
                else if (LKT::StringUtil::EqualsIgnoreCase(name, L"String"))
                {
                    const LKT::String* value = FindAttribute(attributes, L"Value");
                    if (!value)
                    {
                        SetError(error, L"String resource requires Value.");
                        return false;
                    }
                    resources.AddValue(*key, *value);
                }
                else
                {
                    SetError(error, LKT::String(L"Unsupported resource type: ") + name);
                    return false;
                }
            }
            else if (type == XmlNodeType_EndElement &&
                     LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Window.Resources"))
            {
                break;
            }
        }
        return true;
    }

    bool ReadAnimations(IXmlReader* reader, PendingAnimationList& animations, LKT::String* error)
    {
        XmlNodeType type = XmlNodeType_None;
        while (reader->Read(&type) == S_OK)
        {
            if (type == XmlNodeType_Element)
            {
                if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"DoubleAnimation"))
                {
                    SetError(error, L"Window.Animations only accepts DoubleAnimation.");
                    return false;
                }

                AttributeList attributes;
                if (!ReadAttributes(reader, attributes))
                {
                    SetError(error, L"Out of memory while reading DoubleAnimation attributes.");
                    return false;
                }

                PendingAnimation* animation = animations.Add();
                if (!animation)
                {
                    SetError(error, L"Unable to allocate DoubleAnimation.");
                    return false;
                }

                const LKT::String* target = FindAttribute(attributes, L"TargetName");
                const LKT::String* property = FindAttribute(attributes, L"Property");
                const LKT::String* to = FindAttribute(attributes, L"To");
                if (!target || !property || !to)
                {
                    SetError(error, L"DoubleAnimation requires TargetName, Property and To.");
                    return false;
                }

                animation->targetName = *target;
                animation->property = *property;
                float number = 0.0f;
                if (!LKT::StringUtil::TryParseFloat(*to, number))
                {
                    SetError(error, L"Invalid DoubleAnimation To value.");
                    return false;
                }
                animation->to = number;

                if (const LKT::String* from = FindAttribute(attributes, L"From"))
                {
                    if (LKT::StringUtil::TryParseFloat(*from, number))
                    {
                        animation->from = number;
                        animation->hasFrom = true;
                    }
                }

                int duration = 250;
                if (ParseInt(attributes, L"Duration", duration))
                    animation->duration = duration < 1 ? 1u : static_cast<unsigned int>(duration);
                if (const LKT::String* autoReverse = FindAttribute(attributes, L"AutoReverse"))
                    animation->autoReverse = ParseBool(*autoReverse, false);
                if (const LKT::String* easing = FindAttribute(attributes, L"Easing"))
                {
                    if (LKT::StringUtil::EqualsIgnoreCase(*easing, L"Linear"))
                        animation->easing = LUI::EasingMode::Linear;
                    else if (LKT::StringUtil::EqualsIgnoreCase(*easing, L"EaseIn"))
                        animation->easing = LUI::EasingMode::EaseIn;
                    else if (LKT::StringUtil::EqualsIgnoreCase(*easing, L"EaseOut"))
                        animation->easing = LUI::EasingMode::EaseOut;
                }
            }
            else if (type == XmlNodeType_EndElement &&
                     LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Window.Animations"))
            {
                break;
            }
        }
        return true;
    }

    bool EndsWithIgnoreCase(const LKT::String& value, const wchar_t* suffix)
    {
        if (!suffix)
            return false;
        const LKT::usize suffixLength = static_cast<LKT::usize>(wcslen(suffix));
        if (suffixLength > value.Length())
            return false;
        const wchar_t* start = value.CStr() + value.Length() - suffixLength;
        for (LKT::usize i = 0; i < suffixLength; ++i)
        {
            if (towlower(start[i]) != towlower(suffix[i]))
                return false;
        }
        return true;
    }

    bool HasZipSignature(const void* data, LKT::usize size) noexcept
    {
        if (!data || size < 4)
            return false;
        const unsigned char* bytes = static_cast<const unsigned char*>(data);
        const unsigned int signature =
            static_cast<unsigned int>(bytes[0]) | (static_cast<unsigned int>(bytes[1]) << 8) |
            (static_cast<unsigned int>(bytes[2]) << 16) | (static_cast<unsigned int>(bytes[3]) << 24);
        return signature == 0x04034B50u || // local file header
               signature == 0x06054B50u || // empty ZIP / EOCD
               signature == 0x08074B50u;   // spanning/data-descriptor signature
    }

    bool GetResourceData(HMODULE module,
                         int resourceId,
                         const wchar_t* resourceType,
                         const void*& data,
                         LKT::usize& size,
                         LKT::String* error)
    {
        data = nullptr;
        size = 0;
        if (!module)
            module = ::GetModuleHandleW(nullptr);
        if (!module || resourceId <= 0 || !resourceType)
        {
            SetError(error, L"Invalid XAML resource module, identifier or type.");
            return false;
        }
        HRSRC resource = ::FindResourceW(module, MAKEINTRESOURCEW(resourceId), resourceType);
        if (!resource)
        {
            SetError(error, L"Unable to find the requested XAML/ZIP resource.");
            return false;
        }
        HGLOBAL loaded = ::LoadResource(module, resource);
        if (!loaded)
        {
            SetError(error, L"Unable to load the requested XAML/ZIP resource.");
            return false;
        }
        const DWORD resourceSize = ::SizeofResource(module, resource);
        const void* resourceData = ::LockResource(loaded);
        if (!resourceData || resourceSize == 0)
        {
            SetError(error, L"The requested XAML/ZIP resource is empty.");
            return false;
        }
        data = resourceData;
        size = static_cast<LKT::usize>(resourceSize);
        return true;
    }

    IStream* CreateReadOnlyMemoryStream(const void* data, LKT::usize size, LKT::String* error)
    {
        if (!data || size == 0 || size > static_cast<LKT::usize>(0xFFFFFFFFu))
        {
            SetError(error, L"The XAML memory source is empty or too large.");
            return nullptr;
        }
        IStream* stream = ::SHCreateMemStream(static_cast<const BYTE*>(data), static_cast<UINT>(size));
        if (!stream)
            SetError(error, L"Unable to create a memory stream for the XAML source.");
        return stream;
    }

    bool ExtractXamlFromZip(const void* zipData,
                            LKT::usize zipSize,
                            const LKT::String& password,
                            const LKT::String& requestedEntry,
                            LKT::ByteBuffer& xamlBytes,
                            LKT::String* error)
    {
        LUI::ResourceArchive archive;
        if (!archive.LoadZipFromMemory(zipData, zipSize, password))
        {
            SetError(error, L"The supplied Window package is not a valid LumaUI ZIP archive.");
            return false;
        }
        const LKT::String entry = requestedEntry.IsEmpty() ? LKT::String(L"MainWindow.xaml") : requestedEntry;
        if (!archive.Contains(entry))
        {
            SetError(error, LKT::String(L"The Window ZIP does not contain the XAML entry: ") + entry);
            return false;
        }
        if (!archive.GetBytes(entry, xamlBytes))
        {
            SetError(error,
                     LKT::String(
                         L"Unable to extract the Window XAML entry. Check the ZIP password and STORE compression: ") +
                         entry);
            return false;
        }
        return true;
    }

    bool ParseWindowStream(IStream* stream,
                           LUI::Window& window,
                           LKT::String* errorMessage,
                           bool quitOnClose,
                           const void* sourceZipData,
                           LKT::usize sourceZipSize,
                           const LKT::String& sourceZipPassword,
                           HMODULE resourceModule,
                           const LUI::XamlWindowLoadOptions* loadOptions = nullptr)
    {
        using namespace LUI;
        LoadOptionsScope scope(loadOptions);
        LKT::String localError;
        LKT::String* error = errorMessage ? errorMessage : &localError;
        error->Clear();
        if (!stream)
        {
            SetError(error, L"The XAML input stream is null.");
            return false;
        }

        if (window.Handle())
        {
            SetError(error, L"LoadWindow requires a new, uncreated Window; do not replace a live tree in place.");
            return false;
        }
        if (!ValidateXamlStream(stream, error, loadOptions ? loadOptions->diagnostic : nullptr))
            return false;
        if (loadOptions && !loadOptions->assetBaseDirectory.IsEmpty())
            window.SetAssetBaseDirectory(loadOptions->assetBaseDirectory);

        IXmlReader* reader = nullptr;
        HRESULT hr = ::CreateXmlReader(__uuidof(IXmlReader), reinterpret_cast<void**>(&reader), nullptr);
        if (FAILED(hr) || !reader)
        {
            SetError(error, L"Unable to create the XmlLite reader.");
            return false;
        }
        hr = reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit);
        if (SUCCEEDED(hr)) hr = reader->SetProperty(XmlReaderProperty_MaxElementDepth, 128);
        if (SUCCEEDED(hr)) hr = reader->SetInput(stream);
        if (FAILED(hr))
        {
            reader->Release();
            SetError(error, L"Unable to attach the XAML stream to XmlLite.");
            return false;
        }

        XmlNodeType type = XmlNodeType_None;
        bool result = false;
        ResourceDictionary resources;
        PendingAnimationList animations;
        LKT::PointerArray pendingFloatPanels;
        LKT::PointerArray pendingBadges;
        UIElement* pendingCaption = nullptr;
        bool floatPanelsRead = false;
        bool badgesRead = false;
        bool captionRead = false;

        while (reader->Read(&type) == S_OK)
        {
            if (type != XmlNodeType_Element)
                continue;
            if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Window"))
            {
                SetError(error, L"The XAML root element must be Window.");
                break;
            }

            AttributeList attributes;
            if (!ReadAttributes(reader, attributes))
            {
                SetError(error, L"Out of memory while reading Window attributes.");
                break;
            }

            WindowOptions options{};
            options.quitOnClose = quitOnClose;
            int resourceZipId = 0;
            LKT::String resourceZipPassword;
            if (const LKT::String* title = FindAttribute(attributes, L"Title"))
                options.title = *title;
            if (const LKT::String* theme = FindAttribute(attributes, L"Theme"))
                options.theme = ParseThemeKind(*theme);
            if (const LKT::String* accent = FindAttribute(attributes, L"AccentColor"))
            {
                Color color{};
                if (Color::TryParse(*accent, color))
                {
                    options.accentColor = color;
                    options.hasAccentColor = true;
                }
            }
            int integer = 0;
            if (ParseInt(attributes, L"ResourceZipId", integer) && integer > 0)
                resourceZipId = integer;
            if (const LKT::String* password = FindAttribute(attributes, L"ResourceZipPassword"))
                resourceZipPassword = *password;
            if (ParseInt(attributes, L"Width", integer) && integer > 0)
                options.width = integer;
            if (ParseInt(attributes, L"Height", integer) && integer > 0)
                options.height = integer;
            bool boolean = false;
            if (ParseBool(attributes, L"CustomCaption", boolean))
                options.customCaption = boolean;
            if (ParseBool(attributes, L"SystemCaptionButtons", boolean))
                options.systemCaptionButtons = boolean;
            if (options.systemCaptionButtons && !options.customCaption)
            {
                SetError(error, L"SystemCaptionButtons requires CustomCaption=True.");
                break;
            }
            float realValue = 0.0f;
            if (ParseFloat(attributes, L"CaptionHeight", realValue) && realValue >= 28.0f)
                options.captionHeight = realValue;
            if (ParseBool(attributes, L"FrostedGlass", boolean))
                options.frostedGlass = boolean;
            if (ParseFloat(attributes, L"FrostedGlassBlurRadius", realValue) && realValue >= 0.0f)
                options.frostedGlassBlurRadius = realValue;
            if (const LKT::String* quality = FindAttribute(attributes, L"FrostedGlassQuality"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*quality, L"High"))
                    options.frostedGlassQuality = FrostedGlassQuality::High;
                else if (LKT::StringUtil::EqualsIgnoreCase(*quality, L"Normal"))
                    options.frostedGlassQuality = FrostedGlassQuality::Normal;
                else if (LKT::StringUtil::EqualsIgnoreCase(*quality, L"Performance"))
                    options.frostedGlassQuality = FrostedGlassQuality::Performance;
                else
                    options.frostedGlassQuality = FrostedGlassQuality::Auto;
            }
            if (ParseFloat(attributes, L"FrostedGlassCacheMargin", realValue) && realValue >= 0.0f)
                options.frostedGlassCacheMargin = realValue;
            if (ParseInt(attributes, L"FrostedGlassInteractiveFps", integer) && integer >= 0)
                options.frostedGlassInteractiveFps = static_cast<unsigned int>(integer);
            if (ParseBool(attributes, L"FrostedGlassPreferGpu", boolean))
                options.frostedGlassPreferGpu = boolean;
            if (const LKT::String* moveMode = FindAttribute(attributes, L"FrostedGlassMoveResizeMode"))
            {
                if (LKT::StringUtil::EqualsIgnoreCase(*moveMode, L"OutlineFrame") ||
                    LKT::StringUtil::EqualsIgnoreCase(*moveMode, L"Frame") ||
                    LKT::StringUtil::EqualsIgnoreCase(*moveMode, L"Outline"))
                    options.frostedGlassMoveResizeMode = FrostedGlassMoveResizeMode::OutlineFrame;
                else
                    options.frostedGlassMoveResizeMode = FrostedGlassMoveResizeMode::SolidColor;
            }
            if (ParseFloat(attributes, L"FrostedGlassOutlineThickness", realValue) && realValue > 0.0f)
                options.frostedGlassOutlineThickness = realValue;
            if (ParseBool(attributes, L"ShowFpsOverlay", boolean))
                options.showFpsOverlay = boolean;
            if (ParseBool(attributes, L"FrostedGlassUseThemeTint", boolean))
                options.useThemeFrostedGlassTint = boolean;
            if (const LKT::String* tint = FindAttribute(attributes, L"FrostedGlassTint"))
            {
                Color color{};
                if (Color::TryParse(*tint, color))
                {
                    options.frostedGlassTint = color;
                    options.useThemeFrostedGlassTint = false;
                }
            }
            const LKT::String* back = FindAttribute(attributes, L"Back");
            if (!back)
                back = FindAttribute(attributes, L"Background");
            if (back)
            {
                Color color{};
                if (Color::TryParse(*back, color))
                {
                    options.backColor = color;
                    options.useThemeBack = false;
                }
            }

            if (loadOptions && loadOptions->strictAttributes)
            {
                for (LKT::usize i = 0; i < attributes.Count(); ++i)
                {
                    const Attribute* attribute = attributes.At(i);
                    if (attribute && !attribute->consumed)
                    {
                        SetError(error, LKT::String(L"Unknown Window attribute: ") + attribute->name);
                        break;
                    }
                }
                if (!error->IsEmpty()) break;
            }

            UIElement* content = nullptr;
            if (reader->IsEmptyElement() == FALSE)
            {
                while (reader->Read(&type) == S_OK)
                {
                    if (type == XmlNodeType_Element)
                    {
                        const LKT::String name = LocalName(reader);
                        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Window.Resources"))
                        {
                            if (!ReadResources(reader, resources, error))
                                break;
                            continue;
                        }
                        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Window.Animations"))
                        {
                            if (!ReadAnimations(reader, animations, error))
                                break;
                            continue;
                        }
                        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Window.Caption"))
                        {
                            if (captionRead)
                            {
                                SetError(error, L"Window.Caption can be declared only once.");
                                break;
                            }
                            captionRead = true;
                            if (!options.customCaption)
                            {
                                SetError(error, L"Window.Caption requires CustomCaption=True.");
                                break;
                            }
                            bool closed = reader->IsEmptyElement() != FALSE;
                            while (!closed && reader->Read(&type) == S_OK)
                            {
                                if (type == XmlNodeType_EndElement)
                                {
                                    closed = LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Window.Caption");
                                    break;
                                }
                                if (type == XmlNodeType_Text || type == XmlNodeType_CDATA)
                                {
                                    const wchar_t* text = nullptr;
                                    reader->GetValue(&text, nullptr);
                                    while (text && *text && iswspace(*text))
                                        ++text;
                                    if (text && *text)
                                    {
                                        SetError(error, L"Window.Caption accepts one visual element, not text.");
                                        break;
                                    }
                                }
                                if (type != XmlNodeType_Element)
                                    continue;
                                if (pendingCaption)
                                {
                                    SetError(error, L"Window.Caption requires exactly one visual element.");
                                    break;
                                }
                                pendingCaption = ReadElement(reader, resources, error);
                                if (!pendingCaption)
                                    break;
                            }
                            if (error->IsEmpty() && (!closed || !pendingCaption))
                                SetError(error, L"Window.Caption requires exactly one visual element and a closing tag.");
                            if (!error->IsEmpty())
                                break;
                            continue;
                        }
                        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Window.FloatPanels"))
                        {
                            if (floatPanelsRead)
                            {
                                SetError(error, L"Window.FloatPanels can be declared only once.");
                                break;
                            }
                            floatPanelsRead = true;
                            bool closed = reader->IsEmptyElement() != FALSE;
                            while (!closed && reader->Read(&type) == S_OK)
                            {
                                if (type == XmlNodeType_EndElement)
                                {
                                    closed =
                                        LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Window.FloatPanels");
                                    break;
                                }
                                if (type != XmlNodeType_Element)
                                    continue;
                                if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"FloatPanel"))
                                {
                                    SetError(error, L"Window.FloatPanels accepts FloatPanel elements only.");
                                    break;
                                }
                                UIElement* child = ReadElement(reader, resources, error);
                                if (!child)
                                    break;
                                if (!pendingFloatPanels.Add(child))
                                {
                                    delete child;
                                    SetError(error, L"Unable to allocate the Window FloatPanel collection.");
                                    break;
                                }
                            }
                            if (!closed && error->IsEmpty())
                                SetError(error, L"Unterminated Window.FloatPanels element.");
                            if (!error->IsEmpty())
                                break;
                            continue;
                        }
                        if (LKT::StringUtil::EqualsIgnoreCase(name, L"Window.Badges"))
                        {
                            if (badgesRead)
                            {
                                SetError(error, L"Window.Badges can be declared only once.");
                                break;
                            }
                            badgesRead = true;
                            bool closed = reader->IsEmptyElement() != FALSE;
                            while (!closed && reader->Read(&type) == S_OK)
                            {
                                if (type == XmlNodeType_EndElement)
                                {
                                    closed = LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Window.Badges");
                                    break;
                                }
                                if (type != XmlNodeType_Element)
                                    continue;
                                if (!LKT::StringUtil::EqualsIgnoreCase(LocalName(reader), L"Badge"))
                                {
                                    SetError(error, L"Window.Badges accepts Badge elements only.");
                                    break;
                                }
                                UIElement* child = ReadElement(reader, resources, error);
                                if (!child)
                                    break;
                                if (static_cast<Badge*>(child)->TargetName().IsEmpty())
                                {
                                    delete child;
                                    SetError(error, L"Badge requires TargetName (or PlacementTarget).");
                                    break;
                                }
                                if (!pendingBadges.Add(child))
                                {
                                    delete child;
                                    SetError(error, L"Unable to allocate the Window Badge collection.");
                                    break;
                                }
                            }
                            if (!closed && error->IsEmpty())
                                SetError(error, L"Unterminated Window.Badges element.");
                            if (!error->IsEmpty())
                                break;
                            continue;
                        }
                        if (content)
                        {
                            SetError(error, L"Window supports exactly one root content element.");
                            break;
                        }
                        content = ReadElement(reader, resources, error);
                        if (!content)
                            break;
                    }
                    else if (type == XmlNodeType_EndElement)
                    {
                        break;
                    }
                }
            }

            if (!error->IsEmpty())
            {
                delete content;
                content = nullptr;
                break;
            }

            // A ZIP used as the Window source is also the Window's res:// asset archive.
            // It takes precedence over ResourceZipId declared inside that same XAML,
            // avoiding a circular "load ZIP in order to read XAML from ZIP" dependency.
            if (sourceZipData && sourceZipSize > 0)
            {
                if (!window.AssetResources().LoadZipFromMemory(sourceZipData, sourceZipSize, sourceZipPassword))
                {
                    delete content;
                    SetError(error, L"Unable to attach the source Window ZIP as the asset resource archive.");
                    break;
                }
            }
            else if (resourceZipId > 0 && !window.AssetResources().LoadZipFromResource(
                                              resourceModule ? resourceModule : ::GetModuleHandleW(nullptr),
                                              resourceZipId,
                                              resourceZipPassword))
            {
                delete content;
                SetError(error, L"Unable to load the Window ResourceZipId RCDATA package.");
                break;
            }

            window.ReplaceResources(resources);
            if (!window.Create(options))
            {
                delete content;
                SetError(error, L"Unable to create the native LumaUI window.");
                break;
            }

            if (content)
            {
                window.SetContent(content);
                content = nullptr;
            }

            if (pendingCaption)
            {
                if (!window.SetCaptionContent(pendingCaption))
                {
                    SetError(error, L"Unable to attach Window.Caption content.");
                    break;
                }
                pendingCaption = nullptr;
            }

            for (LKT::usize i = 0; i < pendingFloatPanels.Count(); ++i)
            {
                FloatPanel* panel = static_cast<FloatPanel*>(pendingFloatPanels.At(i));
                if (!window.AddFloatPanel(panel))
                {
                    SetError(error, L"Unable to attach FloatPanel to its Window floating layer.");
                    break;
                }
                pendingFloatPanels.SetAt(i, nullptr);
            }
            if (!error->IsEmpty())
                break;

            for (LKT::usize i = 0; i < pendingBadges.Count(); ++i)
            {
                Badge* badge = static_cast<Badge*>(pendingBadges.At(i));
                if (!window.AddBadge(badge))
                {
                    SetError(error, L"Unable to attach Badge to its Window.");
                    break;
                }
                pendingBadges.SetAt(i, nullptr);
            }
            if (!error->IsEmpty())
                break;
            window.ArrangeBadges();
            window.Bindings().RefreshAll();
            if (loadOptions && loadOptions->strictAttributes &&
                (window.Bindings().UnresolvedCount() != 0 || window.Bindings().FailedTransferCount() != 0))
            {
                SetError(error, window.Bindings().LastError().IsEmpty()
                    ? LKT::String(L"Unresolved ElementName binding; check source names.")
                    : window.Bindings().LastError());
                break;
            }


            for (LKT::usize i = 0; i < animations.Count(); ++i)
            {
                PendingAnimation* animation = animations.At(i);
                if (!animation)
                    continue;
                UIElement* target = window.FindName(animation->targetName);
                if (!target)
                    continue;

                if (animation->hasFrom)
                {
                    window.Animations().Begin(target,
                                              animation->property,
                                              animation->from,
                                              animation->to,
                                              animation->duration,
                                              animation->easing,
                                              animation->autoReverse);
                }
                else
                {
                    double from = 0.0;
                    if (PropertyEngine::GetDouble(*target, animation->property, from))
                    {
                        window.Animations().Begin(target,
                                                  animation->property,
                                                  from,
                                                  animation->to,
                                                  animation->duration,
                                                  animation->easing,
                                                  animation->autoReverse);
                    }
                }
            }

            result = true;
            break;
        }

        delete pendingCaption;
        pendingCaption = nullptr;
        for (LKT::usize i = 0; i < pendingFloatPanels.Count(); ++i)
            delete static_cast<FloatPanel*>(pendingFloatPanels.At(i));
        pendingFloatPanels.Clear();
        for (LKT::usize i = 0; i < pendingBadges.Count(); ++i)
            delete static_cast<Badge*>(pendingBadges.At(i));
        pendingBadges.Clear();
        if (!result && loadOptions && loadOptions->diagnostic)
        {
            reader->GetLineNumber(&loadOptions->diagnostic->line);
            reader->GetLinePosition(&loadOptions->diagnostic->column);
            loadOptions->diagnostic->message = *error;
        }
        reader->Release();
        if (!result && window.Handle())
        {
            // An invalid candidate must not post WM_QUIT for the application.
            // Preserve a valid Designer preview and its message loop.
            window.SetQuitOnClose(false);
            window.Destroy();
        }
        if (!result && error->IsEmpty())
            SetError(error, L"No Window element was found in the XAML source.");
        return result;
    }
}

namespace LUI
{
    bool XamlReader::LoadWindowFromText(const LKT::String& text, Window& window,
                                       const XamlWindowLoadOptions& options,
                                       LKT::String* errorMessage)
    {
        LKT::String localError;
        LKT::String* error = errorMessage ? errorMessage : &localError;
        error->Clear();
        if (options.diagnostic) options.diagnostic->Clear();
        LoadOptionsScope scope(&options);
        LKT::ByteBuffer assets;
        if (!options.assetZipPath.IsEmpty() && !LKT::File::ReadAllBytes(options.assetZipPath, assets))
        {
            SetError(error, L"Unable to read the selected assets ZIP.");
            return false;
        }
        IStream* stream = CreateXamlTextStream(text, error);
        if (!stream)
        {
            if (options.diagnostic) options.diagnostic->message = *error;
            return false;
        }
        const bool result = ParseWindowStream(stream, window, error, options.quitOnClose,
            assets.IsEmpty() ? nullptr : assets.Data(), assets.Count(), options.zipPassword,
            options.resourceModule, &options);
        stream->Release();
        return result;
    }

    bool XamlReader::LoadWindowFromText(const LKT::String& text, Window& window,
                                       LKT::String* errorMessage, bool quitOnClose)
    {
        XamlWindowLoadOptions options{};
        options.quitOnClose = quitOnClose;
        return LoadWindowFromText(text, window, options, errorMessage);
    }

    bool XamlReader::LoadWindow(const LKT::String& sourcePath,
                                Window& window,
                                LKT::String* errorMessage,
                                bool quitOnClose)
    {
        XamlWindowLoadOptions options{};
        options.quitOnClose = quitOnClose;
        return LoadWindow(sourcePath, window, options, errorMessage);
    }

    bool XamlReader::LoadWindow(const LKT::String& sourcePath,
                                Window& window,
                                const XamlWindowLoadOptions& options,
                                LKT::String* errorMessage)
    {
        LKT::String localError;
        LKT::String* error = errorMessage ? errorMessage : &localError;
        error->Clear();

        XamlWindowLoadOptions effective = options;
        if (effective.diagnostic) effective.diagnostic->Clear();
        if (effective.assetBaseDirectory.IsEmpty())
        {
            wchar_t fullPath[32768]{};
            const DWORD n = ::GetFullPathNameW(sourcePath.CStr(), 32768, fullPath, nullptr);
            if (n > 0 && n < 32768)
                effective.assetBaseDirectory = LKT::Path::Parent(LKT::String(fullPath));
        }
        const bool useZip =
            options.sourceKind == XamlWindowSourceKind::Zip ||
            (options.sourceKind == XamlWindowSourceKind::Auto && EndsWithIgnoreCase(sourcePath, L".zip"));
        if (useZip)
        {
            LKT::ByteBuffer zipBytes;
            LKT::ByteBuffer xamlBytes;
            if (!LKT::File::ReadAllBytes(sourcePath, zipBytes))
            {
                SetError(error, LKT::String(L"Unable to read Window ZIP: ") + sourcePath);
                return false;
            }
            if (!ExtractXamlFromZip(zipBytes.Data(), zipBytes.Count(), options.zipPassword,
                                    options.xamlEntry, xamlBytes, error))
                return false;
            IStream* zipStream = CreateReadOnlyMemoryStream(xamlBytes.Data(), xamlBytes.Count(), error);
            if (!zipStream) return false;
            const bool loaded = ParseWindowStream(zipStream, window, error, options.quitOnClose,
                zipBytes.Data(), zipBytes.Count(), options.zipPassword,
                options.resourceModule, &effective);
            zipStream->Release();
            return loaded;
        }

        IStream* stream = nullptr;
        const HRESULT hr = ::SHCreateStreamOnFileEx(
            sourcePath.CStr(), STGM_READ | STGM_SHARE_DENY_WRITE, FILE_ATTRIBUTE_NORMAL, FALSE, nullptr, &stream);
        if (FAILED(hr) || !stream)
        {
            SetError(error, LKT::String(L"Unable to open XAML file: ") + sourcePath);
            return false;
        }
        const bool result =
            ParseWindowStream(stream,
                              window,
                              error,
                              options.quitOnClose,
                              nullptr,
                              0,
                              LKT::String(),
                              options.resourceModule ? options.resourceModule : ::GetModuleHandleW(nullptr),
                              &effective);
        stream->Release();
        return result;
    }

    bool XamlReader::LoadWindow(const LKT::String& sourcePath,
                                Window& window,
                                const LKT::String& zipPassword,
                                LKT::String* errorMessage,
                                bool quitOnClose,
                                const LKT::String& xamlEntry)
    {
        XamlWindowLoadOptions options{};
        options.zipPassword = zipPassword;
        options.xamlEntry = xamlEntry;
        options.quitOnClose = quitOnClose;
        return LoadWindow(sourcePath, window, options, errorMessage);
    }

    bool XamlReader::LoadWindow(int resourceId,
                                Window& window,
                                LKT::String* errorMessage,
                                bool quitOnClose,
                                HMODULE module,
                                const wchar_t* resourceType)
    {
        return LoadWindowFromResource(resourceId, window, errorMessage, quitOnClose, module, resourceType);
    }

    bool XamlReader::LoadWindow(int resourceId,
                                Window& window,
                                const XamlWindowLoadOptions& options,
                                LKT::String* errorMessage)
    {
        return LoadWindowFromResource(resourceId, window, options, errorMessage);
    }

    bool XamlReader::LoadWindowFromZip(const LKT::String& zipPath,
                                       Window& window,
                                       const LKT::String& password,
                                       const LKT::String& xamlEntry,
                                       LKT::String* errorMessage,
                                       bool quitOnClose)
    {
        XamlWindowLoadOptions options{};
        options.sourceKind = XamlWindowSourceKind::Zip;
        options.zipPassword = password;
        options.xamlEntry = xamlEntry;
        options.quitOnClose = quitOnClose;
        return LoadWindow(zipPath, window, options, errorMessage);
    }

    bool XamlReader::LoadWindowFromResource(int resourceId,
                                            Window& window,
                                            LKT::String* errorMessage,
                                            bool quitOnClose,
                                            HMODULE module,
                                            const wchar_t* resourceType)
    {
        XamlWindowLoadOptions options{};
        options.quitOnClose = quitOnClose;
        options.resourceModule = module;
        options.resourceType = resourceType;
        return LoadWindowFromResource(resourceId, window, options, errorMessage);
    }

    bool XamlReader::LoadWindowFromResource(int resourceId,
                                            Window& window,
                                            const XamlWindowLoadOptions& options,
                                            LKT::String* errorMessage)
    {
        LKT::String localError;
        LKT::String* error = errorMessage ? errorMessage : &localError;
        error->Clear();

        HMODULE module = options.resourceModule ? options.resourceModule : ::GetModuleHandleW(nullptr);
        const wchar_t* resourceType = options.resourceType ? options.resourceType : RT_RCDATA;
        const void* resourceData = nullptr;
        LKT::usize resourceSize = 0;
        if (!GetResourceData(module, resourceId, resourceType, resourceData, resourceSize, error))
            return false;

        const bool useZip =
            options.sourceKind == XamlWindowSourceKind::Zip ||
            (options.sourceKind == XamlWindowSourceKind::Auto && HasZipSignature(resourceData, resourceSize));
        if (useZip)
        {
            LKT::ByteBuffer xamlBytes;
            if (!ExtractXamlFromZip(
                    resourceData, resourceSize, options.zipPassword, options.xamlEntry, xamlBytes, error))
                return false;
            IStream* stream = CreateReadOnlyMemoryStream(xamlBytes.Data(), xamlBytes.Count(), error);
            if (!stream)
                return false;
            const bool result = ParseWindowStream(
                stream, window, error, options.quitOnClose, resourceData, resourceSize, options.zipPassword, module, &options);
            stream->Release();
            return result;
        }

        IStream* stream = CreateReadOnlyMemoryStream(resourceData, resourceSize, error);
        if (!stream)
            return false;
        const bool result =
            ParseWindowStream(stream, window, error, options.quitOnClose, nullptr, 0, LKT::String(), module, &options);
        stream->Release();
        return result;
    }

    bool XamlReader::LoadWindowFromZipResource(int resourceId,
                                               Window& window,
                                               const LKT::String& password,
                                               const LKT::String& xamlEntry,
                                               LKT::String* errorMessage,
                                               bool quitOnClose,
                                               HMODULE module,
                                               const wchar_t* resourceType)
    {
        XamlWindowLoadOptions options{};
        options.sourceKind = XamlWindowSourceKind::Zip;
        options.xamlEntry = xamlEntry;
        options.zipPassword = password;
        options.resourceModule = module;
        options.resourceType = resourceType;
        options.quitOnClose = quitOnClose;
        return LoadWindowFromResource(resourceId, window, options, errorMessage);
    }
}
