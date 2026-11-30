#include <LumaUI/Platform/Automation.h>
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/UIElement.h>
#include <LumaUI/UI/Button.h>
#include <LumaUI/UI/CheckBox.h>
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/ListView.h>
#include <LumaUI/UI/ComboBox.h>
#include <LumaUI/UI/TreeView.h>
#include <LumaUI/UI/MenuBar.h>
#include <LumaUI/UI/Navigation.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/Core/Property.h>
#include <LumaUI/Core/Application.h>
#include <OleAuto.h>

#pragma comment(lib, "uiautomationcore.lib")
#pragma comment(lib, "oleaut32.lib")

namespace
{
    using namespace LUI;

    CONTROLTYPEID ControlTypeFor(UIElement* element)
    {
        if (dynamic_cast<CheckBox*>(element))
            return UIA_CheckBoxControlTypeId;
        if (dynamic_cast<ComboBox*>(element))
            return UIA_ComboBoxControlTypeId;
        if (dynamic_cast<ListView*>(element))
            return UIA_ListControlTypeId;
        if (dynamic_cast<TreeView*>(element))
            return UIA_TreeControlTypeId;
        if (dynamic_cast<Navigation*>(element))
            return UIA_MenuControlTypeId;
        if (dynamic_cast<MenuBar*>(element))
            return UIA_MenuBarControlTypeId;
        if (dynamic_cast<TextBox*>(element))
            return UIA_EditControlTypeId;
        if (dynamic_cast<Button*>(element))
            return UIA_ButtonControlTypeId;
        if (dynamic_cast<TextBlock*>(element))
            return UIA_TextControlTypeId;
        return UIA_PaneControlTypeId;
    }

    LKT::String AccessibleName(UIElement* element)
    {
        if (!element)
            return LKT::String(L"LumaUI Window");
        if (!element->Name().IsEmpty())
            return element->Name();
        if (Button* button = dynamic_cast<Button*>(element))
            return button->Text();
        if (TextBlock* text = dynamic_cast<TextBlock*>(element))
            return text->Text();
        if (TextBox* edit = dynamic_cast<TextBox*>(element))
            return edit->Placeholder().IsEmpty() ? edit->Text() : edit->Placeholder();
        return PropertyEngine::TypeName(*element);
    }

    enum class AutomationActionKind
    {
        Focus,
        Invoke,
        Toggle,
        SetValue
    };

    struct AutomationAction
    {
        AutomationActionKind kind = AutomationActionKind::Focus;
        Window* window = nullptr;
        UIElement* element = nullptr;
        LKT::String value;
        HRESULT result = E_FAIL;
    };

    void ExecuteAutomationAction(void* context)
    {
        AutomationAction* action = static_cast<AutomationAction*>(context);
        if (!action || !action->window)
            return;
        action->result = UIA_E_NOTSUPPORTED;
        switch (action->kind)
        {
            case AutomationActionKind::Focus:
                ::SetFocus(action->window->Handle());
                action->result = (!action->element || action->element->Focus()) ? S_OK : UIA_E_NOTSUPPORTED;
                break;
            case AutomationActionKind::Invoke:
                if (Button* button = dynamic_cast<Button*>(action->element))
                {
                    button->PerformClick();
                    action->result = S_OK;
                }
                break;
            case AutomationActionKind::Toggle:
                if (CheckBox* check = dynamic_cast<CheckBox*>(action->element))
                {
                    check->SetChecked(!check->IsChecked());
                    action->result = S_OK;
                }
                break;
            case AutomationActionKind::SetValue:
                if (TextBox* edit = dynamic_cast<TextBox*>(action->element))
                {
                    if (edit->IsReadOnly())
                        action->result = UIA_E_NOTSUPPORTED;
                    else
                    {
                        edit->SetText(action->value);
                        action->result = S_OK;
                    }
                }
                break;
        }
    }

    HRESULT RunOnUiThread(AutomationAction& action)
    {
        if (!action.window)
            return UIA_E_ELEMENTNOTAVAILABLE;
        if (action.window->CheckAccess())
        {
            ExecuteAutomationAction(&action);
            return action.result;
        }
        Application* app = Application::Current();
        if (!app)
            return UIA_E_ELEMENTNOTAVAILABLE;
        if (!app->GetDispatcher().Invoke(&ExecuteAutomationAction, &action, 5000))
            return UIA_E_ELEMENTNOTAVAILABLE;
        return action.result;
    }

