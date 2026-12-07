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

#include "OledTheme.h"

#include <QObject>

#include "ui/themes/AxelStyleSheet.h"
#include "ui/themes/MaterialPalette.h"
#include "ui/themes/ThemeManager.h"

OledTheme::OledTheme(ThemeManager* themeManager) : m_themeManager(themeManager) {}

QString OledTheme::id()
{
    return QStringLiteral("oled");
}

QString OledTheme::name()
{
    return QObject::tr("OLED");
}

QString OledTheme::tooltip()
{
    return QObject::tr("Axel Frosted OLED theme with true-black surfaces and dynamic Material You accents.");
}

bool OledTheme::hasStyleSheet()
{
    return true;
}

QString OledTheme::appStyleSheet()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Oled)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Oled), MaterialMode::Oled);
    const bool reducedTransparency = m_themeManager && m_themeManager->isReducedTransparency();
    return AxelStyleSheet::generate(tokens, reducedTransparency);
}

QPalette OledTheme::colorScheme()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Oled)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Oled), MaterialMode::Oled);
    return MaterialPalette::toQPalette(tokens);
}

double OledTheme::fadeAmount()
{
    return 0.5;
}

QColor OledTheme::fadeColor()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Oled)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Oled), MaterialMode::Oled);
    return tokens.surface;
}

LogColors OledTheme::logColorScheme()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Oled)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Oled), MaterialMode::Oled);
    return MaterialPalette::toLogColors(tokens);
}
