#pragma once

#include <LumaUI/Graphics/RenderContext.h>
#include <LumaKit/Core/Utility.h>
#include <wctype.h>

// Shared mnemonic parsing/drawing; no independent widget state.
namespace LUI
{
    namespace MenuText
    {
        inline wchar_t NormalizeAccessKey(wchar_t key) noexcept
        {
            return static_cast<wchar_t>(towupper(key));
        }

        inline wchar_t ParseMenuText(const LKT::String& source, LKT::String& display)
        {
            display.Clear();
            wchar_t access = 0;
            for (LKT::usize i = 0; i < source.Length(); ++i)
            {
                const wchar_t ch = source[i];
                if (ch == L'&')
                {
                    if (i + 1 < source.Length() && source[i + 1] == L'&')
                    {
                        display.Append(L'&');
                        ++i;
                    }
                    else if (i + 1 < source.Length() && access == 0)
                    {
                        access = NormalizeAccessKey(source[i + 1]);
                    }
                    continue;
                }
                display.Append(ch);
            }
            return access;
        }

        inline LKT::String RestoreMenuText(const LKT::String& display, wchar_t accessKey)
        {
            if (accessKey == 0)
                return display;
            LKT::String result;
            bool inserted = false;
            for (LKT::usize i = 0; i < display.Length(); ++i)
            {
                if (!inserted && NormalizeAccessKey(display[i]) == NormalizeAccessKey(accessKey))
                {
                    result.Append(L'&');
                    inserted = true;
                }
                if (display[i] == L'&')
                    result.Append(L'&');
                result.Append(display[i]);
            }
            return result;
        }

        inline void DrawAccessText(LUI::RenderContext& context,
                                   const LKT::String& text,
                                   wchar_t accessKey,
                                   const LUI::Rect& rect,
                                   float fontSize,
                                   const LUI::Color& color,
                                   DWRITE_TEXT_ALIGNMENT alignment)
        {
            context.DrawText(text, rect, fontSize, color, alignment, DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            if (accessKey == 0 || text.IsEmpty())
                return;
            LKT::usize index = static_cast<LKT::usize>(-1);
            for (LKT::usize i = 0; i < text.Length(); ++i)
            {
                if (NormalizeAccessKey(text[i]) == NormalizeAccessKey(accessKey))
                {
                    index = i;
                    break;
                }
            }
            if (index == static_cast<LKT::usize>(-1))
                return;
            const LKT::String prefix = text.SubString(0, index);
            const LKT::String letter = text.SubString(index, 1);
            const LUI::Size full = context.MeasureText(text, fontSize, rect.width, rect.height, false);
            const LUI::Size before = context.MeasureText(prefix, fontSize, rect.width, rect.height, false);
            const LUI::Size glyph = context.MeasureText(letter, fontSize, rect.width, rect.height, false);
            float x = rect.x;
            if (alignment == DWRITE_TEXT_ALIGNMENT_CENTER)
                x += (rect.width - full.width) * 0.5f;
            else if (alignment == DWRITE_TEXT_ALIGNMENT_TRAILING)
                x += rect.width - full.width;
            x += before.width;
            const float y = rect.y + rect.height * 0.5f + fontSize * 0.43f;
            context.DrawLine({x, y}, {x + LKT::Max(2.0f, glyph.width), y}, color, 1.0f);
        }
    }
}