    class AutomationProvider final : public IRawElementProviderSimple,
                                     public IRawElementProviderFragment,
                                     public IRawElementProviderFragmentRoot,
                                     public IInvokeProvider,
                                     public IToggleProvider,
                                     public IValueProvider
    {
    public:
        AutomationProvider(Window* window, UIElement* element) : m_window(window), m_element(element)
        {
        }

        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** object) override
        {
            if (!object)
                return E_INVALIDARG;
            *object = nullptr;
            if (riid == __uuidof(IUnknown) || riid == __uuidof(IRawElementProviderSimple))
                *object = static_cast<IRawElementProviderSimple*>(this);
            else if (riid == __uuidof(IRawElementProviderFragment))
                *object = static_cast<IRawElementProviderFragment*>(this);
            else if (riid == __uuidof(IRawElementProviderFragmentRoot) && IsRoot())
                *object = static_cast<IRawElementProviderFragmentRoot*>(this);
            else if (riid == __uuidof(IInvokeProvider) && dynamic_cast<Button*>(m_element) &&
                     !dynamic_cast<CheckBox*>(m_element))
                *object = static_cast<IInvokeProvider*>(this);
            else if (riid == __uuidof(IToggleProvider) && dynamic_cast<CheckBox*>(m_element))
                *object = static_cast<IToggleProvider*>(this);
            else if (riid == __uuidof(IValueProvider) && dynamic_cast<TextBox*>(m_element))
                *object = static_cast<IValueProvider*>(this);
            else
                return E_NOINTERFACE;
            AddRef();
            return S_OK;
        }

        ULONG STDMETHODCALLTYPE AddRef() override
        {
            return static_cast<ULONG>(::InterlockedIncrement(&m_refs));
        }

        ULONG STDMETHODCALLTYPE Release() override
        {
            const LONG value = ::InterlockedDecrement(&m_refs);
            if (value == 0)
                delete this;
            return static_cast<ULONG>(value);
        }

