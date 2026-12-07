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

#include "ui/themes/WallpaperBackdrop.h"

#include <QDebug>
#include <QImageReader>
#include <QPaintDevice>
#include <QPainter>
#include <QPainterPath>
#include <QPen>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace {

constexpr int kMaxSourceDimension = 4096;

QImage aspectFillCrop(const QImage& source, const QSize& targetSize)
{
    if (source.isNull() || !targetSize.isValid() || targetSize.isEmpty()) {
        return {};
    }

    QImage scaled = source.scaled(targetSize, Qt::KeepAspectRatioByExpanding, Qt::SmoothTransformation);
    if (scaled.size() == targetSize) {
        return scaled;
    }

    const int offsetX = std::max(0, (scaled.width() - targetSize.width()) / 2);
    const int offsetY = std::max(0, (scaled.height() - targetSize.height()) / 2);
    return scaled.copy(offsetX, offsetY, targetSize.width(), targetSize.height());
}

std::array<int, 3> computeBoxBlurRadii(qreal sigma)
{
    if (sigma <= 0.0) {
        return { 0, 0, 0 };
    }

    // Kovesi's 3-pass box blur approximation for Gaussian standard deviation sigma.
    const double idealWidth = std::sqrt((12.0 * sigma * sigma / 3.0) + 1.0);
    int wl = static_cast<int>(std::floor(idealWidth));
    if ((wl % 2) == 0) {
        --wl;
    }
    wl = std::max(1, wl);
    const int wu = wl + 2;

    const double mIdeal = (12.0 * sigma * sigma - 3.0 * wl * wl - 12.0 * wl - 9.0) / (-4.0 * wl - 4.0);
    const int m = std::clamp(static_cast<int>(std::lround(mIdeal)), 0, 3);

    std::array<int, 3> radii{};
    for (int i = 0; i < 3; ++i) {
        const int boxWidth = (i < m) ? wl : wu;
        radii[static_cast<std::size_t>(i)] = (boxWidth - 1) / 2;
    }
    return radii;
}

void boxBlurHorizontal(const QImage& src, QImage& dst, int radius)
{
    const int w = src.width();
    const int h = src.height();
    const int div = 2 * radius + 1;
    const int halfDiv = div / 2;

    for (int y = 0; y < h; ++y) {
        const auto* srcRow = reinterpret_cast<const QRgb*>(src.constScanLine(y));
        auto* dstRow = reinterpret_cast<QRgb*>(dst.scanLine(y));

        const QRgb firstPx = srcRow[0];
        int sumA = qAlpha(firstPx) * (radius + 1);
        int sumR = qRed(firstPx) * (radius + 1);
        int sumG = qGreen(firstPx) * (radius + 1);
        int sumB = qBlue(firstPx) * (radius + 1);

        for (int dx = 1; dx <= radius; ++dx) {
            const QRgb px = srcRow[std::min(dx, w - 1)];
            sumA += qAlpha(px);
            sumR += qRed(px);
            sumG += qGreen(px);
            sumB += qBlue(px);
        }

        for (int x = 0; x < w; ++x) {
            dstRow[x] = qRgba((sumR + halfDiv) / div, (sumG + halfDiv) / div, (sumB + halfDiv) / div, (sumA + halfDiv) / div);

            const QRgb addPx = srcRow[std::min(x + radius + 1, w - 1)];
            const QRgb subPx = srcRow[std::max(x - radius, 0)];
            sumA += qAlpha(addPx) - qAlpha(subPx);
            sumR += qRed(addPx) - qRed(subPx);
            sumG += qGreen(addPx) - qGreen(subPx);
            sumB += qBlue(addPx) - qBlue(subPx);
        }
    }
}

