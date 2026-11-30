#pragma once

#include <LumaKit/Text/String.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

namespace LUI
{
    class Window;

    enum class XamlWindowSourceKind
    {
        Auto,
        Xaml,
        Zip
    };

    struct XamlDiagnostic
    {
        unsigned int line = 0;       // 1-based when available, otherwise 0.
        unsigned int column = 0;
        long errorCode = 0;
        LKT::String message;

        void Clear()
        {
            line = column = 0;
            errorCode = 0;
            message.Clear();
        }
    };

    // Shared options for loading a Window layout from a disk file or Win32 resource.
    // Auto selects ZIP for *.zip disk paths and by the PK ZIP signature for RCDATA.
    // ZIP packages use MainWindow.xaml by default and may be plain or ZipCrypto-protected.
    struct XamlWindowLoadOptions
    {
        XamlWindowSourceKind sourceKind = XamlWindowSourceKind::Auto;
        LKT::String xamlEntry = L"MainWindow.xaml";
        LKT::String zipPassword;
        HMODULE resourceModule = nullptr;
        const wchar_t* resourceType = RT_RCDATA;
        bool quitOnClose = true;
        bool strictAttributes = false; // Designer enables this; legacy apps remain permissive.
        LKT::String assetBaseDirectory;
        LKT::String assetZipPath;       // Optional assets for in-memory Designer XAML.
        XamlDiagnostic* diagnostic = nullptr; // Borrowed only for this call.
    };

    class XamlReader final
    {
    public:
        // No temporary file. The text is encoded as UTF-8 and parsed by the same
        // XmlLite/control loader. The Window must be new/uncreated on entry.
        static bool LoadWindowFromText(const LKT::String& text, Window& window,
                                       const XamlWindowLoadOptions& options,
                                       LKT::String* errorMessage = nullptr);
        static bool LoadWindowFromText(const LKT::String& text, Window& window,
                                       LKT::String* errorMessage = nullptr,
                                       bool quitOnClose = true);
        // XML structure/root/name validation only; this does NOT instantiate or
        // validate every control property. Full preview uses LoadWindowFromText.
        static bool ValidateWindowText(const LKT::String& text, XamlDiagnostic* diagnostic = nullptr);

        // Existing source-compatible entry point. A *.xaml path is parsed directly;
        // a *.zip path is treated as a plain ZIP containing MainWindow.xaml.
        static bool LoadWindow(const LKT::String& sourcePath,
                               Window& window,
                               LKT::String* errorMessage = nullptr,
                               bool quitOnClose = true);

        // Configurable disk source. This supports an encrypted ZIP, a custom XAML
        // entry name, or an explicit source kind when the filename has no extension.
        static bool LoadWindow(const LKT::String& sourcePath,
                               Window& window,
                               const XamlWindowLoadOptions& options,
                               LKT::String* errorMessage = nullptr);

        // Compact encrypted-ZIP form: LoadWindow(L"main.zip", window, L"password", &error).
        static bool LoadWindow(const LKT::String& sourcePath,
                               Window& window,
                               const LKT::String& zipPassword,
                               LKT::String* errorMessage = nullptr,
                               bool quitOnClose = true,
                               const LKT::String& xamlEntry = LKT::String(L"MainWindow.xaml"));

        // Resource-ID overloads mirror the path-based LoadWindow calls.
        static bool LoadWindow(int resourceId,
                               Window& window,
                               LKT::String* errorMessage = nullptr,
                               bool quitOnClose = true,
                               HMODULE module = nullptr,
                               const wchar_t* resourceType = RT_RCDATA);
        static bool LoadWindow(int resourceId,
                               Window& window,
                               const XamlWindowLoadOptions& options,
                               LKT::String* errorMessage = nullptr);

        static bool LoadWindowFromZip(const LKT::String& zipPath,
                                      Window& window,
                                      const LKT::String& password = LKT::String(),
                                      const LKT::String& xamlEntry = LKT::String(L"MainWindow.xaml"),
                                      LKT::String* errorMessage = nullptr,
                                      bool quitOnClose = true);

        // Auto-detects whether the RCDATA item contains raw XAML or a ZIP package.
        // The resource identifier may use any application macro name, for example
        // IDC_FILE_MAIN_WINDOW_XAML or IDC_MAIN_ZIP.
        static bool LoadWindowFromResource(int resourceId,
                                           Window& window,
                                           LKT::String* errorMessage = nullptr,
                                           bool quitOnClose = true,
                                           HMODULE module = nullptr,
                                           const wchar_t* resourceType = RT_RCDATA);

        static bool LoadWindowFromResource(int resourceId,
                                           Window& window,
                                           const XamlWindowLoadOptions& options,
                                           LKT::String* errorMessage = nullptr);

        static bool LoadWindowFromZipResource(int resourceId,
                                              Window& window,
                                              const LKT::String& password = LKT::String(),
                                              const LKT::String& xamlEntry = LKT::String(L"MainWindow.xaml"),
                                              LKT::String* errorMessage = nullptr,
                                              bool quitOnClose = true,
                                              HMODULE module = nullptr,
                                              const wchar_t* resourceType = RT_RCDATA);
    };
}
