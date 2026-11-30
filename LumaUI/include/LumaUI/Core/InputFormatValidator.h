#pragma once

#include <LumaKit/Text/String.h>

namespace LUI
{
    // Format validation is independent of the editor and never performs network I/O.
    enum class TextInputFormat
    {
        None,
        IPv4,
        IPv6,
        IPAddress,
        IPv4CIDR,
        IPv6CIDR,
        CIDR,
        IPPort,
        Port,
        MAC,
        Email,
        Tel,
        E164,
        Guid,
        SerialNumber,
        Digits,
        Integer,
        UnsignedInteger,
        Decimal,
        Hex,
        OTP,
        Date,
        Time,
        DateTime,
        Domain,
        Hostname,
        Url,
        ColorHex,
        SemVer,
        Base64,
        Base64Url,
        Mask,
        Custom
    };

    enum class InputValidationState
    {
        Unchecked,
        Empty,
        Incomplete,
        Valid,
        Invalid
    };
    enum class InputValidationTrigger
    {
        LostFocus,
        TextChanged,
        Manual
    };
    enum class InputCharacterCase
    {
        Preserve,
        Upper,
        Lower
    };
    enum class InputValidationError
    {
        None,
        Required,
        TooShort,
        TooLong,
        LengthMismatch,
        FormatMismatch,
        InvalidCharacter,
        InvalidMask,
        CustomRule
    };

    struct InputFormatOptions
    {
        bool required = false;
        bool trim = true;
        bool allowIPv6ZoneId = true;
        int minLength = 0;
        int maxLength = 0;
        int exactLength = 0; // OTP uses 6 when this is zero.
        InputCharacterCase characterCase = InputCharacterCase::Preserve;
        // Required slots: 0=digit, A=ASCII letter, X=alphanumeric, H=hex,
        // *=printable non-space ASCII. Backslash escapes a literal.
        LKT::String mask;
    };

    struct InputValidationResult
    {
        InputValidationState state = InputValidationState::Unchecked;
        InputValidationError error = InputValidationError::None;
        LKT::String message;

        bool Accepted() const noexcept
        {
            return state == InputValidationState::Valid ||
                   (state == InputValidationState::Empty && error == InputValidationError::None);
        }
    };

    class InputFormatValidator final
    {
    public:
        // Incomplete means an editing value that does not yet satisfy the format;
        // it is not a promise that appending characters alone can fix the value.
        static InputValidationResult Validate(const LKT::String& text,
                                              TextInputFormat format,
                                              const InputFormatOptions& options = {},
                                              bool finalValidation = true);
        // Atomic character filtering only: does not demand a complete IP/date/etc.
        static bool AllowsInput(const LKT::String& text,
                                TextInputFormat format,
                                const InputFormatOptions& options = {});
        // Normalization is opt-in at the editor's commit boundary, not on every key.
        // A failed normalization never changes the output argument.
        static bool Normalize(const LKT::String& text,
                              TextInputFormat format,
                              const InputFormatOptions& options,
                              LKT::String& output);
        static const wchar_t* FormatName(TextInputFormat format) noexcept;
        static bool TryParseFormat(const LKT::String& name, TextInputFormat& format) noexcept;
        static const wchar_t* StateName(InputValidationState state) noexcept;
        // Expand a complete zone-free IPv6 address into eight four-digit groups.
        static bool ExpandIPv6(const LKT::String& text, LKT::String& output);
        static bool IsMaskValid(const LKT::String& mask) noexcept;
    };
}