void boxBlurVertical(const QImage& src, QImage& dst, int radius)
{
    const int w = src.width();
    const int h = src.height();
    const int div = 2 * radius + 1;
    const int halfDiv = div / 2;

    std::vector<int> sumA(static_cast<std::size_t>(w), 0);
    std::vector<int> sumR(static_cast<std::size_t>(w), 0);
    std::vector<int> sumG(static_cast<std::size_t>(w), 0);
    std::vector<int> sumB(static_cast<std::size_t>(w), 0);

    const auto* row0 = reinterpret_cast<const QRgb*>(src.constScanLine(0));
    for (int x = 0; x < w; ++x) {
        const auto idx = static_cast<std::size_t>(x);
        const QRgb px = row0[x];
        sumA[idx] = qAlpha(px) * (radius + 1);
        sumR[idx] = qRed(px) * (radius + 1);
        sumG[idx] = qGreen(px) * (radius + 1);
        sumB[idx] = qBlue(px) * (radius + 1);
    }

    for (int dy = 1; dy <= radius; ++dy) {
        const auto* row = reinterpret_cast<const QRgb*>(src.constScanLine(std::min(dy, h - 1)));
        for (int x = 0; x < w; ++x) {
            const auto idx = static_cast<std::size_t>(x);
            const QRgb px = row[x];
            sumA[idx] += qAlpha(px);
            sumR[idx] += qRed(px);
            sumG[idx] += qGreen(px);
            sumB[idx] += qBlue(px);
        }
    }

    for (int y = 0; y < h; ++y) {
        auto* dstRow = reinterpret_cast<QRgb*>(dst.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const auto idx = static_cast<std::size_t>(x);
            dstRow[x] = qRgba((sumR[idx] + halfDiv) / div, (sumG[idx] + halfDiv) / div, (sumB[idx] + halfDiv) / div,
                              (sumA[idx] + halfDiv) / div);
        }

        const auto* addRow = reinterpret_cast<const QRgb*>(src.constScanLine(std::min(y + radius + 1, h - 1)));
        const auto* subRow = reinterpret_cast<const QRgb*>(src.constScanLine(std::max(y - radius, 0)));
        for (int x = 0; x < w; ++x) {
            const auto idx = static_cast<std::size_t>(x);
            const QRgb addPx = addRow[x];
            const QRgb subPx = subRow[x];
            sumA[idx] += qAlpha(addPx) - qAlpha(subPx);
            sumR[idx] += qRed(addPx) - qRed(subPx);
            sumG[idx] += qGreen(addPx) - qGreen(subPx);
            sumB[idx] += qBlue(addPx) - qBlue(subPx);
        }
    }
}

