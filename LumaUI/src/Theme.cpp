#include <LumaUI/Core/Theme.h>
#include <LumaKit/Core/Utility.h>

namespace
{
    LUI::Color Mix(const LUI::Color& a, const LUI::Color& b, float t) noexcept
    {
        t = LKT::Clamp(t, 0.0f, 1.0f);
        return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
    }

    LUI::Color Selection(const LUI::Color& color, float alpha) noexcept
    {
        LUI::Color value = color;
        value.a = alpha;
        return value;
    }
}

namespace LUI
{
    ThemePalette CreateThemePalette(ThemeKind kind, const Color* accent) noexcept
    {
        ThemePalette p{};
        p.kind = kind;

        switch (kind)
        {
            case ThemeKind::Light:
                p.windowBack = Color::FromRgb(245, 247, 250);
                p.surface = Color::White();
                p.surfaceHover = Color::FromRgb(248, 250, 252);
                p.border = Color::FromRgb(203, 213, 225);
                p.text = Color::FromRgb(15, 23, 42);
                p.mutedText = Color::FromRgb(100, 116, 139);
                p.accent = accent ? *accent : Color::FromRgb(22, 119, 255);
                p.accentHover = Mix(p.accent, Color::White(), 0.18f);
                p.focus = p.accent;
                p.selection = Selection(p.accent, 0.28f);
                p.danger = Color::FromRgb(239, 68, 68);
                p.warning = Color::FromRgb(245, 158, 11);
                break;

            case ThemeKind::OceanBlue:
                // Color Hunt inspiration: #0F2854 #1C4D8D #4988C4 #BDE8F5
                p.windowBack = Color::FromRgb(15, 40, 84);
                p.surface = Color::FromRgb(28, 77, 141);
                p.surfaceHover = Mix(Color::FromRgb(28, 77, 141), Color::FromRgb(73, 136, 196), 0.58f);
                p.border = Color::FromRgb(73, 136, 196);
                p.text = Color::FromRgb(225, 246, 255);
                p.mutedText = Color::FromRgb(189, 232, 245);
                p.accent = accent ? *accent : Color::FromRgb(73, 136, 196);
                p.accentHover = Mix(p.accent, Color::FromRgb(189, 232, 245), 0.28f);
                p.focus = Color::FromRgb(189, 232, 245);
                p.selection = Selection(p.accent, 0.42f);
                p.danger = Color::FromRgb(255, 112, 112);
                p.warning = Color::FromRgb(255, 196, 80);
                break;

            case ThemeKind::NeonViolet:
                // Color Hunt inspiration: #450693 #8C00FF #FF3F7F #FFC400
                p.windowBack = Color::FromRgb(69, 6, 147);
                p.surface = Mix(Color::FromRgb(69, 6, 147), Color::FromRgb(140, 0, 255), 0.30f);
                p.surfaceHover = Mix(Color::FromRgb(69, 6, 147), Color::FromRgb(140, 0, 255), 0.62f);
                p.border = Color::FromRgb(140, 0, 255);
                p.text = Color::FromRgb(255, 249, 236);
                p.mutedText = Color::FromRgb(225, 204, 255);
                p.accent = accent ? *accent : Color::FromRgb(255, 63, 127);
                p.accentHover = Mix(p.accent, Color::FromRgb(255, 196, 0), 0.16f);
                p.focus = Color::FromRgb(255, 196, 0);
                p.selection = Selection(p.accent, 0.36f);
                p.danger = Color::FromRgb(255, 63, 127);
                p.warning = Color::FromRgb(255, 196, 0);
                break;

            case ThemeKind::CrimsonEmber:
                // Color Hunt inspiration: #280905 #740A03 #C3110C #E6501B
                p.windowBack = Color::FromRgb(40, 9, 5);
                p.surface = Mix(Color::FromRgb(40, 9, 5), Color::FromRgb(116, 10, 3), 0.58f);
                p.surfaceHover = Color::FromRgb(116, 10, 3);
                p.border = Mix(Color::FromRgb(116, 10, 3), Color::FromRgb(195, 17, 12), 0.42f);
                p.text = Color::FromRgb(255, 241, 236);
                p.mutedText = Color::FromRgb(231, 176, 164);
                p.accent = accent ? *accent : Color::FromRgb(195, 17, 12);
                p.accentHover = Color::FromRgb(230, 80, 27);
                p.focus = Color::FromRgb(230, 80, 27);
                p.selection = Selection(p.accent, 0.42f);
                p.danger = Color::FromRgb(230, 80, 27);
                p.warning = Color::FromRgb(245, 158, 11);
                break;

            case ThemeKind::MintTeal:
                // Color Hunt inspiration: #016B61 #70B2B2 #9ECFD4 #E5E9C5
                p.windowBack = Color::FromRgb(229, 233, 197);
                p.surface = Mix(Color::FromRgb(229, 233, 197), Color::White(), 0.62f);
                p.surfaceHover = Mix(Color::FromRgb(158, 207, 212), Color::FromRgb(229, 233, 197), 0.46f);
                p.border = Color::FromRgb(112, 178, 178);
                p.text = Color::FromRgb(1, 83, 76);
                p.mutedText = Color::FromRgb(63, 119, 113);
                p.accent = accent ? *accent : Color::FromRgb(1, 107, 97);
                p.accentHover = Color::FromRgb(112, 178, 178);
                p.focus = Color::FromRgb(1, 107, 97);
                p.selection = Selection(Color::FromRgb(158, 207, 212), 0.62f);
                p.danger = Color::FromRgb(190, 62, 52);
                p.warning = Color::FromRgb(183, 121, 31);
                break;

            case ThemeKind::SunsetSurf:
                // Inspired by the supplied warm coast wallpaper: cobalt sky + coral/orange bands.
                p.windowBack = Color::FromRgb(9, 66, 120);
                p.surface = Color::FromRgb(24, 98, 163);
                p.surfaceHover = Mix(Color::FromRgb(24, 98, 163), Color::FromRgb(103, 177, 227), 0.48f);
                p.border = Color::FromRgb(103, 177, 227);
                p.text = Color::FromRgb(246, 250, 255);
                p.mutedText = Color::FromRgb(206, 228, 246);
                p.accent = accent ? *accent : Color::FromRgb(255, 96, 88);
                p.accentHover = Color::FromRgb(255, 132, 92);
                p.focus = Color::FromRgb(255, 202, 102);
                p.selection = Selection(p.accent, 0.40f);
                p.danger = Color::FromRgb(255, 72, 110);
                p.warning = Color::FromRgb(255, 202, 102);
                break;

            case ThemeKind::OrchidHaze:
                // Inspired by the supplied soft violet canyon wallpaper.
                p.windowBack = Color::FromRgb(240, 242, 248);
                p.surface = Color::FromRgb(252, 245, 252);
                p.surfaceHover = Mix(Color::FromRgb(242, 214, 244), Color::FromRgb(252, 245, 252), 0.48f);
                p.border = Color::FromRgb(214, 157, 224);
                p.text = Color::FromRgb(71, 40, 96);
                p.mutedText = Color::FromRgb(127, 93, 153);
                p.accent = accent ? *accent : Color::FromRgb(186, 62, 230);
                p.accentHover = Color::FromRgb(221, 105, 222);
                p.focus = Color::FromRgb(112, 46, 217);
                p.selection = Selection(p.accent, 0.28f);
                p.danger = Color::FromRgb(217, 90, 143);
                p.warning = Color::FromRgb(255, 178, 90);
                break;

            case ThemeKind::SolarBloom:
                // Inspired by the supplied blue + gold/orange folded abstract wallpaper.
                p.windowBack = Color::FromRgb(220, 240, 251);
                p.surface = Color::FromRgb(255, 244, 186);
                p.surfaceHover = Mix(Color::FromRgb(255, 232, 158), Color::FromRgb(255, 244, 186), 0.42f);
                p.border = Color::FromRgb(244, 181, 74);
                p.text = Color::FromRgb(116, 50, 14);
                p.mutedText = Color::FromRgb(156, 87, 34);
                p.accent = accent ? *accent : Color::FromRgb(245, 136, 34);
                p.accentHover = Color::FromRgb(255, 168, 61);
                p.focus = Color::FromRgb(65, 162, 241);
                p.selection = Selection(p.accent, 0.26f);
                p.danger = Color::FromRgb(230, 95, 48);
                p.warning = Color::FromRgb(255, 209, 97);
                break;

            case ThemeKind::PearlSilk:
                // Inspired by the supplied pearl/beige neutral folded wallpaper.
                p.windowBack = Color::FromRgb(196, 187, 178);
                p.surface = Color::FromRgb(242, 236, 229);
                p.surfaceHover = Mix(Color::FromRgb(219, 211, 202), Color::FromRgb(242, 236, 229), 0.52f);
                p.border = Color::FromRgb(181, 172, 163);
                p.text = Color::FromRgb(86, 77, 72);
                p.mutedText = Color::FromRgb(120, 113, 108);
                p.accent = accent ? *accent : Color::FromRgb(126, 142, 167);
                p.accentHover = Color::FromRgb(153, 168, 191);
                p.focus = Color::FromRgb(205, 180, 126);
                p.selection = Selection(p.accent, 0.24f);
                p.danger = Color::FromRgb(185, 96, 88);
                p.warning = Color::FromRgb(189, 151, 88);
                break;

            case ThemeKind::Dark:
            default:
                p.windowBack = Color::FromRgb(8, 13, 25);
                p.surface = Color::FromRgb(15, 23, 42);
                p.surfaceHover = Color::FromRgb(30, 41, 59);
                p.border = Color::FromRgb(71, 85, 105);
                p.text = Color::FromRgb(226, 232, 240);
                p.mutedText = Color::FromRgb(148, 163, 184);
                p.accent = accent ? *accent : Color::FromRgb(124, 58, 237);
                p.accentHover = Mix(p.accent, Color::White(), 0.18f);
                p.focus = Color::FromRgb(34, 211, 238);
                p.selection = Selection(p.accent, 0.46f);
                p.danger = Color::FromRgb(248, 113, 113);
                p.warning = Color::FromRgb(251, 191, 36);
                break;
        }
        return p;
    }

    Color ThemeColor(const ThemePalette& p, ThemeColorRole role) noexcept
    {
        switch (role)
        {
            case ThemeColorRole::WindowBack:
                return p.windowBack;
            case ThemeColorRole::Surface:
                return p.surface;
            case ThemeColorRole::SurfaceHover:
                return p.surfaceHover;
            case ThemeColorRole::Border:
                return p.border;
            case ThemeColorRole::Text:
                return p.text;
            case ThemeColorRole::MutedText:
                return p.mutedText;
            case ThemeColorRole::Accent:
                return p.accent;
            case ThemeColorRole::AccentHover:
                return p.accentHover;
            case ThemeColorRole::Focus:
                return p.focus;
            case ThemeColorRole::Selection:
                return p.selection;
            case ThemeColorRole::Danger:
                return p.danger;
            case ThemeColorRole::Warning:
                return p.warning;
            default:
                return p.text;
        }
    }
}