        HRESULT STDMETHODCALLTYPE get_ProviderOptions(ProviderOptions* options) override
        {
            if (!options)
                return E_INVALIDARG;
            *options = ProviderOptions_ServerSideProvider;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetPatternProvider(PATTERNID patternId, IUnknown** provider) override
        {
            if (!provider)
                return E_INVALIDARG;
            *provider = nullptr;
            if (patternId == UIA_InvokePatternId && dynamic_cast<Button*>(m_element) &&
                !dynamic_cast<CheckBox*>(m_element))
                return QueryInterface(__uuidof(IInvokeProvider), reinterpret_cast<void**>(provider));
            if (patternId == UIA_TogglePatternId && dynamic_cast<CheckBox*>(m_element))
                return QueryInterface(__uuidof(IToggleProvider), reinterpret_cast<void**>(provider));
            if (patternId == UIA_ValuePatternId && dynamic_cast<TextBox*>(m_element))
                return QueryInterface(__uuidof(IValueProvider), reinterpret_cast<void**>(provider));
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetPropertyValue(PROPERTYID id, VARIANT* value) override
        {
            if (!value)
                return E_INVALIDARG;
            ::VariantInit(value);
            if (id == UIA_NamePropertyId)
            {
                const LKT::String name = AccessibleName(m_element);
                value->vt = VT_BSTR;
                value->bstrVal = ::SysAllocString(name.CStr());
            }
            else if (id == UIA_AutomationIdPropertyId)
            {
                value->vt = VT_BSTR;
                value->bstrVal = ::SysAllocString(m_element ? m_element->Name().CStr() : L"LumaUIRoot");
            }
            else if (id == UIA_ClassNamePropertyId)
            {
                const LKT::String type = m_element ? PropertyEngine::TypeName(*m_element) : LKT::String(L"Window");
                value->vt = VT_BSTR;
                value->bstrVal = ::SysAllocString(type.CStr());
            }
            else if (id == UIA_ControlTypePropertyId)
            {
                value->vt = VT_I4;
                value->lVal = IsRoot() ? UIA_WindowControlTypeId : ControlTypeFor(m_element);
            }
            else if (id == UIA_IsKeyboardFocusablePropertyId)
            {
                value->vt = VT_BOOL;
                value->boolVal = (m_element && m_element->Focusable()) ? VARIANT_TRUE : VARIANT_FALSE;
            }
            else if (id == UIA_HasKeyboardFocusPropertyId)
            {
                value->vt = VT_BOOL;
                value->boolVal = (m_element && m_element->IsFocused()) ? VARIANT_TRUE : VARIANT_FALSE;
            }
            else if (id == UIA_IsEnabledPropertyId)
            {
                value->vt = VT_BOOL;
                TextBox* edit = dynamic_cast<TextBox*>(m_element);
                value->boolVal = (!edit || edit->IsEnabled()) ? VARIANT_TRUE : VARIANT_FALSE;
            }
            else if (id == UIA_IsPasswordPropertyId)
            {
                value->vt = VT_BOOL;
                TextBox* edit = dynamic_cast<TextBox*>(m_element);
                value->boolVal = (edit && edit->IsPassword()) ? VARIANT_TRUE : VARIANT_FALSE;
            }
            else if (id == UIA_IsControlElementPropertyId || id == UIA_IsContentElementPropertyId)
            {
                value->vt = VT_BOOL;
                value->boolVal = VARIANT_TRUE;
            }
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE get_HostRawElementProvider(IRawElementProviderSimple** provider) override
        {
            if (!provider)
                return E_INVALIDARG;
            *provider = nullptr;
            return IsRoot() && m_window && m_window->Handle() ? ::UiaHostProviderFromHwnd(m_window->Handle(), provider)
                                                              : S_OK;
        }

        HRESULT STDMETHODCALLTYPE Navigate(NavigateDirection direction, IRawElementProviderFragment** provider) override
        {
            if (!provider)
                return E_INVALIDARG;
            *provider = nullptr;
            if (!m_window)
                return S_OK;
            UIElement* destination = nullptr;
            bool destinationRoot = false;
            if (IsRoot())
            {
                const LKT::usize count = m_window->AutomationRootCount();
                if (count > 0 && direction == NavigateDirection_FirstChild)
                    destination = m_window->AutomationRootAt(0);
                else if (count > 0 && direction == NavigateDirection_LastChild)
                    destination = m_window->AutomationRootAt(count - 1);
            }
            else if (direction == NavigateDirection_Parent)
            {
                if (m_element->Parent())
                    destination = m_element->Parent();
                else
                    destinationRoot = true;
            }
            else if (direction == NavigateDirection_FirstChild && m_element->AutomationChildCount() > 0)
                destination = m_element->AutomationChildAt(0);
            else if (direction == NavigateDirection_LastChild && m_element->AutomationChildCount() > 0)
                destination = m_element->AutomationChildAt(m_element->AutomationChildCount() - 1);
            else if (direction == NavigateDirection_NextSibling || direction == NavigateDirection_PreviousSibling)
            {
                UIElement* parent = m_element->Parent();
                if (parent)
                {
                    const LKT::usize count = parent->AutomationChildCount();
                    for (LKT::usize i = 0; i < count; ++i)
                    {
                        if (parent->AutomationChildAt(i) == m_element)
                        {
                            if (direction == NavigateDirection_NextSibling && i + 1 < count)
                                destination = parent->AutomationChildAt(i + 1);
                            if (direction == NavigateDirection_PreviousSibling && i > 0)
                                destination = parent->AutomationChildAt(i - 1);
                            break;
                        }
                    }
                }
                else
                {
                    const LKT::usize count = m_window->AutomationRootCount();
                    for (LKT::usize i = 0; i < count; ++i)
                    {
                        if (m_window->AutomationRootAt(i) != m_element)
                            continue;
                        if (direction == NavigateDirection_NextSibling && i + 1 < count)
                            destination = m_window->AutomationRootAt(i + 1);
                        else if (direction == NavigateDirection_PreviousSibling && i > 0)
                            destination = m_window->AutomationRootAt(i - 1);
                        break;
                    }
                }
            }
            if (destination || destinationRoot)
                *provider = static_cast<IRawElementProviderFragment*>(
                    new AutomationProvider(m_window, destinationRoot ? nullptr : destination));
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetRuntimeId(SAFEARRAY** runtimeId) override
        {
            if (!runtimeId)
                return E_INVALIDARG;
            *runtimeId = ::SafeArrayCreateVector(VT_I4, 0, 3);
            if (!*runtimeId)
                return E_OUTOFMEMORY;
            LONG* values = nullptr;
            if (FAILED(::SafeArrayAccessData(*runtimeId, reinterpret_cast<void**>(&values))))
                return E_FAIL;
            const UINT_PTR identity =
                reinterpret_cast<UINT_PTR>(m_element ? static_cast<void*>(m_element) : static_cast<void*>(m_window));
            values[0] = UiaAppendRuntimeId;
            values[1] = static_cast<LONG>(identity & 0xFFFFFFFFu);
#if defined(_WIN64)
            values[2] = static_cast<LONG>((identity >> 32) & 0xFFFFFFFFu);
#else
            values[2] = 0;
#endif
            ::SafeArrayUnaccessData(*runtimeId);
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE get_BoundingRectangle(UiaRect* rectangle) override
        {
            if (!rectangle || !m_window)
                return E_INVALIDARG;
            RECT r{};
            if (IsRoot())
                ::GetWindowRect(m_window->Handle(), &r);
            else
                r = m_window->ElementScreenRect(m_element);
            rectangle->left = static_cast<double>(r.left);
            rectangle->top = static_cast<double>(r.top);
            rectangle->width = static_cast<double>(r.right - r.left);
            rectangle->height = static_cast<double>(r.bottom - r.top);
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetEmbeddedFragmentRoots(SAFEARRAY** roots) override
        {
            if (!roots)
                return E_INVALIDARG;
            *roots = nullptr;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE SetFocus() override
        {
            AutomationAction action{};
            action.kind = AutomationActionKind::Focus;
            action.window = m_window;
            action.element = m_element;
            return RunOnUiThread(action);
        }

        HRESULT STDMETHODCALLTYPE get_FragmentRoot(IRawElementProviderFragmentRoot** root) override
        {
            if (!root || !m_window)
                return E_INVALIDARG;
            *root = static_cast<IRawElementProviderFragmentRoot*>(new AutomationProvider(m_window, nullptr));
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE ElementProviderFromPoint(double x,
                                                           double y,
                                                           IRawElementProviderFragment** provider) override
        {
            if (!provider)
                return E_INVALIDARG;
            *provider = nullptr;
            if (!m_window)
                return S_OK;
            POINT point{static_cast<LONG>(x), static_cast<LONG>(y)};
            UIElement* element = m_window->HitTestScreenPoint(point);
            if (element)
                *provider = static_cast<IRawElementProviderFragment*>(new AutomationProvider(m_window, element));
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE GetFocus(IRawElementProviderFragment** provider) override
        {
            if (!provider)
                return E_INVALIDARG;
            *provider = nullptr;
            if (m_window && m_window->FocusedElement())
                *provider = static_cast<IRawElementProviderFragment*>(
                    new AutomationProvider(m_window, m_window->FocusedElement()));
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE Invoke() override
        {
            if (!dynamic_cast<Button*>(m_element) || dynamic_cast<CheckBox*>(m_element))
                return UIA_E_NOTSUPPORTED;
            AutomationAction action{};
            action.kind = AutomationActionKind::Invoke;
            action.window = m_window;
            action.element = m_element;
            return RunOnUiThread(action);
        }

        HRESULT STDMETHODCALLTYPE Toggle() override
        {
            if (!dynamic_cast<CheckBox*>(m_element))
                return UIA_E_NOTSUPPORTED;
            AutomationAction action{};
            action.kind = AutomationActionKind::Toggle;
            action.window = m_window;
            action.element = m_element;
            return RunOnUiThread(action);
        }

        HRESULT STDMETHODCALLTYPE get_ToggleState(ToggleState* state) override
        {
            if (!state)
                return E_INVALIDARG;
            CheckBox* check = dynamic_cast<CheckBox*>(m_element);
            if (!check)
                return UIA_E_NOTSUPPORTED;
            *state = check->IsChecked() ? ToggleState_On : ToggleState_Off;
            return S_OK;
        }

        HRESULT STDMETHODCALLTYPE SetValue(LPCWSTR value) override
        {
            TextBox* edit = dynamic_cast<TextBox*>(m_element);
            if (!edit || !edit->IsEnabled() || edit->IsReadOnly())
                return UIA_E_NOTSUPPORTED;
            AutomationAction action{};
            action.kind = AutomationActionKind::SetValue;
            action.window = m_window;
            action.element = m_element;
            action.value = value ? value : L"";
            return RunOnUiThread(action);
        }

        HRESULT STDMETHODCALLTYPE get_Value(BSTR* value) override
        {
            if (!value)
                return E_INVALIDARG;
            TextBox* edit = dynamic_cast<TextBox*>(m_element);
            if (!edit)
                return UIA_E_NOTSUPPORTED;
            if (edit->IsPassword())
                return E_ACCESSDENIED;
            *value = ::SysAllocString(edit->Text().CStr());
            return *value ? S_OK : E_OUTOFMEMORY;
        }

        HRESULT STDMETHODCALLTYPE get_IsReadOnly(BOOL* readOnly) override
        {
            if (!readOnly)
                return E_INVALIDARG;
            TextBox* edit = dynamic_cast<TextBox*>(m_element);
            if (!edit)
                return UIA_E_NOTSUPPORTED;
            *readOnly = (!edit->IsEnabled() || edit->IsReadOnly()) ? TRUE : FALSE;
            return S_OK;
        }

    private:
        bool IsRoot() const noexcept
        {
            return m_element == nullptr;
        }

        volatile LONG m_refs = 1;
        Window* m_window = nullptr;
        UIElement* m_element = nullptr;
    };
}

namespace LUI
{
    LRESULT HandleAutomationGetObject(Window* window, WPARAM wParam, LPARAM lParam)
    {
        if (!window || !window->Handle())
            return 0;
        AutomationProvider* provider = new AutomationProvider(window, nullptr);
        const LRESULT result = ::UiaReturnRawElementProvider(
            window->Handle(), wParam, lParam, static_cast<IRawElementProviderSimple*>(provider));
        provider->Release();
        return result;
    }
}
