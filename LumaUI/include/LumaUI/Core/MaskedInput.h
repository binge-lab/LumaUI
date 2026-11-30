#pragma once

#include <LumaUI/Core/InputFormatValidator.h>

namespace LUI
{
    // Auto enables masks only for fixed-format presets or an explicit InputMask.
    enum class InputEditMode
    {
        Auto,
        ValidationOnly,
        Masked
    };
    enum class InputMaskProfile
    {
        Fixed,
        IPv4,
        IPv6
    };

    // Slot-based, non-visual editing model. Positions refer to the displayed mask,
    // including literals. Missing slots are stored as zero, never as the prompt glyph.
    // Mutating operations are atomic: failure leaves both value and caret unchanged.
    class MaskedInput final
    {
    public:
        static bool ResolveMask(TextInputFormat format,
                                const InputFormatOptions& options,
                                LKT::String& pattern,
                                InputMaskProfile& profile);
        bool Configure(const LKT::String& pattern,
                       InputMaskProfile profile,
                       InputCharacterCase characterCase = InputCharacterCase::Preserve);
        bool Assign(const LKT::String& text, wchar_t prompt = L'_');
        bool Replace(LKT::usize start,
                     LKT::usize length,
                     const LKT::String& text,
                     LKT::usize& caret,
                     wchar_t prompt = L'_',
                     bool typedCharacter = false);
        bool Erase(LKT::usize start, LKT::usize length);
        void Clear() noexcept;
        void SetCharacterCase(InputCharacterCase value) noexcept;

        bool IsConfigured() const noexcept
        {
            return !m_types.IsEmpty();
        }

        const LKT::String& Pattern() const noexcept
        {
            return m_pattern;
        }

        InputMaskProfile Profile() const noexcept
        {
            return m_profile;
        }

        LKT::usize Length() const noexcept
        {
            return m_types.Length();
        }

        LKT::usize SlotCount() const noexcept;
        LKT::usize FilledCount() const noexcept;
        bool IsComplete() const noexcept;
        bool IsSlot(LKT::usize index) const noexcept;
        bool IsFilled(LKT::usize index) const noexcept;
        LKT::usize NextSlot(LKT::usize from) const noexcept;
        LKT::usize PreviousSlot(LKT::usize before) const noexcept;
        LKT::usize FirstEmptySlot() const noexcept;
        LKT::usize NextGroup(LKT::usize from) const noexcept;
        LKT::usize PreviousGroup(LKT::usize from) const noexcept;
        // Display() remains a reversible slot snapshot for clipboard/undo. It never
        // contains example text. Example helpers below are strictly presentation-only.
        LKT::String Display(wchar_t prompt = L'_', bool password = false) const;
        bool BuildExample(const LKT::String& value, LKT::String& display) const;
        LKT::String DefaultExample(TextInputFormat format) const;
        LKT::String DisplayExample(const LKT::String& example, bool password = false) const;
        LKT::String Value() const;
        LKT::String RawValue() const;
        bool SameSlots(const MaskedInput& other) const noexcept;

    private:
        bool Write(LKT::usize start, const LKT::String& text, LKT::usize& caret, wchar_t prompt, bool typedCharacter);
        bool CheckGroup(LKT::usize position, bool requireComplete) const noexcept;
        LKT::usize GroupStart(LKT::usize position) const noexcept;
        LKT::usize GroupEnd(LKT::usize position) const noexcept;
        wchar_t MapCase(wchar_t value) const noexcept;
        bool Accepts(LKT::usize position, wchar_t value) const noexcept;
        LKT::String m_pattern;
        LKT::String m_types;
        LKT::String m_literals;
        LKT::String m_values;
        InputMaskProfile m_profile = InputMaskProfile::Fixed;
        InputCharacterCase m_case = InputCharacterCase::Preserve;
    };
}
