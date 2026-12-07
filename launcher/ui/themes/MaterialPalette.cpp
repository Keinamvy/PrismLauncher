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

#include "MaterialPalette.h"

#include <cpp/cam/hct.h>
#include <cpp/dynamiccolor/material_dynamic_colors.h>
#include <cpp/quantize/celebi.h>
#include <cpp/scheme/scheme_tonal_spot.h>
#include <cpp/score/score.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace MaterialPalette {

namespace {

namespace mcu = material_color_utilities;

QColor colorFromArgb(mcu::Argb argb)
{
    return QColor::fromRgba(static_cast<QRgb>(argb));
}

QColor withAlpha(QColor color, qreal alpha)
{
    color.setAlphaF(static_cast<float>(std::clamp(alpha, 0.0, 1.0)));
    return color;
}

QColor mixColor(const QColor& from, const QColor& to, qreal bias)
{
    const qreal t = std::clamp(bias, 0.0, 1.0);
    const qreal inv = 1.0 - t;
    return QColor::fromRgbF(static_cast<float>(from.redF() * inv + to.redF() * t),
                            static_cast<float>(from.greenF() * inv + to.greenF() * t),
                            static_cast<float>(from.blueF() * inv + to.blueF() * t),
                            static_cast<float>(from.alphaF() * inv + to.alphaF() * t));
}

double linearizeSrgbChannel(double channel)
{
    if (channel <= 0.04045) {
        return channel / 12.92;
    }
    return std::pow((channel + 0.055) / 1.055, 2.4);
}

double relativeLuminance(const QColor& color)
{
    const double r = linearizeSrgbChannel(static_cast<double>(color.redF()));
    const double g = linearizeSrgbChannel(static_cast<double>(color.greenF()));
    const double b = linearizeSrgbChannel(static_cast<double>(color.blueF()));
    return 0.2126 * r + 0.7152 * g + 0.0722 * b;
}

}  // namespace

uint32_t defaultBrandSeedArgb(MaterialMode mode)
{
    return mode == MaterialMode::Light ? kBrandLightSeedArgb : kBrandDarkSeedArgb;
}

