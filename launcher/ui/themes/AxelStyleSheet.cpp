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

#include "AxelStyleSheet.h"

#include <QColor>
#include <algorithm>
#include <cmath>

namespace AxelStyleSheet {

namespace {

QString qssColor(const QColor& color)
{
    if (color.alpha() >= 255) {
        return color.name(QColor::HexRgb);
    }
    return QStringLiteral("rgba(%1, %2, %3, %4)")
        .arg(color.red())
        .arg(color.green())
        .arg(color.blue())
        .arg(color.alpha());
}

QColor withAlpha(const QColor& color, qreal alpha)
{
    QColor out = color;
    const qreal clamped = std::clamp(alpha, 0.0, 1.0);
    out.setAlpha(static_cast<int>(std::lround(clamped * 255.0)));
    return out;
}

QColor blendStateLayer(const QColor& base, const QColor& stateTint, qreal tintWeight)
{
    const qreal w = std::clamp(tintWeight, 0.0, 1.0);
    const qreal inv = 1.0 - w;
    const int r = static_cast<int>(std::lround(base.red() * inv + stateTint.red() * w));
    const int g = static_cast<int>(std::lround(base.green() * inv + stateTint.green() * w));
    const int b = static_cast<int>(std::lround(base.blue() * inv + stateTint.blue() * w));
    return QColor(std::clamp(r, 0, 255), std::clamp(g, 0, 255), std::clamp(b, 0, 255), base.alpha());
}

}  // namespace

QString generate(const MaterialTokens& tokens, bool reducedTransparency)
{
    // Surface tiers: opaque M3 tonal containers when reducedTransparency is active,
    // translucent frosted glass tiers otherwise.
    const QColor chromeColor = reducedTransparency ? tokens.surfaceContainerLow : tokens.glassChrome;
    const QColor cardColor = reducedTransparency ? tokens.surfaceContainer : tokens.glassCard;
    const QColor cardHoverColor = reducedTransparency ? tokens.surfaceContainerHigh : tokens.glassCardHover;
    const QColor elevatedColor = reducedTransparency ? tokens.surfaceContainerHigh : tokens.glassElevated;
    const QColor borderColor = reducedTransparency ? tokens.outlineVariant : tokens.glassBorder;
    const QColor tonalColor = tokens.surfaceContainer;
    const QColor inputBgColor = reducedTransparency ? tokens.surfaceContainerHighest : tokens.surfaceContainerHigh;

    // Material 3 tonal state-layer tints (no brightness filters, no shape-morphing)
    const QColor buttonHoverColor = blendStateLayer(cardColor, tokens.onSurface, 0.08);
    const QColor buttonPressedColor = blendStateLayer(cardColor, tokens.onSurface, 0.14);
    const QColor primaryHoverColor = blendStateLayer(tokens.primary, tokens.onPrimary, 0.08);
    const QColor primaryPressedColor = blendStateLayer(tokens.primary, tokens.onPrimary, 0.16);
    const QColor dangerHoverColor = blendStateLayer(tokens.errorContainer, tokens.onErrorContainer, 0.08);
    const QColor dangerPressedColor = blendStateLayer(tokens.errorContainer, tokens.onErrorContainer, 0.16);
    const QColor stateHoverOverlay = withAlpha(tokens.onSurface, tokens.isDark ? 0.09 : 0.07);
    const QColor statePressedOverlay = withAlpha(tokens.onSurface, tokens.isDark ? 0.15 : 0.12);
    const QColor disabledBgColor = withAlpha(tokens.onSurface, 0.10);
    const QColor disabledTextColor = withAlpha(tokens.onSurface, 0.38);
    const QColor disabledBorderColor = withAlpha(tokens.outlineVariant, 0.45);
    const QColor scrollHandleColor = withAlpha(tokens.onSurfaceVariant, tokens.isDark ? 0.32 : 0.28);
    const QColor scrollHandleHoverColor = withAlpha(tokens.onSurfaceVariant, tokens.isDark ? 0.52 : 0.46);

    const QString cSurface = qssColor(tokens.surface);
    const QString cSurfaceLow = qssColor(tokens.surfaceContainerLow);
    const QString cSurfaceHigh = qssColor(tokens.surfaceContainerHigh);
    const QString cSurfaceHighest = qssColor(tokens.surfaceContainerHighest);
    const QString cOnSurface = qssColor(tokens.onSurface);
    const QString cOnSurfaceVariant = qssColor(tokens.onSurfaceVariant);
    const QString cOutline = qssColor(tokens.outline);
    const QString cOutlineVariant = qssColor(tokens.outlineVariant);
    const QString cPrimary = qssColor(tokens.primary);
    const QString cOnPrimary = qssColor(tokens.onPrimary);
    const QString cPrimaryHover = qssColor(primaryHoverColor);
    const QString cPrimaryPressed = qssColor(primaryPressedColor);
    const QString cPrimaryContainer = qssColor(tokens.primaryContainer);
    const QString cOnPrimaryContainer = qssColor(tokens.onPrimaryContainer);
    const QString cSecondaryContainer = qssColor(tokens.secondaryContainer);
    const QString cOnSecondaryContainer = qssColor(tokens.onSecondaryContainer);
    const QString cErrorContainer = qssColor(tokens.errorContainer);
    const QString cOnErrorContainer = qssColor(tokens.onErrorContainer);
    const QString cDangerHover = qssColor(dangerHoverColor);
    const QString cDangerPressed = qssColor(dangerPressedColor);

    const QString cChrome = qssColor(chromeColor);
    const QString cCard = qssColor(cardColor);
    const QString cCardHover = qssColor(cardHoverColor);
    const QString cElevated = qssColor(elevatedColor);
    const QString cBorder = qssColor(borderColor);
    const QString cTonal = qssColor(tonalColor);
    const QString cInputBg = qssColor(inputBgColor);
    const QString cBtnHover = qssColor(buttonHoverColor);
    const QString cBtnPressed = qssColor(buttonPressedColor);
    const QString cStateHover = qssColor(stateHoverOverlay);
    const QString cStatePressed = qssColor(statePressedOverlay);
    const QString cDisabledBg = qssColor(disabledBgColor);
    const QString cDisabledText = qssColor(disabledTextColor);
    const QString cDisabledBorder = qssColor(disabledBorderColor);
    const QString cScrollHandle = qssColor(scrollHandleColor);
    const QString cScrollHandleHover = qssColor(scrollHandleHoverColor);

    QString qss;
    qss.reserve(9216);

    // Base windows & dialogs
    qss += QStringLiteral(
               "QMainWindow, QDialog {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "}\n\n")
               .arg(cSurface, cOnSurface);

    // Reusable surface role containers (20px card/panel radius)
    qss += QStringLiteral(
               "QWidget[m3Surface=\"card\"], QFrame[m3Surface=\"card\"],\n"
               "QWidget[m3Surface=\"panel\"], QFrame[m3Surface=\"panel\"] {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 20px;\n"
               "}\n"
               "QWidget[m3Surface=\"tonal\"], QFrame[m3Surface=\"tonal\"] {\n"
               "    background-color: %4;\n"
               "    color: %2;\n"
               "    border: 1px solid %5;\n"
               "    border-radius: 20px;\n"
               "}\n\n")
               .arg(cCard, cOnSurface, cBorder, cTonal, cOutlineVariant);

    // Toolbars & Status Bar (Tier-1 chrome)
    qss += QStringLiteral(
               "QToolBar {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    spacing: 4px;\n"
               "    padding: 4px 6px;\n"
               "}\n"
               "QToolBar::separator {\n"
               "    background-color: %4;\n"
               "    width: 1px;\n"
               "    height: 1px;\n"
               "    margin: 4px 6px;\n"
               "}\n"
               "QToolBar::handle {\n"
               "    background: transparent;\n"
               "    width: 0px;\n"
               "    height: 0px;\n"
               "}\n\n"
               "QStatusBar {\n"
               "    background-color: %1;\n"
               "    color: %5;\n"
               "    border-top: 1px solid %3;\n"
               "    padding: 2px 8px;\n"
               "}\n"
               "QStatusBar::item {\n"
               "    border: none;\n"
               "}\n\n")
               .arg(cChrome, cOnSurface, cBorder, cOutlineVariant, cOnSurfaceVariant);

    // Menu Bar
    qss += QStringLiteral(
               "QMenuBar {\n"
               "    background: transparent;\n"
               "    color: %1;\n"
               "    spacing: 2px;\n"
               "    padding: 2px 4px;\n"
               "}\n"
               "QMenuBar::item {\n"
               "    background: transparent;\n"
               "    color: %1;\n"
               "    padding: 5px 10px;\n"
               "    border-radius: 10px;\n"
               "}\n"
               "QMenuBar::item:selected {\n"
               "    background-color: %2;\n"
               "    border-radius: 10px;\n"
               "}\n"
               "QMenuBar::item:pressed {\n"
               "    background-color: %3;\n"
               "    border-radius: 10px;\n"
               "}\n\n")
               .arg(cOnSurface, cStateHover, cStatePressed);

    // Standard Push Buttons & Tool Buttons (constant 12px radius across states)
    qss += QStringLiteral(
               "QPushButton, QToolButton {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 12px;\n"
               "    padding: 6px 14px;\n"
               "}\n"
               "QPushButton:hover, QToolButton:hover {\n"
               "    background-color: %4;\n"
               "    border-color: %5;\n"
               "    border-radius: 12px;\n"
               "}\n"
               "QPushButton:pressed, QToolButton:pressed {\n"
               "    background-color: %6;\n"
               "    border-color: %5;\n"
               "    border-radius: 12px;\n"
               "}\n"
               "QPushButton:checked, QToolButton:checked {\n"
               "    background-color: %7;\n"
               "    color: %8;\n"
               "    border-color: %5;\n"
               "    border-radius: 12px;\n"
               "}\n"
               "QPushButton:disabled, QToolButton:disabled {\n"
               "    background-color: %9;\n"
               "    color: %10;\n"
               "    border-color: %11;\n"
               "    border-radius: 12px;\n"
               "}\n\n")
               .arg(cCard, cOnSurface, cBorder, cBtnHover, cOutline, cBtnPressed, cSecondaryContainer, cOnSecondaryContainer, cDisabledBg,
                    cDisabledText, cDisabledBorder);

    // Toolbar ToolButtons & Nav Pill Buttons (constant 18px pill radius)
    qss += QStringLiteral(
               "QToolBar QToolButton,\n"
               "QPushButton[m3Role=\"nav\"], QToolButton[m3Role=\"nav\"] {\n"
               "    background-color: transparent;\n"
               "    color: %1;\n"
               "    border: 1px solid transparent;\n"
               "    border-radius: 18px;\n"
               "    padding: 6px 12px;\n"
               "}\n"
               "QToolBar QToolButton:hover,\n"
               "QPushButton[m3Role=\"nav\"]:hover, QToolButton[m3Role=\"nav\"]:hover {\n"
               "    background-color: %2;\n"
               "    border: 1px solid transparent;\n"
               "    border-radius: 18px;\n"
               "}\n"
               "QToolBar QToolButton:pressed,\n"
               "QPushButton[m3Role=\"nav\"]:pressed, QToolButton[m3Role=\"nav\"]:pressed {\n"
               "    background-color: %3;\n"
               "    border: 1px solid transparent;\n"
               "    border-radius: 18px;\n"
               "}\n"
               "QToolBar QToolButton:checked,\n"
               "QPushButton[m3Role=\"nav\"]:checked, QToolButton[m3Role=\"nav\"]:checked {\n"
               "    background-color: %4;\n"
               "    color: %5;\n"
               "    border: 1px solid transparent;\n"
               "    border-radius: 18px;\n"
               "}\n"
               "QToolBar QToolButton:disabled,\n"
               "QPushButton[m3Role=\"nav\"]:disabled, QToolButton[m3Role=\"nav\"]:disabled {\n"
               "    background-color: transparent;\n"
               "    color: %6;\n"
               "    border: 1px solid transparent;\n"
               "    border-radius: 18px;\n"
               "}\n\n")
               .arg(cOnSurface, cStateHover, cStatePressed, cPrimaryContainer, cOnPrimaryContainer, cDisabledText);

    // Primary CTA Pill Buttons (m3Role="primary", constant 18px pill radius)
    qss += QStringLiteral(
               "QPushButton[m3Role=\"primary\"], QToolButton[m3Role=\"primary\"],\n"
               "QToolBar QToolButton[m3Role=\"primary\"] {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %1;\n"
               "    border-radius: 18px;\n"
               "    font-weight: 600;\n"
               "    padding: 7px 18px;\n"
               "}\n"
               "QPushButton[m3Role=\"primary\"]:hover, QToolButton[m3Role=\"primary\"]:hover,\n"
               "QToolBar QToolButton[m3Role=\"primary\"]:hover {\n"
               "    background-color: %3;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 18px;\n"
               "}\n"
               "QPushButton[m3Role=\"primary\"]:pressed, QToolButton[m3Role=\"primary\"]:pressed,\n"
               "QToolBar QToolButton[m3Role=\"primary\"]:pressed {\n"
               "    background-color: %4;\n"
               "    color: %2;\n"
               "    border: 1px solid %4;\n"
               "    border-radius: 18px;\n"
               "}\n"
               "QPushButton[m3Role=\"primary\"]:disabled, QToolButton[m3Role=\"primary\"]:disabled,\n"
               "QToolBar QToolButton[m3Role=\"primary\"]:disabled {\n"
               "    background-color: %5;\n"
               "    color: %6;\n"
               "    border: 1px solid transparent;\n"
               "    border-radius: 18px;\n"
               "}\n\n")
               .arg(cPrimary, cOnPrimary, cPrimaryHover, cPrimaryPressed, cDisabledBg, cDisabledText);

    // Destructive / Danger Pill Buttons (m3Role="danger", constant 18px pill radius)
    qss += QStringLiteral(
               "QPushButton[m3Role=\"danger\"], QToolButton[m3Role=\"danger\"] {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %1;\n"
               "    border-radius: 18px;\n"
               "    font-weight: 600;\n"
               "    padding: 7px 16px;\n"
               "}\n"
               "QPushButton[m3Role=\"danger\"]:hover, QToolButton[m3Role=\"danger\"]:hover {\n"
               "    background-color: %3;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 18px;\n"
               "}\n"
               "QPushButton[m3Role=\"danger\"]:pressed, QToolButton[m3Role=\"danger\"]:pressed {\n"
               "    background-color: %4;\n"
               "    border: 1px solid %4;\n"
               "    border-radius: 18px;\n"
               "}\n\n")
               .arg(cErrorContainer, cOnErrorContainer, cDangerHover, cDangerPressed);

    // GroupBox sections (16px radius)
    qss += QStringLiteral(
               "QGroupBox {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 16px;\n"
               "    margin-top: 22px;\n"
               "    padding: 16px 14px 14px 14px;\n"
               "}\n"
               "QGroupBox::title {\n"
               "    subcontrol-origin: margin;\n"
               "    subcontrol-position: top left;\n"
               "    left: 14px;\n"
               "    top: 2px;\n"
               "    padding: 0px 6px;\n"
               "    color: %2;\n"
               "    font-weight: 600;\n"
               "    background: transparent;\n"
               "}\n\n")
               .arg(cCard, cOnSurface, cBorder);

    // Inputs: LineEdit, TextEdit, ComboBox, SpinBox (constant 12px radius)
    qss += QStringLiteral(
               "QLineEdit, QPlainTextEdit, QTextEdit, QComboBox, QSpinBox, QDoubleSpinBox {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 12px;\n"
               "    padding: 6px 10px;\n"
               "    selection-background-color: %4;\n"
               "    selection-color: %5;\n"
               "}\n"
               "QLineEdit:hover, QPlainTextEdit:hover, QTextEdit:hover,\n"
               "QComboBox:hover, QSpinBox:hover, QDoubleSpinBox:hover {\n"
               "    border-color: %6;\n"
               "    border-radius: 12px;\n"
               "}\n"
               "QLineEdit:focus, QPlainTextEdit:focus, QTextEdit:focus,\n"
               "QComboBox:focus, QSpinBox:focus, QDoubleSpinBox:focus {\n"
               "    border: 1px solid %7;\n"
               "    border-radius: 12px;\n"
               "}\n"
               "QLineEdit:disabled, QPlainTextEdit:disabled, QTextEdit:disabled,\n"
               "QComboBox:disabled, QSpinBox:disabled, QDoubleSpinBox:disabled {\n"
               "    background-color: %8;\n"
               "    color: %9;\n"
               "    border-color: %10;\n"
               "    border-radius: 12px;\n"
               "}\n"
               "QComboBox::drop-down {\n"
               "    border: none;\n"
               "    width: 24px;\n"
               "    background: transparent;\n"
               "}\n"
               "QComboBox QAbstractItemView {\n"
               "    background-color: %11;\n"
               "    color: %2;\n"
               "    border: 1px solid %12;\n"
               "    border-radius: 12px;\n"
               "    padding: 4px;\n"
               "    outline: 0;\n"
               "    selection-background-color: %4;\n"
               "    selection-color: %5;\n"
               "}\n"
               "QSpinBox::up-button, QSpinBox::down-button,\n"
               "QDoubleSpinBox::up-button, QDoubleSpinBox::down-button {\n"
               "    background: transparent;\n"
               "    border: none;\n"
               "    width: 20px;\n"
               "}\n\n")
               .arg(cInputBg, cOnSurface, cOutlineVariant, cPrimaryContainer, cOnPrimaryContainer, cOutline, cPrimary, cDisabledBg,
                    cDisabledText, cDisabledBorder, cElevated, cBorder);

    // Sliders (constant 8px circular handle radius)
    qss += QStringLiteral(
               "QSlider::groove:horizontal {\n"
               "    height: 6px;\n"
               "    border-radius: 3px;\n"
               "    background-color: %1;\n"
               "}\n"
               "QSlider::sub-page:horizontal {\n"
               "    height: 6px;\n"
               "    border-radius: 3px;\n"
               "    background-color: %2;\n"
               "}\n"
               "QSlider::add-page:horizontal {\n"
               "    height: 6px;\n"
               "    border-radius: 3px;\n"
               "    background-color: %1;\n"
               "}\n"
               "QSlider::handle:horizontal {\n"
               "    width: 16px;\n"
               "    height: 16px;\n"
               "    margin: -5px 0px;\n"
               "    border-radius: 8px;\n"
               "    background-color: %2;\n"
               "    border: 2px solid %3;\n"
               "}\n"
               "QSlider::handle:horizontal:hover {\n"
               "    background-color: %4;\n"
               "    border-radius: 8px;\n"
               "}\n"
               "QSlider::handle:horizontal:pressed {\n"
               "    background-color: %5;\n"
               "    border-radius: 8px;\n"
               "}\n"
               "QSlider::groove:vertical {\n"
               "    width: 6px;\n"
               "    border-radius: 3px;\n"
               "    background-color: %1;\n"
               "}\n"
               "QSlider::add-page:vertical {\n"
               "    width: 6px;\n"
               "    border-radius: 3px;\n"
               "    background-color: %2;\n"
               "}\n"
               "QSlider::sub-page:vertical {\n"
               "    width: 6px;\n"
               "    border-radius: 3px;\n"
               "    background-color: %1;\n"
               "}\n"
               "QSlider::handle:vertical {\n"
               "    width: 16px;\n"
               "    height: 16px;\n"
               "    margin: 0px -5px;\n"
               "    border-radius: 8px;\n"
               "    background-color: %2;\n"
               "    border: 2px solid %3;\n"
               "}\n"
               "QSlider::handle:vertical:hover {\n"
               "    background-color: %4;\n"
               "    border-radius: 8px;\n"
               "}\n\n")
               .arg(cSurfaceHighest, cPrimary, cOnPrimary, cPrimaryHover, cPrimaryPressed);

    // CheckBoxes & RadioButtons
    qss += QStringLiteral(
               "QCheckBox, QRadioButton {\n"
               "    color: %1;\n"
               "    spacing: 8px;\n"
               "    background: transparent;\n"
               "}\n"
               "QCheckBox:disabled, QRadioButton:disabled {\n"
               "    color: %2;\n"
               "}\n"
               "QCheckBox::indicator {\n"
               "    width: 18px;\n"
               "    height: 18px;\n"
               "    border-radius: 5px;\n"
               "    border: 1px solid %3;\n"
               "    background-color: %4;\n"
               "}\n"
               "QCheckBox::indicator:hover {\n"
               "    border-color: %5;\n"
               "    border-radius: 5px;\n"
               "}\n"
               "QCheckBox::indicator:checked {\n"
               "    background-color: %5;\n"
               "    border-color: %5;\n"
               "    border-radius: 5px;\n"
               "}\n"
               "QRadioButton::indicator {\n"
               "    width: 18px;\n"
               "    height: 18px;\n"
               "    border-radius: 9px;\n"
               "    border: 1px solid %3;\n"
               "    background-color: %4;\n"
               "}\n"
               "QRadioButton::indicator:hover {\n"
               "    border-color: %5;\n"
               "    border-radius: 9px;\n"
               "}\n"
               "QRadioButton::indicator:checked {\n"
               "    background-color: %5;\n"
               "    border: 4px solid %6;\n"
               "    border-radius: 9px;\n"
               "}\n\n")
               .arg(cOnSurface, cDisabledText, cOutline, cSurfaceLow, cPrimary, cPrimaryContainer);

    // Tabs (constant 14px pill tab radius)
    qss += QStringLiteral(
               "QTabWidget::pane {\n"
               "    background-color: %1;\n"
               "    border: 1px solid %2;\n"
               "    border-radius: 16px;\n"
               "    padding: 8px;\n"
               "    top: -1px;\n"
               "}\n"
               "QTabBar::tab {\n"
               "    background-color: transparent;\n"
               "    color: %3;\n"
               "    border: 1px solid transparent;\n"
               "    border-radius: 14px;\n"
               "    padding: 7px 14px;\n"
               "    margin-right: 4px;\n"
               "}\n"
               "QTabBar::tab:hover {\n"
               "    background-color: %4;\n"
               "    color: %5;\n"
               "    border-radius: 14px;\n"
               "}\n"
               "QTabBar::tab:selected {\n"
               "    background-color: %6;\n"
               "    color: %7;\n"
               "    border-color: %2;\n"
               "    font-weight: 600;\n"
               "    border-radius: 14px;\n"
               "}\n\n")
               .arg(cCard, cBorder, cOnSurfaceVariant, cStateHover, cOnSurface, cPrimaryContainer, cOnPrimaryContainer);

    // ScrollBars
    qss += QStringLiteral(
               "QScrollBar:vertical {\n"
               "    background: transparent;\n"
               "    width: 10px;\n"
               "    margin: 2px;\n"
               "}\n"
               "QScrollBar::handle:vertical {\n"
               "    background-color: %1;\n"
               "    border-radius: 4px;\n"
               "    min-height: 28px;\n"
               "    margin: 1px;\n"
               "}\n"
               "QScrollBar::handle:vertical:hover {\n"
               "    background-color: %2;\n"
               "    border-radius: 4px;\n"
               "}\n"
               "QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical,\n"
               "QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical {\n"
               "    background: none;\n"
               "    border: none;\n"
               "    height: 0px;\n"
               "}\n"
               "QScrollBar:horizontal {\n"
               "    background: transparent;\n"
               "    height: 10px;\n"
               "    margin: 2px;\n"
               "}\n"
               "QScrollBar::handle:horizontal {\n"
               "    background-color: %1;\n"
               "    border-radius: 4px;\n"
               "    min-width: 28px;\n"
               "    margin: 1px;\n"
               "}\n"
               "QScrollBar::handle:horizontal:hover {\n"
               "    background-color: %2;\n"
               "    border-radius: 4px;\n"
               "}\n"
               "QScrollBar::add-line:horizontal, QScrollBar::sub-line:horizontal,\n"
               "QScrollBar::add-page:horizontal, QScrollBar::sub-page:horizontal {\n"
               "    background: none;\n"
               "    border: none;\n"
               "    width: 0px;\n"
               "}\n\n")
               .arg(cScrollHandle, cScrollHandleHover);

    // Menus & ToolTips (12px radius elevated tier)
    qss += QStringLiteral(
               "QMenu {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 12px;\n"
               "    padding: 6px;\n"
               "}\n"
               "QMenu::item {\n"
               "    background: transparent;\n"
               "    color: %2;\n"
               "    padding: 7px 24px 7px 12px;\n"
               "    border-radius: 8px;\n"
               "    margin: 1px 0px;\n"
               "}\n"
               "QMenu::item:selected {\n"
               "    background-color: %4;\n"
               "    color: %5;\n"
               "    border-radius: 8px;\n"
               "}\n"
               "QMenu::item:disabled {\n"
               "    color: %6;\n"
               "}\n"
               "QMenu::separator {\n"
               "    height: 1px;\n"
               "    background-color: %7;\n"
               "    margin: 4px 10px;\n"
               "}\n\n"
               "QToolTip {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: 1px solid %3;\n"
               "    border-radius: 12px;\n"
               "    padding: 6px 10px;\n"
               "}\n\n")
               .arg(cElevated, cOnSurface, cBorder, cPrimaryContainer, cOnPrimaryContainer, cDisabledText, cOutlineVariant);

    // Item Views: TreeView, TableView, ListView (Tier-3 tonal container for readability)
    qss += QStringLiteral(
               "QTreeView, QTableView, QListView {\n"
               "    background-color: %1;\n"
               "    alternate-background-color: %2;\n"
               "    color: %3;\n"
               "    border: 1px solid %4;\n"
               "    border-radius: 16px;\n"
               "    outline: 0;\n"
               "    padding: 4px;\n"
               "}\n"
               "QTreeView::item, QTableView::item, QListView::item {\n"
               "    padding: 5px 8px;\n"
               "    border-radius: 8px;\n"
               "}\n"
               "QTreeView::item:hover, QTableView::item:hover, QListView::item:hover {\n"
               "    background-color: %5;\n"
               "    border-radius: 8px;\n"
               "}\n"
               "QTreeView::item:selected, QTableView::item:selected, QListView::item:selected {\n"
               "    background-color: %6;\n"
               "    color: %7;\n"
               "    border-radius: 8px;\n"
               "}\n"
               "QHeaderView::section {\n"
               "    background-color: %8;\n"
               "    color: %9;\n"
               "    border: none;\n"
               "    border-bottom: 1px solid %10;\n"
               "    padding: 6px 10px;\n"
               "    font-weight: 600;\n"
               "}\n\n")
               .arg(cTonal, cSurfaceLow, cOnSurface, cBorder, cStateHover, cPrimaryContainer, cOnPrimaryContainer, cSurfaceHigh,
                    cOnSurfaceVariant, cOutlineVariant);

    // InstanceView: explicitly transparent so MainWindow's wallpaper canvas breathes behind cards
    qss += QStringLiteral(
               "InstanceView {\n"
               "    background: transparent;\n"
               "    background-color: transparent;\n"
               "    border: none;\n"
               "    border-radius: 0px;\n"
               "    padding: 0px;\n"
               "}\n"
               "InstanceView::viewport,\n"
               "InstanceView QWidget#qt_scrollarea_viewport {\n"
               "    background: transparent;\n"
               "    background-color: transparent;\n"
               "    border: none;\n"
               "}\n\n");

    // ProgressBar, Splitter, and Dividers
    qss += QStringLiteral(
               "QProgressBar {\n"
               "    background-color: %1;\n"
               "    color: %2;\n"
               "    border: none;\n"
               "    border-radius: 6px;\n"
               "    text-align: center;\n"
               "    min-height: 12px;\n"
               "}\n"
               "QProgressBar::chunk {\n"
               "    background-color: %3;\n"
               "    border-radius: 6px;\n"
               "}\n"
               "QSplitter::handle {\n"
               "    background: transparent;\n"
               "}\n"
               "QFrame[frameShape=\"4\"], QFrame[frameShape=\"5\"] {\n"
               "    color: %4;\n"
               "}\n")
               .arg(cSurfaceHighest, cOnSurface, cPrimary, cOutlineVariant);

    // Unused variable guard for cardHoverColor (used for card-hover styling on hoverable cards)
    qss += QStringLiteral(
               "\nQWidget[m3Surface=\"card\"]:hover, QFrame[m3Surface=\"card\"]:hover {\n"
               "    background-color: %1;\n"
               "    border-radius: 20px;\n"
               "}\n")
               .arg(cCardHover);

    return qss;
}

}  // namespace AxelStyleSheet
