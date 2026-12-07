// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2024 Tayou <git@tayou.org>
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
 *
 * This file incorporates work covered by the following copyright and
 * permission notice:
 *
 *      Copyright 2013-2021 MultiMC Contributors
 *
 *      Licensed under the Apache License, Version 2.0 (the "License");
 *      you may not use this file except in compliance with the License.
 *      You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 *      Unless required by applicable law or agreed to in writing, software
 *      distributed under the License is distributed on an "AS IS" BASIS,
 *      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *      See the License for the specific language governing permissions and
 *      limitations under the License.
 */
#include "BrightTheme.h"

#include <QObject>

#include "ui/themes/AxelStyleSheet.h"
#include "ui/themes/MaterialPalette.h"
#include "ui/themes/ThemeManager.h"

BrightTheme::BrightTheme(ThemeManager* themeManager) : m_themeManager(themeManager) {}

QString BrightTheme::id()
{
    return QStringLiteral("bright");
}

QString BrightTheme::name()
{
    return QObject::tr("Bright");
}

QPalette BrightTheme::colorScheme()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Light)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Light), MaterialMode::Light);
    return MaterialPalette::toQPalette(tokens);
}

double BrightTheme::fadeAmount()
{
    return 0.5;
}

QColor BrightTheme::fadeColor()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Light)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Light), MaterialMode::Light);
    return tokens.surface;
}

bool BrightTheme::hasStyleSheet()
{
    return true;
}

QString BrightTheme::appStyleSheet()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Light)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Light), MaterialMode::Light);
    const bool reducedTransparency = m_themeManager && m_themeManager->isReducedTransparency();
    return AxelStyleSheet::generate(tokens, reducedTransparency);
}

QString BrightTheme::tooltip()
{
    return QObject::tr("Axel Frosted Bright theme with dynamic Material You accents.");
}

LogColors BrightTheme::logColorScheme()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Light)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Light), MaterialMode::Light);
    return MaterialPalette::toLogColors(tokens);
}