QImage applySeparableBlur(const QImage& input, qreal sigma)
{
    if (input.isNull() || sigma <= 0.0 || input.width() <= 1 || input.height() <= 1) {
        return input;
    }

    const QSize originalSize = input.size();
    const bool downsample = sigma >= 8.0 && originalSize.width() >= 256 && originalSize.height() >= 256;

    QImage work = downsample
                      ? input.scaled(std::max(1, originalSize.width() / 2), std::max(1, originalSize.height() / 2),
                                     Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                      : input;

    if (work.format() != QImage::Format_ARGB32_Premultiplied) {
        work = work.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    } else if (!downsample) {
        work = work.copy();
    }

    const qreal effectiveSigma = downsample ? (sigma * 0.5) : sigma;
    const auto radii = computeBoxBlurRadii(effectiveSigma);

    QImage temp(work.size(), QImage::Format_ARGB32_Premultiplied);
    for (int radius : radii) {
        if (radius <= 0) {
            continue;
        }
        boxBlurHorizontal(work, temp, radius);
        boxBlurVertical(temp, work, radius);
    }

    if (downsample) {
        work = work.scaled(originalSize, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        if (work.format() != QImage::Format_ARGB32_Premultiplied) {
            work = work.convertToFormat(QImage::Format_ARGB32_Premultiplied);
        }
    }

    return work;
}

}  // namespace

WallpaperBackdrop::WallpaperBackdrop(QObject* parent) : QObject(parent) {}

void WallpaperBackdrop::setWallpaperPath(const QString& path)
{
    const QString trimmed = path.trimmed();
    if (trimmed.isEmpty()) {
        const bool hadState = !m_wallpaperPath.isEmpty() || !m_sourceImage.isNull();
        m_wallpaperPath.clear();
        m_sourceImage = QImage();
        m_seedImage = QImage();
        clearCaches();
        if (hadState) {
            emit backdropChanged();
        }
        return;
    }

    if (trimmed == m_wallpaperPath && !m_sourceImage.isNull()) {
        return;
    }

    QImageReader reader(trimmed);
    reader.setAutoTransform(true);

    const QSize declaredSize = reader.size();
    if (declaredSize.isValid() && (declaredSize.width() > kMaxSourceDimension || declaredSize.height() > kMaxSourceDimension)) {
        reader.setScaledSize(declaredSize.scaled(kMaxSourceDimension, kMaxSourceDimension, Qt::KeepAspectRatio));
    }

    QImage loaded = reader.read();
    if (loaded.isNull() || loaded.width() <= 0 || loaded.height() <= 0) {
        qWarning() << "[WallpaperBackdrop] Failed to load wallpaper" << trimmed << ":" << reader.errorString();
        const bool hadState = !m_wallpaperPath.isEmpty() || !m_sourceImage.isNull();
        m_wallpaperPath.clear();
        m_sourceImage = QImage();
        m_seedImage = QImage();
        clearCaches();
        if (hadState) {
            emit backdropChanged();
        }
        return;
    }

    m_wallpaperPath = trimmed;
    m_sourceImage = loaded.convertToFormat(QImage::Format_ARGB32);

    if (m_sourceImage.width() > kSeedImageMaxDimension || m_sourceImage.height() > kSeedImageMaxDimension) {
        m_seedImage = m_sourceImage.scaled(kSeedImageMaxDimension, kSeedImageMaxDimension, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        if (m_seedImage.format() != QImage::Format_ARGB32) {
            m_seedImage = m_seedImage.convertToFormat(QImage::Format_ARGB32);
        }
    } else {
        m_seedImage = m_sourceImage;
    }

    clearCaches();
    emit backdropChanged();
}

void WallpaperBackdrop::setBlurRadius(int radiusPx)
{
    const int clamped = std::clamp(radiusPx, kMinBlurRadius, kMaxBlurRadius);
    if (clamped == m_blurRadius) {
        return;
    }

    m_blurRadius = clamped;
    m_blurCache.clear();
    emit backdropChanged();
}

qreal WallpaperBackdrop::tierBlurMultiplier(GlassTier tier)
{
    switch (tier) {
        case GlassTier::Chrome:
            return 1.0;
        case GlassTier::Card:
        case GlassTier::CardHover:
        case GlassTier::Overlay:
            return 0.85;
        case GlassTier::Elevated:
            return 1.15;
    }
    return 1.0;
}

int WallpaperBackdrop::effectiveBlurRadius(GlassTier tier) const
{
    const int scaled = static_cast<int>(std::lround(static_cast<double>(m_blurRadius) * tierBlurMultiplier(tier)));
    return std::clamp(scaled, kMinBlurRadius, kMaxBlurRadius);
}

QImage WallpaperBackdrop::applySaturation(const QImage& source, qreal factor)
{
    if (source.isNull()) {
        return {};
    }

    QImage work = (source.format() == QImage::Format_ARGB32) ? source.copy() : source.convertToFormat(QImage::Format_ARGB32);
    work.setDevicePixelRatio(source.devicePixelRatio());

    if (std::abs(factor - 1.0) < 1e-4) {
        return work;
    }

    const int factorFixed = static_cast<int>(std::lround(factor * 256.0));
    const int w = work.width();
    const int h = work.height();

    for (int y = 0; y < h; ++y) {
        auto* row = reinterpret_cast<QRgb*>(work.scanLine(y));
        for (int x = 0; x < w; ++x) {
            const QRgb px = row[x];
            const int a = qAlpha(px);
            const int r = qRed(px);
            const int g = qGreen(px);
            const int b = qBlue(px);

            // Rec. 709 luminance weights scaled to 256 (54 + 183 + 19 = 256).
            const int lum = (54 * r + 183 * g + 19 * b + 128) >> 8;
            const int nr = std::clamp(lum + (((r - lum) * factorFixed + 128) >> 8), 0, 255);
            const int ng = std::clamp(lum + (((g - lum) * factorFixed + 128) >> 8), 0, 255);
            const int nb = std::clamp(lum + (((b - lum) * factorFixed + 128) >> 8), 0, 255);
            row[x] = qRgba(nr, ng, nb, a);
        }
    }

    return work;
}

QImage WallpaperBackdrop::scaledImageForPhysicalSize(const QSize& physicalSize) const
{
    if (m_sourceImage.isNull() || !physicalSize.isValid() || physicalSize.isEmpty()) {
        return {};
    }

    for (auto it = m_scaledCache.begin(); it != m_scaledCache.end(); ++it) {
        if (it->physicalSize == physicalSize) {
            if (it != m_scaledCache.begin()) {
                std::rotate(m_scaledCache.begin(), it, it + 1);
            }
            return m_scaledCache.front().image;
        }
    }

    QImage cropped = aspectFillCrop(m_sourceImage, physicalSize);
    if (cropped.isNull()) {
        return {};
    }

    if (m_scaledCache.size() >= kMaxScaledCacheEntries) {
        m_scaledCache.pop_back();
    }
    m_scaledCache.insert(m_scaledCache.begin(), ScaledCacheEntry{ physicalSize, cropped });
    return cropped;
}

QImage WallpaperBackdrop::blurredImageForSize(const QSize& logicalSize, qreal dpr, GlassTier tier) const
{
    if (!hasWallpaper() || !logicalSize.isValid() || logicalSize.isEmpty()) {
        return {};
    }

    const qreal effectiveDpr = (dpr > 0.0) ? dpr : 1.0;
    const QSize physicalSize(std::max(1, static_cast<int>(std::lround(static_cast<double>(logicalSize.width()) * effectiveDpr))),
                             std::max(1, static_cast<int>(std::lround(static_cast<double>(logicalSize.height()) * effectiveDpr))));

    const int effBlurLogical = effectiveBlurRadius(tier);
    const int effBlurPhysical =
        (effBlurLogical > 0) ? std::max(1, static_cast<int>(std::lround(static_cast<double>(effBlurLogical) * effectiveDpr))) : 0;

    for (auto it = m_blurCache.begin(); it != m_blurCache.end(); ++it) {
        if (it->physicalSize == physicalSize && it->physicalBlurRadius == effBlurPhysical) {
            if (it != m_blurCache.begin()) {
                std::rotate(m_blurCache.begin(), it, it + 1);
            }
            QImage cached = m_blurCache.front().image;
            cached.setDevicePixelRatio(effectiveDpr);
            return cached;
        }
    }

    QImage base = scaledImageForPhysicalSize(physicalSize);
    if (base.isNull()) {
        return {};
    }

    QImage saturated = applySaturation(base, kGlassSaturationFactor);
    QImage premul = saturated.convertToFormat(QImage::Format_ARGB32_Premultiplied);
    QImage blurred = (effBlurPhysical > 0) ? applySeparableBlur(premul, static_cast<qreal>(effBlurPhysical)) : premul;
    blurred.setDevicePixelRatio(effectiveDpr);

    if (m_blurCache.size() >= kMaxBlurCacheEntries) {
        m_blurCache.pop_back();
    }
    m_blurCache.insert(m_blurCache.begin(), BlurCacheEntry{ physicalSize, effBlurPhysical, blurred });
    return blurred;
}

void WallpaperBackdrop::paintBackdrop(QPainter* painter,
                                      const QRect& windowRect,
                                      const QColor& scrimColor,
                                      qreal scrimOpacity,
                                      const QColor& viewportTint) const
{
    if (!painter || !windowRect.isValid() || windowRect.isEmpty()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    if (hasWallpaper()) {
        // Paint an opaque base in case the wallpaper contains transparent pixels.
        QColor baseFill = scrimColor.isValid() ? scrimColor : QColor(Qt::black);
        baseFill.setAlpha(255);
        painter->fillRect(windowRect, baseFill);

        const qreal dpr = (painter->device() && painter->device()->devicePixelRatioF() > 0.0) ? painter->device()->devicePixelRatioF() : 1.0;
        const QSize physicalSize(std::max(1, static_cast<int>(std::lround(static_cast<double>(windowRect.width()) * dpr))),
                                 std::max(1, static_cast<int>(std::lround(static_cast<double>(windowRect.height()) * dpr))));
        const QImage scaled = scaledImageForPhysicalSize(physicalSize);
        if (!scaled.isNull()) {
            painter->drawImage(QRectF(windowRect), scaled, QRectF(scaled.rect()));
        }

        const qreal clampedScrimOpacity = std::clamp(scrimOpacity, 0.0, 1.0);
        if (scrimColor.isValid() && clampedScrimOpacity > 0.0) {
            QColor scrim = scrimColor;
            scrim.setAlphaF(static_cast<float>(clampedScrimOpacity));
            painter->fillRect(windowRect, scrim);
        }

        if (viewportTint.isValid() && viewportTint.alpha() > 0) {
            painter->fillRect(windowRect, viewportTint);
        }
    } else {
        QColor fallbackFill = viewportTint.isValid() ? viewportTint : (scrimColor.isValid() ? scrimColor : QColor(Qt::black));
        fallbackFill.setAlpha(255);
        painter->fillRect(windowRect, fallbackFill);
    }

    painter->restore();
}

void WallpaperBackdrop::paintFrostedRegion(QPainter* painter,
                                           const QRect& localRect,
                                           const QPoint& offsetInWindow,
                                           const QSize& windowSize,
                                           qreal dpr,
                                           GlassTier tier,
                                           const QColor& surfaceTint,
                                           const QColor& borderColor,
                                           const QColor& specularColor,
                                           qreal radiusPx,
                                           bool reducedTransparency) const
{
    if (!painter || !localRect.isValid() || localRect.isEmpty()) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setRenderHint(QPainter::SmoothPixmapTransform, true);

    const QRectF rectF(localRect);
    const qreal clampedRadius = std::clamp(radiusPx, 0.0, std::min(rectF.width(), rectF.height()) * 0.5);

    QPainterPath clipPath;
    if (clampedRadius > 0.0) {
        clipPath.addRoundedRect(rectF, clampedRadius, clampedRadius);
    } else {
        clipPath.addRect(rectF);
    }

    // Interior fill & frosted backdrop slice clipped to the rounded region.
    {
        painter->save();
        painter->setClipPath(clipPath, Qt::IntersectClip);

        if (!reducedTransparency && hasWallpaper() && windowSize.isValid() && !windowSize.isEmpty()) {
            const qreal effectiveDpr =
                (dpr > 0.0) ? dpr : ((painter->device() && painter->device()->devicePixelRatioF() > 0.0) ? painter->device()->devicePixelRatioF() : 1.0);
            const QImage blurred = blurredImageForSize(windowSize, effectiveDpr, tier);
            if (!blurred.isNull()) {
                const QRectF srcRect(static_cast<qreal>(offsetInWindow.x()) * effectiveDpr,
                                     static_cast<qreal>(offsetInWindow.y()) * effectiveDpr, rectF.width() * effectiveDpr,
                                     rectF.height() * effectiveDpr);
                const QRectF bounds(blurred.rect());
                const QRectF clippedSrc = srcRect.intersected(bounds);
                if (!clippedSrc.isEmpty()) {
                    const QRectF clippedTarget(rectF.x() + (clippedSrc.x() - srcRect.x()) / effectiveDpr,
                                               rectF.y() + (clippedSrc.y() - srcRect.y()) / effectiveDpr,
                                               clippedSrc.width() / effectiveDpr, clippedSrc.height() / effectiveDpr);
                    painter->drawImage(clippedTarget, blurred, clippedSrc);
                }
            }
        }

        if (surfaceTint.isValid()) {
            QColor fill = surfaceTint;
            if (reducedTransparency) {
                fill.setAlpha(255);
            }
            if (fill.alpha() > 0) {
                painter->fillRect(rectF, fill);
            }
        }

        // Subtle 1px inset top specular highlight following the top contour.
        if (!reducedTransparency && specularColor.isValid() && specularColor.alpha() > 0 && rectF.height() >= 3.0 && rectF.width() >= 3.0) {
            const QRectF insetRect = rectF.adjusted(1.0, 1.0, -1.0, -1.0);
            const qreal insetRadius = std::max(0.0, clampedRadius - 1.0);
            QPainterPath specularPath;
            if (insetRadius > 0.0) {
                specularPath.addRoundedRect(insetRect, insetRadius, insetRadius);
            } else {
                specularPath.addRect(insetRect);
            }

            const qreal highlightHeight = std::min(rectF.height() * 0.5, std::max(2.0, clampedRadius + 1.0));
            painter->setClipRect(QRectF(rectF.left(), rectF.top(), rectF.width(), highlightHeight), Qt::IntersectClip);
            painter->setBrush(Qt::NoBrush);
            painter->setPen(QPen(specularColor, 1.0));
            painter->drawPath(specularPath);
        }

        painter->restore();
    }

    // 1px glass border drawn with full anti-aliasing on all corners.
    if (borderColor.isValid() && borderColor.alpha() > 0) {
        const QRectF borderRect = rectF.adjusted(0.5, 0.5, -0.5, -0.5);
        const qreal borderRadius = std::max(0.0, clampedRadius - 0.5);
        painter->setBrush(Qt::NoBrush);
        painter->setPen(QPen(borderColor, 1.0));
        if (borderRadius > 0.0) {
            painter->drawRoundedRect(borderRect, borderRadius, borderRadius);
        } else {
            painter->drawRect(borderRect);
        }
    }

    painter->restore();
}

void WallpaperBackdrop::clearCaches()
{
    m_scaledCache.clear();
    m_blurCache.clear();
}
