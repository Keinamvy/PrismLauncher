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

#include <QColor>
#include <QImage>
#include <QSignalSpy>
#include <QSize>
#include <QString>
#include <QTemporaryDir>
#include <QTest>

#include <algorithm>
#include <array>
#include <cstdint>

#include "ui/themes/AxelStyleSheet.h"
#include "ui/themes/MaterialPalette.h"
#include "ui/themes/WallpaperBackdrop.h"

namespace {

double perceivedLuminance(const QColor& c)
{
    return 0.2126 * c.redF() + 0.7152 * c.greenF() + 0.0722 * c.blueF();
}

QImage makeSolidImage(int width, int height, const QColor& color)
{
    QImage img(width, height, QImage::Format_ARGB32);
    img.fill(color);
    return img;
}

QImage makeGradientImage(int width, int height)
{
    QImage img(width, height, QImage::Format_ARGB32);
    for (int y = 0; y < height; ++y) {
        auto* row = reinterpret_cast<QRgb*>(img.scanLine(y));
        const int g = (y * 200) / std::max(1, height - 1) + 30;
        for (int x = 0; x < width; ++x) {
            const int r = (x * 180) / std::max(1, width - 1) + 40;
            const int b = 220 - (x * 120) / std::max(1, width - 1);
            row[x] = qRgba(r, g, b, 255);
        }
    }
    return img;
}

}  // namespace

class MaterialPaletteTest : public QObject {
    Q_OBJECT

   private slots:
    void test_generateTokensSurfaceHierarchy()
    {
        constexpr std::array<MaterialMode, 3> modes = {
            MaterialMode::Dark,
            MaterialMode::Light,
            MaterialMode::Oled,
        };

        for (const MaterialMode mode : modes) {
            const uint32_t seed = MaterialPalette::defaultBrandSeedArgb(mode);
            const MaterialTokens tokens = MaterialPalette::generateTokens(seed, mode);

            QCOMPARE(tokens.isDark, mode != MaterialMode::Light);

            const std::array<QColor, 5> surfaces = {
                tokens.surfaceContainerLowest,
                tokens.surfaceContainerLow,
                tokens.surfaceContainer,
                tokens.surfaceContainerHigh,
                tokens.surfaceContainerHighest,
            };

            for (const QColor& c : surfaces) {
                QVERIFY(c.isValid());
            }

            // All 5 surface container levels must be distinct.
            for (std::size_t i = 0; i < surfaces.size(); ++i) {
                for (std::size_t j = i + 1; j < surfaces.size(); ++j) {
                    QVERIFY2(surfaces[i] != surfaces[j], "Surface container hierarchy levels must be distinct");
                }
            }

            // Monotonic luminance progression: ascending in Dark/Oled, descending in Light.
            for (std::size_t i = 0; i + 1 < surfaces.size(); ++i) {
                const double lumA = perceivedLuminance(surfaces[i]);
                const double lumB = perceivedLuminance(surfaces[i + 1]);
                if (tokens.isDark) {
                    QVERIFY(lumA < lumB);
                } else {
                    QVERIFY(lumA > lumB);
                }
            }
        }
    }

