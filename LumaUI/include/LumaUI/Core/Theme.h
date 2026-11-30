#pragma once

#include <LumaUI/Graphics/Color.h>

namespace LUI
{
    enum class ThemeKind
    {
        Dark,
        Light,
        OceanBlue,
        NeonViolet,
        CrimsonEmber,
        MintTeal,
        SunsetSurf,
        OrchidHaze,
        SolarBloom,
        PearlSilk
    };

    enum class ThemeColorRole
    {
        WindowBack,
        WindowBackground = WindowBack, // legacy alias
        Surface,
        SurfaceHover,
        Border,
        Text,
        MutedText,
        Accent,
        AccentHover,
        Focus,
        Selection,
        Danger,
        Warning
    };

    struct ThemePalette
    {
        ThemeKind kind = ThemeKind::Dark;
        Color windowBack{};
        Color surface{};
        Color surfaceHover{};
        Color border{};
        Color text{};
        Color mutedText{};
        Color accent{};
        Color accentHover{};
        Color focus{};
        Color selection{};
        Color danger{};
        Color warning{};
    };

    ThemePalette CreateThemePalette(ThemeKind kind, const Color* accent = nullptr) noexcept;
    Color ThemeColor(const ThemePalette& palette, ThemeColorRole role) noexcept;
}
