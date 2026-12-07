// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (c) 2026 Prism Launcher Contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, version 3.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <https://www.gnu.org/licenses/>.
 */

#pragma once

#include <QColor>
#include <QImage>
#include <QPalette>

#include <cstdint>

#include "ITheme.h"

enum class MaterialMode {
    Dark,
    Light,
    Oled,
};

struct MaterialTokens {
    // Material 3 system color roles
    QColor primary;
    QColor onPrimary;
    QColor primaryContainer;
    QColor onPrimaryContainer;

    QColor secondary;
    QColor onSecondary;
    QColor secondaryContainer;
    QColor onSecondaryContainer;

    QColor tertiary;
    QColor onTertiary;
    QColor tertiaryContainer;
    QColor onTertiaryContainer;

    QColor error;
    QColor onError;
    QColor errorContainer;
    QColor onErrorContainer;

    QColor surface;
    QColor surfaceDim;
    QColor surfaceBright;
    QColor surfaceContainerLowest;
    QColor surfaceContainerLow;
    QColor surfaceContainer;
    QColor surfaceContainerHigh;
    QColor surfaceContainerHighest;

    QColor onSurface;
    QColor onSurfaceVariant;
    QColor outline;
    QColor outlineVariant;

    QColor scrim;
    QColor inverseSurface;
    QColor inverseOnSurface;

    // Derived Axel frosted glass tier colors
    QColor glassChrome;
    QColor glassCard;
    QColor glassCardHover;
    QColor glassElevated;
    QColor glassOverlay;
    QColor glassBorder;
    QColor glassSpecular;
    QColor viewportTint;

    bool isDark = true;
};

namespace MaterialPalette {

inline constexpr uint32_t kBrandDarkSeedArgb = 0xFF1BD96Au;
inline constexpr uint32_t kBrandLightSeedArgb = 0xFF00AF5Cu;
inline constexpr qreal kDefaultGlassOpacity = 0.72;
inline constexpr int kMaxExtractDimension = 128;

uint32_t defaultBrandSeedArgb(MaterialMode mode);

uint32_t extractSeedFromImage(const QImage& image, MaterialMode mode);

MaterialTokens generateTokens(uint32_t seedArgb,
                              MaterialMode mode,
                              qreal glassOpacity = kDefaultGlassOpacity,
                              bool reducedTransparency = false);

QPalette toQPalette(const MaterialTokens& tokens);

LogColors toLogColors(const MaterialTokens& tokens);

double contrastRatio(const QColor& a, const QColor& b);

}  // namespace MaterialPalette
