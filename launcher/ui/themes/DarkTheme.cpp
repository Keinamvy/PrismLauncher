// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2024 Tayou <git@tayou.org>
 *  Copyright (C) 2024 TheKodeToad <TheKodeToad@proton.me>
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
#include "DarkTheme.h"

#include <QObject>

#include "ui/themes/AxelStyleSheet.h"
#include "ui/themes/MaterialPalette.h"
#include "ui/themes/ThemeManager.h"

DarkTheme::DarkTheme(ThemeManager* themeManager) : m_themeManager(themeManager) {}

QString DarkTheme::id()
{
    return QStringLiteral("dark");
}

QString DarkTheme::name()
{
    return QObject::tr("Dark");
}

QPalette DarkTheme::colorScheme()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Dark)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Dark), MaterialMode::Dark);
    return MaterialPalette::toQPalette(tokens);
}

double DarkTheme::fadeAmount()
{
    return 0.5;
}

QColor DarkTheme::fadeColor()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Dark)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Dark), MaterialMode::Dark);
    return tokens.surface;
}

bool DarkTheme::hasStyleSheet()
{
    return true;
}

QString DarkTheme::appStyleSheet()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Dark)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Dark), MaterialMode::Dark);
    const bool reducedTransparency = m_themeManager && m_themeManager->isReducedTransparency();
    return AxelStyleSheet::generate(tokens, reducedTransparency);
}

QString DarkTheme::tooltip()
{
    return QObject::tr("Axel Frosted Dark theme with dynamic Material You accents.");
}

LogColors DarkTheme::logColorScheme()
{
    const MaterialTokens tokens =
        m_themeManager ? m_themeManager->tokensForMode(MaterialMode::Dark)
                       : MaterialPalette::generateTokens(MaterialPalette::defaultBrandSeedArgb(MaterialMode::Dark), MaterialMode::Dark);
    return MaterialPalette::toLogColors(tokens);
}