uint32_t extractSeedFromImage(const QImage& image, MaterialMode mode)
{
    const uint32_t fallback = defaultBrandSeedArgb(mode);
    if (image.isNull() || image.width() <= 0 || image.height() <= 0) {
        return fallback;
    }

    QImage sampled = image;
    if (sampled.width() > kMaxExtractDimension || sampled.height() > kMaxExtractDimension) {
        sampled = sampled.scaled(kMaxExtractDimension, kMaxExtractDimension, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }

    if (sampled.format() != QImage::Format_ARGB32) {
        sampled = sampled.convertToFormat(QImage::Format_ARGB32);
    }

    if (sampled.isNull() || sampled.width() <= 0 || sampled.height() <= 0) {
        return fallback;
    }

    std::vector<mcu::Argb> pixels;
    pixels.reserve(static_cast<std::size_t>(sampled.width()) * static_cast<std::size_t>(sampled.height()));

    for (int y = 0; y < sampled.height(); ++y) {
        const auto* scanline = reinterpret_cast<const QRgb*>(sampled.constScanLine(y));
        for (int x = 0; x < sampled.width(); ++x) {
            const QRgb px = scanline[x];
            if (qAlpha(px) < 128) {
                continue;
            }
            pixels.push_back(0xFF000000u | (static_cast<mcu::Argb>(px) & 0x00FFFFFFu));
        }
    }

    if (pixels.empty()) {
        return fallback;
    }

    const mcu::QuantizerResult quantized = mcu::QuantizeCelebi(pixels, 128);
    if (quantized.color_to_count.empty()) {
        return fallback;
    }

    mcu::ScoreOptions options;
    options.desired = 1;
    options.fallback_color_argb = static_cast<int>(fallback);
    options.filter = true;

    const std::vector<mcu::Argb> ranked = mcu::RankedSuggestions(quantized.color_to_count, options);
    if (ranked.empty()) {
        return fallback;
    }

    return 0xFF000000u | (static_cast<uint32_t>(ranked.front()) & 0x00FFFFFFu);
}

MaterialTokens generateTokens(uint32_t seedArgb, MaterialMode mode, qreal glassOpacity, bool reducedTransparency)
{
    const uint32_t resolvedSeed =
        (seedArgb == 0) ? defaultBrandSeedArgb(mode) : (0xFF000000u | (seedArgb & 0x00FFFFFFu));
    const bool isDark = (mode != MaterialMode::Light);

    const mcu::Hct sourceHct(resolvedSeed);
    const mcu::SchemeTonalSpot scheme(sourceHct, isDark, 0.0);

    MaterialTokens tokens;
    tokens.isDark = isDark;

    tokens.primary = colorFromArgb(mcu::MaterialDynamicColors::Primary().GetArgb(scheme));
    tokens.onPrimary = colorFromArgb(mcu::MaterialDynamicColors::OnPrimary().GetArgb(scheme));
    tokens.primaryContainer = colorFromArgb(mcu::MaterialDynamicColors::PrimaryContainer().GetArgb(scheme));
    tokens.onPrimaryContainer = colorFromArgb(mcu::MaterialDynamicColors::OnPrimaryContainer().GetArgb(scheme));

    tokens.secondary = colorFromArgb(mcu::MaterialDynamicColors::Secondary().GetArgb(scheme));
    tokens.onSecondary = colorFromArgb(mcu::MaterialDynamicColors::OnSecondary().GetArgb(scheme));
    tokens.secondaryContainer = colorFromArgb(mcu::MaterialDynamicColors::SecondaryContainer().GetArgb(scheme));
    tokens.onSecondaryContainer = colorFromArgb(mcu::MaterialDynamicColors::OnSecondaryContainer().GetArgb(scheme));

    tokens.tertiary = colorFromArgb(mcu::MaterialDynamicColors::Tertiary().GetArgb(scheme));
    tokens.onTertiary = colorFromArgb(mcu::MaterialDynamicColors::OnTertiary().GetArgb(scheme));
    tokens.tertiaryContainer = colorFromArgb(mcu::MaterialDynamicColors::TertiaryContainer().GetArgb(scheme));
    tokens.onTertiaryContainer = colorFromArgb(mcu::MaterialDynamicColors::OnTertiaryContainer().GetArgb(scheme));

    tokens.error = colorFromArgb(mcu::MaterialDynamicColors::Error().GetArgb(scheme));
    tokens.onError = colorFromArgb(mcu::MaterialDynamicColors::OnError().GetArgb(scheme));
    tokens.errorContainer = colorFromArgb(mcu::MaterialDynamicColors::ErrorContainer().GetArgb(scheme));
    tokens.onErrorContainer = colorFromArgb(mcu::MaterialDynamicColors::OnErrorContainer().GetArgb(scheme));

    tokens.surface = colorFromArgb(mcu::MaterialDynamicColors::Surface().GetArgb(scheme));
    tokens.surfaceDim = colorFromArgb(mcu::MaterialDynamicColors::SurfaceDim().GetArgb(scheme));
    tokens.surfaceBright = colorFromArgb(mcu::MaterialDynamicColors::SurfaceBright().GetArgb(scheme));
    tokens.surfaceContainerLowest = colorFromArgb(mcu::MaterialDynamicColors::SurfaceContainerLowest().GetArgb(scheme));
    tokens.surfaceContainerLow = colorFromArgb(mcu::MaterialDynamicColors::SurfaceContainerLow().GetArgb(scheme));
    tokens.surfaceContainer = colorFromArgb(mcu::MaterialDynamicColors::SurfaceContainer().GetArgb(scheme));
    tokens.surfaceContainerHigh = colorFromArgb(mcu::MaterialDynamicColors::SurfaceContainerHigh().GetArgb(scheme));
    tokens.surfaceContainerHighest = colorFromArgb(mcu::MaterialDynamicColors::SurfaceContainerHighest().GetArgb(scheme));

    tokens.onSurface = colorFromArgb(mcu::MaterialDynamicColors::OnSurface().GetArgb(scheme));
    tokens.onSurfaceVariant = colorFromArgb(mcu::MaterialDynamicColors::OnSurfaceVariant().GetArgb(scheme));
    tokens.outline = colorFromArgb(mcu::MaterialDynamicColors::Outline().GetArgb(scheme));
    tokens.outlineVariant = colorFromArgb(mcu::MaterialDynamicColors::OutlineVariant().GetArgb(scheme));

    tokens.scrim = colorFromArgb(mcu::MaterialDynamicColors::Scrim().GetArgb(scheme));
    tokens.inverseSurface = colorFromArgb(mcu::MaterialDynamicColors::InverseSurface().GetArgb(scheme));
    tokens.inverseOnSurface = colorFromArgb(mcu::MaterialDynamicColors::InverseOnSurface().GetArgb(scheme));

    if (mode == MaterialMode::Oled) {
        tokens.surfaceContainerLowest = QColor(0x00, 0x00, 0x00);
        tokens.surface = QColor(0x09, 0x09, 0x0B);
        tokens.surfaceDim = QColor(0x09, 0x09, 0x0B);
        tokens.surfaceContainerLow = QColor(0x09, 0x09, 0x0B);
        tokens.surfaceContainer = QColor(0x11, 0x11, 0x14);
        tokens.surfaceContainerHigh = QColor(0x18, 0x18, 0x1C);
        tokens.surfaceContainerHighest = QColor(0x22, 0x22, 0x28);
        tokens.surfaceBright = QColor(0x26, 0x26, 0x2D);
    }

    const qreal opacity = std::clamp(glassOpacity, 0.0, 1.0);
    if (reducedTransparency) {
        tokens.glassChrome = withAlpha(tokens.surfaceContainerLow, 1.0);
        tokens.glassCard = withAlpha(tokens.surfaceContainer, 1.0);
        tokens.glassCardHover = withAlpha(tokens.surfaceContainerHigh, 1.0);
        tokens.glassElevated = withAlpha(tokens.surfaceContainerHigh, 1.0);
        tokens.glassOverlay = withAlpha(tokens.surfaceContainerHigh, 1.0);
        tokens.viewportTint = withAlpha(tokens.surfaceContainerLow, 1.0);
        tokens.glassBorder = tokens.outlineVariant;
        tokens.glassSpecular = QColor(0, 0, 0, 0);
    } else {
        const qreal cardHoverOpacity = std::clamp(opacity + 0.08, 0.54, 0.96);
        const qreal elevatedOpacity = std::clamp(opacity + 0.14, 0.78, 0.96);
        const qreal overlayOpacity = std::clamp(opacity - 0.12, 0.52, 0.88);

        tokens.glassChrome = withAlpha(tokens.surfaceContainerLow, opacity);
        tokens.glassCard = withAlpha(tokens.surfaceContainer, opacity);
        tokens.glassCardHover = withAlpha(tokens.surfaceContainerHigh, cardHoverOpacity);
        tokens.glassElevated = withAlpha(tokens.surfaceContainerHigh, elevatedOpacity);
        tokens.glassOverlay = withAlpha(tokens.surfaceContainer, overlayOpacity);
        tokens.viewportTint = withAlpha(tokens.surfaceContainerLow, 0.28);

        if (mode == MaterialMode::Light) {
            tokens.glassBorder = withAlpha(QColor(24, 29, 24), 0.10);
            tokens.glassSpecular = withAlpha(QColor(255, 255, 255), 0.65);
        } else if (mode == MaterialMode::Oled) {
            tokens.glassBorder = withAlpha(QColor(255, 255, 255), 0.08);
            tokens.glassSpecular = withAlpha(QColor(255, 255, 255), 0.09);
        } else {
            tokens.glassBorder = withAlpha(QColor(255, 255, 255), 0.10);
            tokens.glassSpecular = withAlpha(QColor(255, 255, 255), 0.12);
        }
    }

    return tokens;
}

QPalette toQPalette(const MaterialTokens& tokens)
{
    QPalette palette;

    palette.setColor(QPalette::Window, tokens.surface);
    palette.setColor(QPalette::WindowText, tokens.onSurface);
    palette.setColor(QPalette::Base, tokens.surfaceContainerLow);
    palette.setColor(QPalette::AlternateBase, tokens.surfaceContainer);
    palette.setColor(QPalette::ToolTipBase, tokens.inverseSurface);
    palette.setColor(QPalette::ToolTipText, tokens.inverseOnSurface);
    palette.setColor(QPalette::Text, tokens.onSurface);
    palette.setColor(QPalette::Button, tokens.surfaceContainerHigh);
    palette.setColor(QPalette::ButtonText, tokens.onSurface);
    palette.setColor(QPalette::BrightText, tokens.onPrimary);
    palette.setColor(QPalette::Link, tokens.primary);
    palette.setColor(QPalette::LinkVisited, tokens.tertiary);
    palette.setColor(QPalette::Highlight, tokens.primaryContainer);
    palette.setColor(QPalette::HighlightedText, tokens.onPrimaryContainer);
    palette.setColor(QPalette::PlaceholderText, tokens.onSurfaceVariant);
    palette.setColor(QPalette::Light, tokens.surfaceBright);
    palette.setColor(QPalette::Midlight, tokens.surfaceContainerHighest);
    palette.setColor(QPalette::Mid, tokens.outlineVariant);
    palette.setColor(QPalette::Dark, tokens.surfaceContainerLowest);
    palette.setColor(QPalette::Shadow, tokens.scrim);
#if QT_VERSION >= QT_VERSION_CHECK(6, 6, 0)
    palette.setColor(QPalette::Accent, tokens.primary);
#endif

    // Disabled state: fade roles toward the base surface for clear visual hierarchy.
    constexpr std::array<QPalette::ColorRole, 15> kFadeRoles = {
        QPalette::Window,      QPalette::WindowText,     QPalette::Base,           QPalette::AlternateBase,
        QPalette::ToolTipBase, QPalette::ToolTipText,    QPalette::Text,           QPalette::Button,
        QPalette::ButtonText,  QPalette::BrightText,     QPalette::Link,           QPalette::LinkVisited,
        QPalette::Highlight,   QPalette::HighlightedText, QPalette::PlaceholderText,
    };

    for (const QPalette::ColorRole role : kFadeRoles) {
        const QColor activeColor = palette.color(QPalette::Active, role);
        palette.setColor(QPalette::Disabled, role, mixColor(activeColor, tokens.surface, 0.5));
    }

    // Inactive window state: soften active selection accents while preserving text legibility.
    palette.setColor(QPalette::Inactive, QPalette::Highlight,
                     mixColor(tokens.primaryContainer, tokens.surfaceContainerHigh, 0.35));
    palette.setColor(QPalette::Inactive, QPalette::HighlightedText,
                     mixColor(tokens.onPrimaryContainer, tokens.onSurfaceVariant, 0.25));

    return palette;
}

LogColors toLogColors(const MaterialTokens& tokens)
{
    LogColors colors;

    const QColor warningColor = tokens.isDark ? QColor(0xFF, 0xCA, 0x62) : QColor(0x9A, 0x56, 0x00);

    colors.foreground[MessageLevel::Unknown] = tokens.onSurfaceVariant;
    colors.foreground[MessageLevel::StdOut] = tokens.onSurface;
    colors.foreground[MessageLevel::StdErr] = tokens.error;
    colors.foreground[MessageLevel::Launcher] = tokens.tertiary;
    colors.foreground[MessageLevel::Trace] = tokens.onSurfaceVariant;
    colors.foreground[MessageLevel::Debug] = tokens.primary;
    colors.foreground[MessageLevel::Info] = tokens.onSurface;
    colors.foreground[MessageLevel::Message] = tokens.onSurface;
    colors.foreground[MessageLevel::Warning] = warningColor;
    colors.foreground[MessageLevel::Error] = tokens.error;
    colors.foreground[MessageLevel::Fatal] = tokens.onErrorContainer;

    colors.background[MessageLevel::Fatal] = tokens.errorContainer;

    return colors;
}

double contrastRatio(const QColor& a, const QColor& b)
{
    const double lumA = relativeLuminance(a);
    const double lumB = relativeLuminance(b);
    const double lighter = std::max(lumA, lumB);
    const double darker = std::min(lumA, lumB);
    return (lighter + 0.05) / (darker + 0.05);
}

}  // namespace MaterialPalette
