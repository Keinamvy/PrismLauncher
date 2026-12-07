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
#include <QObject>
#include <QPoint>
#include <QRect>
#include <QSize>
#include <QString>

#include <vector>

class QPainter;

enum class GlassTier {
    Chrome,
    Card,
    CardHover,
    Elevated,
    Overlay,
};

class WallpaperBackdrop : public QObject {
    Q_OBJECT

   public:
    using GlassTier = ::GlassTier;

    static constexpr int kMinBlurRadius = 0;
    static constexpr int kMaxBlurRadius = 40;
    static constexpr int kDefaultBlurRadius = 20;
    static constexpr int kSeedImageMaxDimension = 128;
    static constexpr qreal kGlassSaturationFactor = 1.25;

    explicit WallpaperBackdrop(QObject* parent = nullptr);
    ~WallpaperBackdrop() override = default;

    void setWallpaperPath(const QString& path);
    QString wallpaperPath() const { return m_wallpaperPath; }

    void setBlurRadius(int radiusPx);
    int blurRadius() const { return m_blurRadius; }

    bool hasWallpaper() const { return !m_sourceImage.isNull(); }
    QImage seedImage() const { return m_seedImage; }

    static qreal tierBlurMultiplier(GlassTier tier);
    int effectiveBlurRadius(GlassTier tier) const;

    static QImage applySaturation(const QImage& source, qreal factor = kGlassSaturationFactor);

    QImage blurredImageForSize(const QSize& logicalSize, qreal dpr, GlassTier tier) const;

    void paintBackdrop(QPainter* painter,
                       const QRect& windowRect,
                       const QColor& scrimColor,
                       qreal scrimOpacity,
                       const QColor& viewportTint) const;

    void paintFrostedRegion(QPainter* painter,
                            const QRect& localRect,
                            const QPoint& offsetInWindow,
                            const QSize& windowSize,
                            qreal dpr,
                            GlassTier tier,
                            const QColor& surfaceTint,
                            const QColor& borderColor,
                            const QColor& specularColor,
                            qreal radiusPx,
                            bool reducedTransparency) const;

   signals:
    void backdropChanged();

   private:
    struct ScaledCacheEntry {
        QSize physicalSize;
        QImage image;
    };

    struct BlurCacheEntry {
        QSize physicalSize;
        int physicalBlurRadius = 0;
        QImage image;
    };

    static constexpr std::size_t kMaxScaledCacheEntries = 4;
    static constexpr std::size_t kMaxBlurCacheEntries = 8;

    QImage scaledImageForPhysicalSize(const QSize& physicalSize) const;
    void clearCaches();

    QString m_wallpaperPath;
    int m_blurRadius = kDefaultBlurRadius;
    QImage m_sourceImage;
    QImage m_seedImage;

    mutable std::vector<ScaledCacheEntry> m_scaledCache;
    mutable std::vector<BlurCacheEntry> m_blurCache;
};
