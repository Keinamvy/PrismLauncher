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

#include <QIcon>
#include <QMenuBar>
#include <QObject>
#include <QPainterPath>
#include <QPointer>
#include <QRect>
#include <QRectF>
#include <QString>
#include <QWidget>

#include "ui/themes/MaterialPalette.h"

class QAbstractButton;
class QEvent;
class QHBoxLayout;
class QLabel;
class QMouseEvent;
class QPainter;
class QPaintEvent;
class WallpaperBackdrop;

class FramelessWindowChrome : public QObject {
    Q_OBJECT

   public:
    static constexpr qreal WindowCornerRadius = 14.0;
    static constexpr int ResizeBorderWidth = 6;

    static bool isSupported();
    static bool shouldEnable();

    explicit FramelessWindowChrome(QWidget* window, QObject* parent = nullptr);
    ~FramelessWindowChrome() override = default;

    bool isActive() const { return m_active; }
    qreal currentCornerRadius() const;
    QPainterPath clipPath(const QRectF& rect) const;

    void paintWindowFrame(QPainter* painter, const QRect& rect, const MaterialTokens& tokens) const;

   signals:
    void cornerRadiusChanged(qreal radius);

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

   private:
    Qt::Edges resizeEdgesForPos(const QPoint& pos) const;
    void updateResizeCursor(Qt::Edges edges);

    QPointer<QWidget> m_window;
    bool m_active = false;
    bool m_hasResizeCursor = false;
    qreal m_lastRadius = 0.0;
};

class FrostedTitleBar : public QWidget {
    Q_OBJECT

   public:
    static constexpr int DefaultHeight = 36;

    explicit FrostedTitleBar(QWidget* parent = nullptr);
    ~FrostedTitleBar() override = default;

    void setTargetWindow(QWidget* window);
    QWidget* targetWindow() const { return m_targetWindow; }

    void setTitle(const QString& title);
    QString title() const;

    void setTitleIcon(const QIcon& icon);

    void setEmbeddedMenuBar(QMenuBar* menuBar);
    QMenuBar* embeddedMenuBar() const { return m_embeddedMenuBar; }

    void setTokens(const MaterialTokens& tokens);
    void setBackdrop(WallpaperBackdrop* backdrop, bool reducedTransparency);

    void setCornerRadius(qreal radius);
    qreal cornerRadius() const { return m_cornerRadius; }

    void setWindowControlsVisible(bool showMinimize, bool showMaximize, bool showClose = true);
    void updateWindowState();

   protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void changeEvent(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;

   private:
    void attachToWindow(QWidget* window);
    void syncFromWindow();
    void toggleMaximizeRestore();

    QPointer<QWidget> m_targetWindow;
    bool m_explicitTargetWindow = false;

    QHBoxLayout* m_layout = nullptr;
    QLabel* m_iconLabel = nullptr;
    QPointer<QMenuBar> m_embeddedMenuBar;
    QLabel* m_titleLabel = nullptr;

    QAbstractButton* m_minimizeButton = nullptr;
    QAbstractButton* m_maximizeButton = nullptr;
    QAbstractButton* m_closeButton = nullptr;

    MaterialTokens m_tokens;
    bool m_hasTokens = false;
    QPointer<WallpaperBackdrop> m_backdrop;
    bool m_reducedTransparency = false;
    qreal m_cornerRadius = 0.0;
};