    void test_generateTokensOledOverrides()
    {
        const MaterialTokens oled =
            MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Oled), MaterialMode::Oled);

        QVERIFY(oled.isDark);
        QCOMPARE(oled.surfaceContainerLowest, QColor(0x00, 0x00, 0x00));
        QCOMPARE(oled.surface, QColor(0x09, 0x09, 0x0B));
        QCOMPARE(oled.surfaceDim, QColor(0x09, 0x09, 0x0B));
        QCOMPARE(oled.surfaceContainerLow, QColor(0x09, 0x09, 0x0B));
        QCOMPARE(oled.surfaceContainer, QColor(0x11, 0x11, 0x14));
        QCOMPARE(oled.surfaceContainerHigh, QColor(0x18, 0x18, 0x1C));
        QCOMPARE(oled.surfaceContainerHighest, QColor(0x22, 0x22, 0x28));
        QCOMPARE(oled.surfaceBright, QColor(0x26, 0x26, 0x2D));
    }

    void test_wcagContrastRatios()
    {
        // Basic WCAG contrast sanity checks
        QVERIFY(MaterialPalette::contrastRatio(QColor(Qt::black), QColor(Qt::white)) > 20.9);
        QCOMPARE(MaterialPalette::contrastRatio(QColor(0x44, 0x88, 0xCC), QColor(0x44, 0x88, 0xCC)), 1.0);
        QCOMPARE(MaterialPalette::contrastRatio(QColor(0x12, 0x34, 0x56), QColor(0xDE, 0xF0, 0xFA)),
                 MaterialPalette::contrastRatio(QColor(0xDE, 0xF0, 0xFA), QColor(0x12, 0x34, 0x56)));

        constexpr std::array<MaterialMode, 3> modes = {
            MaterialMode::Dark,
            MaterialMode::Light,
            MaterialMode::Oled,
        };
        constexpr std::array<uint32_t, 2> seeds = {
            0u,  // default brand seed fallback
            0xFF3A7BD5u,
        };

        for (const MaterialMode mode : modes) {
            for (const uint32_t seed : seeds) {
                const MaterialTokens tokens = MaterialPalette::generateTokens(seed, mode);

                QVERIFY2(MaterialPalette::contrastRatio(tokens.primary, tokens.onPrimary) >= 4.5,
                         "primary/onPrimary contrast must be >= 4.5");
                QVERIFY2(MaterialPalette::contrastRatio(tokens.surface, tokens.onSurface) >= 4.5,
                         "surface/onSurface contrast must be >= 4.5");
                QVERIFY2(MaterialPalette::contrastRatio(tokens.primaryContainer, tokens.onPrimaryContainer) >= 4.5,
                         "primaryContainer/onPrimaryContainer contrast must be >= 4.5");
                QVERIFY2(MaterialPalette::contrastRatio(tokens.error, tokens.onError) >= 4.5,
                         "error/onError contrast must be >= 4.5");
            }
        }
    }

    void test_glassOpacityClampingAndReducedTransparency()
    {
        const uint32_t seed = MaterialPalette::defaultBrandSeedArgb(MaterialMode::Dark);

        // Extreme low opacity clamping
        const MaterialTokens low = MaterialPalette::generateTokens(seed, MaterialMode::Dark, -0.5, false);
        QCOMPARE(low.glassChrome.alpha(), 0);
        QCOMPARE(low.glassCard.alpha(), 0);
        QVERIFY(low.glassCardHover.alpha() >= 137 && low.glassCardHover.alpha() <= 139);  // clamped >= 0.54
        QVERIFY(low.glassElevated.alpha() >= 198 && low.glassElevated.alpha() <= 200);    // clamped >= 0.78
        QVERIFY(low.glassOverlay.alpha() >= 132 && low.glassOverlay.alpha() <= 134);      // clamped >= 0.52

        // Extreme high opacity clamping
        const MaterialTokens high = MaterialPalette::generateTokens(seed, MaterialMode::Dark, 1.5, false);
        QCOMPARE(high.glassChrome.alpha(), 255);
        QCOMPARE(high.glassCard.alpha(), 255);
        QVERIFY(high.glassCardHover.alpha() >= 244 && high.glassCardHover.alpha() <= 246);  // clamped <= 0.96
        QVERIFY(high.glassElevated.alpha() >= 244 && high.glassElevated.alpha() <= 246);    // clamped <= 0.96
        QVERIFY(high.glassOverlay.alpha() >= 223 && high.glassOverlay.alpha() <= 225);      // clamped <= 0.88

        // Default translucent opacity
        const MaterialTokens normal =
            MaterialPalette::generateTokens(seed, MaterialMode::Dark, MaterialPalette::kDefaultGlassOpacity, false);
        QVERIFY(normal.glassChrome.alpha() > 0 && normal.glassChrome.alpha() < 255);
        QVERIFY(normal.glassCard.alpha() > 0 && normal.glassCard.alpha() < 255);
        QVERIFY(normal.glassCardHover.alpha() > normal.glassCard.alpha());
        QVERIFY(normal.glassElevated.alpha() > normal.glassCard.alpha());
        QVERIFY(normal.glassOverlay.alpha() < normal.glassCard.alpha());
        QVERIFY(normal.viewportTint.alpha() > 0 && normal.viewportTint.alpha() < 255);

        // Reduced transparency must force opaque alpha (255) on all glass surface tiers across all modes
        constexpr std::array<MaterialMode, 3> modes = {
            MaterialMode::Dark,
            MaterialMode::Light,
            MaterialMode::Oled,
        };
        for (const MaterialMode mode : modes) {
            const MaterialTokens opaque = MaterialPalette::generateTokens(seed, mode, 0.50, true);
            QCOMPARE(opaque.glassChrome.alpha(), 255);
            QCOMPARE(opaque.glassCard.alpha(), 255);
            QCOMPARE(opaque.glassCardHover.alpha(), 255);
            QCOMPARE(opaque.glassElevated.alpha(), 255);
            QCOMPARE(opaque.glassOverlay.alpha(), 255);
            QCOMPARE(opaque.viewportTint.alpha(), 255);
            QCOMPARE(opaque.glassSpecular.alpha(), 0);
            QCOMPARE(opaque.glassBorder, opaque.outlineVariant);
        }
    }

    void test_extractSeedFromImage()
    {
        // Null / empty image falls back to defaultBrandSeedArgb(mode)
        const QImage nullImage;
        QCOMPARE(MaterialPalette::extractSeedFromImage(nullImage, MaterialMode::Dark),
                 MaterialPalette::defaultBrandSeedArgb(MaterialMode::Dark));
        QCOMPARE(MaterialPalette::extractSeedFromImage(nullImage, MaterialMode::Light),
                 MaterialPalette::defaultBrandSeedArgb(MaterialMode::Light));
        QCOMPARE(MaterialPalette::extractSeedFromImage(nullImage, MaterialMode::Oled),
                 MaterialPalette::defaultBrandSeedArgb(MaterialMode::Oled));

        // Fully transparent image falls back to defaultBrandSeedArgb(mode)
        const QImage transparentImage = makeSolidImage(32, 32, QColor(0, 0, 0, 0));
        QCOMPARE(MaterialPalette::extractSeedFromImage(transparentImage, MaterialMode::Dark),
                 MaterialPalette::defaultBrandSeedArgb(MaterialMode::Dark));

        // Synthetic solid vivid blue image returns a valid non-zero opaque ARGB seed close to blue
        const QImage solidBlue = makeSolidImage(64, 64, QColor(0x20, 0x70, 0xE8));
        const uint32_t blueSeed = MaterialPalette::extractSeedFromImage(solidBlue, MaterialMode::Dark);
        QVERIFY(blueSeed != 0u);
        QCOMPARE(blueSeed & 0xFF000000u, 0xFF000000u);
        const QColor extractedBlue = QColor::fromRgba(static_cast<QRgb>(blueSeed));
        QVERIFY(extractedBlue.blue() > extractedBlue.red());

        // Synthetic gradient image larger than 128x128 returns a valid non-zero opaque ARGB seed
        const QImage gradient = makeGradientImage(256, 192);
        const uint32_t gradientSeed = MaterialPalette::extractSeedFromImage(gradient, MaterialMode::Light);
        QVERIFY(gradientSeed != 0u);
        QCOMPARE(gradientSeed & 0xFF000000u, 0xFF000000u);
    }

    void test_axelStyleSheetGenerate()
    {
        constexpr std::array<MaterialMode, 3> modes = {
            MaterialMode::Dark,
            MaterialMode::Light,
            MaterialMode::Oled,
        };

        for (const MaterialMode mode : modes) {
            const uint32_t seed = MaterialPalette::defaultBrandSeedArgb(mode);
            const MaterialTokens translucentTokens = MaterialPalette::generateTokens(seed, mode, 0.72, false);
            const MaterialTokens opaqueTokens = MaterialPalette::generateTokens(seed, mode, 0.72, true);

            const QString qssTranslucent = AxelStyleSheet::generate(translucentTokens, false);
            const QString qssOpaque = AxelStyleSheet::generate(opaqueTokens, true);

            QVERIFY(!qssTranslucent.isEmpty());
            QVERIFY(!qssOpaque.isEmpty());
            QVERIFY(qssTranslucent != qssOpaque);

            // Check balanced braces and zero unresolved %1..%9 placeholders in both sheets
            for (const QString& qss : { qssTranslucent, qssOpaque }) {
                int depth = 0;
                int openCount = 0;
                int closeCount = 0;
                for (const QChar ch : qss) {
                    if (ch == QLatin1Char('{')) {
                        ++depth;
                        ++openCount;
                    } else if (ch == QLatin1Char('}')) {
                        --depth;
                        ++closeCount;
                        QVERIFY2(depth >= 0, "Unmatched closing brace in generated QSS");
                    }
                }
                QVERIFY(openCount > 0);
                QCOMPARE(openCount, closeCount);
                QCOMPARE(depth, 0);

                for (int placeholder = 1; placeholder <= 9; ++placeholder) {
                    const QString token = QStringLiteral("%") + QString::number(placeholder);
                    QVERIFY2(!qss.contains(token), "Unresolved QString::arg placeholder found in generated QSS");
                }
            }

            // Opaque fallback must emit hex surfaceContainerLow rather than translucent glassChrome rgba(...)
            const QString translucentChromeRgba = QStringLiteral("rgba(%1, %2, %3, %4)")
                                                      .arg(translucentTokens.glassChrome.red())
                                                      .arg(translucentTokens.glassChrome.green())
                                                      .arg(translucentTokens.glassChrome.blue())
                                                      .arg(translucentTokens.glassChrome.alpha());
            QVERIFY(qssTranslucent.contains(translucentChromeRgba));
            QVERIFY(!qssOpaque.contains(translucentChromeRgba));
            QVERIFY(qssOpaque.contains(opaqueTokens.surfaceContainerLow.name(QColor::HexRgb)));
        }
    }

    void test_wallpaperBackdropBlurAndTiers()
    {
        WallpaperBackdrop backdrop;

        QCOMPARE(backdrop.blurRadius(), WallpaperBackdrop::kDefaultBlurRadius);

        backdrop.setBlurRadius(-15);
        QCOMPARE(backdrop.blurRadius(), 0);

        backdrop.setBlurRadius(99);
        QCOMPARE(backdrop.blurRadius(), 40);

        backdrop.setBlurRadius(20);
        QCOMPARE(backdrop.blurRadius(), 20);

        QCOMPARE(WallpaperBackdrop::tierBlurMultiplier(GlassTier::Chrome), 1.0);
        QCOMPARE(WallpaperBackdrop::tierBlurMultiplier(GlassTier::Card), 0.85);
        QCOMPARE(WallpaperBackdrop::tierBlurMultiplier(GlassTier::CardHover), 0.85);
        QCOMPARE(WallpaperBackdrop::tierBlurMultiplier(GlassTier::Overlay), 0.85);
        QCOMPARE(WallpaperBackdrop::tierBlurMultiplier(GlassTier::Elevated), 1.15);

        QCOMPARE(backdrop.effectiveBlurRadius(GlassTier::Chrome), 20);
        QCOMPARE(backdrop.effectiveBlurRadius(GlassTier::Card), 17);
        QCOMPARE(backdrop.effectiveBlurRadius(GlassTier::Elevated), 23);

        backdrop.setBlurRadius(40);
        QCOMPARE(backdrop.effectiveBlurRadius(GlassTier::Elevated), 40);
    }

    void test_wallpaperBackdropMissingFile()
    {
        WallpaperBackdrop backdrop;
        backdrop.setWallpaperPath(QStringLiteral("/nonexistent/prism_axel_test_dir/does_not_exist.png"));

        QVERIFY(!backdrop.hasWallpaper());
        QVERIFY(backdrop.wallpaperPath().isEmpty());
        QVERIFY(backdrop.seedImage().isNull());
        QVERIFY(backdrop.blurredImageForSize(QSize(320, 180), 1.0, GlassTier::Chrome).isNull());
    }

    void test_wallpaperBackdropLoadBlurAndSaturation()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QString pngPath = tempDir.filePath(QStringLiteral("synthetic_wallpaper.png"));
        const QImage synthetic = makeGradientImage(320, 200);
        QVERIFY(synthetic.save(pngPath, "PNG"));

        WallpaperBackdrop backdrop;
        QSignalSpy changedSpy(&backdrop, &WallpaperBackdrop::backdropChanged);

        backdrop.setWallpaperPath(pngPath);
        QVERIFY(backdrop.hasWallpaper());
        QCOMPARE(backdrop.wallpaperPath(), pngPath);
        QCOMPARE(changedSpy.count(), 1);

        const QImage seed = backdrop.seedImage();
        QVERIFY(!seed.isNull());
        QVERIFY(seed.width() > 0 && seed.width() <= WallpaperBackdrop::kSeedImageMaxDimension);
        QVERIFY(seed.height() > 0 && seed.height() <= WallpaperBackdrop::kSeedImageMaxDimension);
        QCOMPARE(seed.format(), QImage::Format_ARGB32);

        // HiDPI blurred image (dpr = 2.0) should have physical dimensions = logicalSize * dpr
        const QImage blurredHiDpi = backdrop.blurredImageForSize(QSize(160, 90), 2.0, GlassTier::Chrome);
        QVERIFY(!blurredHiDpi.isNull());
        QCOMPARE(blurredHiDpi.size(), QSize(320, 180));
        QCOMPARE(blurredHiDpi.devicePixelRatio(), 2.0);

        const QImage blurredCard = backdrop.blurredImageForSize(QSize(120, 80), 1.0, GlassTier::Card);
        QVERIFY(!blurredCard.isNull());
        QCOMPARE(blurredCard.size(), QSize(120, 80));
        QCOMPARE(blurredCard.devicePixelRatio(), 1.0);

        // applySaturation boosts saturation cleanly while preserving alpha and dimensions
        const QColor mutedRed(180, 100, 100, 220);
        const QImage sample = makeSolidImage(8, 8, mutedRed);
        const QImage boosted = WallpaperBackdrop::applySaturation(sample, 1.25);

        QVERIFY(!boosted.isNull());
        QCOMPARE(boosted.size(), sample.size());

        const QColor boostedColor = QColor::fromRgba(boosted.pixel(4, 4));
        QCOMPARE(boostedColor.alpha(), mutedRed.alpha());
        QVERIFY(boostedColor.red() > mutedRed.red());
        QVERIFY(boostedColor.green() < mutedRed.green());
        QVERIFY(boostedColor.blue() < mutedRed.blue());
        QVERIFY(boostedColor.saturation() > mutedRed.saturation());

        // Null input and identity factor (1.0)
        QVERIFY(WallpaperBackdrop::applySaturation(QImage(), 1.25).isNull());
        const QImage identity = WallpaperBackdrop::applySaturation(sample, 1.0);
        QCOMPARE(QColor::fromRgba(identity.pixel(4, 4)), mutedRed);
    }
};

QTEST_GUILESS_MAIN(MaterialPaletteTest)

#include "MaterialPalette_test.moc"
