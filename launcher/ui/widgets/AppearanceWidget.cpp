// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2025 TheKodeToad <TheKodeToad@proton.me>
 *  Copyright (C) 2022 Tayou <git@tayou.org>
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

#include "AppearanceWidget.h"
#include "ui_AppearanceWidget.h"

#include <DesktopServices.h>
#include <QColorDialog>
#include <QFileDialog>
#include <QFileInfo>
#include <QGraphicsOpacityEffect>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QSignalBlocker>
#include <QStandardPaths>
#include <algorithm>
#include "BuildConfig.h"
#include "ui/themes/ITheme.h"
#include "ui/themes/MaterialPalette.h"
#include "ui/themes/ThemeManager.h"
#include "ui/widgets/FramelessWindowChrome.h"

#include <Application.h>
#include "settings/SettingsObject.h"

AppearanceWidget::AppearanceWidget(bool themesOnly, QWidget* parent)
    : QWidget(parent), m_ui(new Ui::AppearanceWidget), m_themesOnly(themesOnly)
{
    m_ui->setupUi(this);

    connect(m_ui->enableCatCheckBox, &QCheckBox::toggled, m_ui->catSettingsBox, &QWidget::setEnabled);

    m_ui->catPreview->setGraphicsEffect(new QGraphicsOpacityEffect(this));

    m_defaultFormat = QTextCharFormat(m_ui->consolePreview->currentCharFormat());

    m_blurDebounceTimer.setSingleShot(true);
    m_blurDebounceTimer.setInterval(20);
    connect(&m_blurDebounceTimer, &QTimer::timeout, this, [] { APPLICATION->themeManager()->updateAppearance(); });

    if (themesOnly) {
        m_ui->catPackLabel->hide();
        m_ui->catPackComboBox->hide();
        m_ui->catPackFolder->hide();
        m_ui->axelSettingsBox->hide();
        m_ui->settingsBox->hide();
        m_ui->consolePreview->hide();
        m_ui->catPreview->hide();
    } else {
        updateFramelessControlState();
        loadSettings();

        updateConsolePreview();
        updateCatPreview();
    }

    connect(m_ui->fontSizeBox, &QSpinBox::valueChanged, this, &AppearanceWidget::updateConsolePreview);
    connect(m_ui->consoleFont, &QFontComboBox::currentFontChanged, this, &AppearanceWidget::updateConsolePreview);

    connect(m_ui->iconsComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyIconTheme);
    connect(m_ui->widgetStyleComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyWidgetTheme);
    connect(m_ui->catPackComboBox, &QComboBox::currentIndexChanged, this, &AppearanceWidget::applyCatTheme);
    connect(m_ui->catOpacitySlider, &QAbstractSlider::valueChanged, this, &AppearanceWidget::updateCatPreview);

    connect(m_ui->wallpaperBrowseButton, &QPushButton::clicked, this, &AppearanceWidget::browseWallpaper);
    connect(m_ui->wallpaperClearButton, &QPushButton::clicked, this, &AppearanceWidget::clearWallpaper);
    connect(m_ui->wallpaperBlurSlider, &QAbstractSlider::valueChanged, this, [this](int value) {
        m_ui->wallpaperBlurValueLabel->setText(tr("%1 px").arg(value));
        APPLICATION->settings()->set("WallpaperBlurRadius", value);
        m_blurDebounceTimer.start();
    });
    connect(m_ui->glassOpacitySlider, &QAbstractSlider::valueChanged, this, [this](int value) {
        m_ui->glassOpacityValueLabel->setText(tr("%1%").arg(value));
        APPLICATION->settings()->set("GlassOpacity", value);
        APPLICATION->themeManager()->updateAppearance();
    });
    connect(m_ui->bgScrimOpacitySlider, &QAbstractSlider::valueChanged, this, [this](int value) {
        m_ui->bgScrimOpacityValueLabel->setText(tr("%1%").arg(value));
        APPLICATION->settings()->set("BgScrimOpacity", value);
        APPLICATION->themeManager()->updateAppearance();
    });
    connect(m_ui->materialAutoSeedCheckBox, &QCheckBox::toggled, this, [this](bool checked) {
        m_ui->materialSeedColorButton->setEnabled(!checked);
        APPLICATION->settings()->set("MaterialAutoSeed", checked);
        APPLICATION->themeManager()->updateAppearance();
    });
    connect(m_ui->materialSeedColorButton, &QPushButton::clicked, this, &AppearanceWidget::pickSeedColor);
    connect(m_ui->reducedTransparencyCheckBox, &QCheckBox::toggled, this, [](bool checked) {
        APPLICATION->settings()->set("ReducedTransparency", checked);
        APPLICATION->themeManager()->updateAppearance();
    });
    connect(m_ui->reducedMotionCheckBox, &QCheckBox::toggled, this, [](bool checked) {
        APPLICATION->settings()->set("ReducedMotion", checked);
        APPLICATION->themeManager()->updateAppearance();
    });
    connect(m_ui->linuxFramelessWindowCheckBox, &QCheckBox::toggled, this,
            [](bool checked) { APPLICATION->settings()->set("LinuxFramelessWindow", checked); });

    connect(APPLICATION->themeManager(), &ThemeManager::themeChanged, this, [this] {
        if (!m_themesOnly) {
            updateConsolePreview();
            updateSeedColorButton();
        }
    });

    connect(m_ui->iconsFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getIconThemesFolder().path()); });
    connect(m_ui->widgetStyleFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getApplicationThemesFolder().path()); });
    connect(m_ui->catPackFolder, &QPushButton::clicked, this,
            [] { DesktopServices::openPath(APPLICATION->themeManager()->getCatPacksFolder().path()); });
    connect(m_ui->reloadThemesButton, &QPushButton::clicked, this, [this] {
        m_themeSettingsLoaded = false;
        loadThemeSettings();
    });
}

AppearanceWidget::~AppearanceWidget()
{
    delete m_ui;
}

void AppearanceWidget::applySettings()
{
    SettingsObject* settings = APPLICATION->settings();
    QString consoleFontFamily = m_ui->consoleFont->currentFont().family();
    settings->set("ConsoleFont", consoleFontFamily);
    settings->set("ConsoleFontSize", m_ui->fontSizeBox->value());
    const bool catEnabled = m_ui->enableCatCheckBox->isChecked();
    settings->set("EnableCat", catEnabled);
    if (!catEnabled) {
        settings->set("TheCat", false);
    }
    settings->set("CatOpacity", m_ui->catOpacitySlider->value());
    auto catFit = m_ui->catFitComboBox->currentIndex();
    settings->set("CatFit", catFit == 0 ? "fit" : catFit == 1 ? "fill" : "strech");

    if (!m_themesOnly) {
        const bool hadPendingBlur = m_blurDebounceTimer.isActive();
        m_blurDebounceTimer.stop();

        settings->set("WallpaperPath", m_ui->wallpaperPathEdit->text().trimmed());
        settings->set("WallpaperBlurRadius", m_ui->wallpaperBlurSlider->value());
        settings->set("GlassOpacity", m_ui->glassOpacitySlider->value());
        settings->set("BgScrimOpacity", m_ui->bgScrimOpacitySlider->value());
        settings->set("MaterialAutoSeed", m_ui->materialAutoSeedCheckBox->isChecked());
        settings->set("MaterialSeedColor", m_seedColor.isValid() ? m_seedColor.name(QColor::HexRgb) : QString());
        settings->set("ReducedTransparency", m_ui->reducedTransparencyCheckBox->isChecked());
        settings->set("ReducedMotion", m_ui->reducedMotionCheckBox->isChecked());
#ifdef Q_OS_LINUX
        if (FramelessWindowChrome::isSupported()) {
            settings->set("LinuxFramelessWindow", m_ui->linuxFramelessWindowCheckBox->isChecked());
        }
#endif

        if (hadPendingBlur) {
            APPLICATION->themeManager()->updateAppearance();
        }
    }
}

void AppearanceWidget::loadSettings()
{
    SettingsObject* settings = APPLICATION->settings();
    QString fontFamily = settings->get("ConsoleFont").toString();
    QFont consoleFont(fontFamily);
    m_ui->consoleFont->setCurrentFont(consoleFont);

    bool conversionOk = true;
    int fontSize = settings->get("ConsoleFontSize").toInt(&conversionOk);
    if (!conversionOk) {
        fontSize = 11;
    }
    m_ui->fontSizeBox->setValue(fontSize);

    m_ui->enableCatCheckBox->setChecked(settings->get("EnableCat").toBool());
    m_ui->catOpacitySlider->setValue(settings->get("CatOpacity").toInt());

    auto catFit = settings->get("CatFit").toString();
    m_ui->catFitComboBox->setCurrentIndex(catFit == "fit" ? 0 : catFit == "fill" ? 1 : 2);

    const QSignalBlocker blurBlocker(m_ui->wallpaperBlurSlider);
    const QSignalBlocker glassBlocker(m_ui->glassOpacitySlider);
    const QSignalBlocker scrimBlocker(m_ui->bgScrimOpacitySlider);
    const QSignalBlocker autoSeedBlocker(m_ui->materialAutoSeedCheckBox);
    const QSignalBlocker reducedTransBlocker(m_ui->reducedTransparencyCheckBox);
    const QSignalBlocker reducedMotionBlocker(m_ui->reducedMotionCheckBox);
    const QSignalBlocker framelessBlocker(m_ui->linuxFramelessWindowCheckBox);

    const QString wallpaperPath = settings->get("WallpaperPath").toString();
    m_ui->wallpaperPathEdit->setText(wallpaperPath);
    m_ui->wallpaperClearButton->setEnabled(!wallpaperPath.isEmpty());

    bool blurOk = true;
    int blurRadius = settings->get("WallpaperBlurRadius").toInt(&blurOk);
    if (!blurOk) {
        blurRadius = 20;
    }
    m_ui->wallpaperBlurSlider->setValue(std::clamp(blurRadius, 0, 40));

    bool glassOk = true;
    int glassOpacity = settings->get("GlassOpacity").toInt(&glassOk);
    if (!glassOk) {
        glassOpacity = 72;
    }
    m_ui->glassOpacitySlider->setValue(std::clamp(glassOpacity, 40, 95));

    bool scrimOk = true;
    int scrimOpacity = settings->get("BgScrimOpacity").toInt(&scrimOk);
    if (!scrimOk) {
        scrimOpacity = 45;
    }
    m_ui->bgScrimOpacitySlider->setValue(std::clamp(scrimOpacity, 0, 80));

    updateAxelSliderLabels();

    const bool autoSeed = settings->get("MaterialAutoSeed").toBool();
    m_ui->materialAutoSeedCheckBox->setChecked(autoSeed);
    m_ui->materialSeedColorButton->setEnabled(!autoSeed);

    const QString seedHex = settings->get("MaterialSeedColor").toString().trimmed();
    m_seedColor = seedHex.isEmpty() ? QColor() : QColor(seedHex);
    updateSeedColorButton();

    m_ui->reducedTransparencyCheckBox->setChecked(settings->get("ReducedTransparency").toBool());
    m_ui->reducedMotionCheckBox->setChecked(settings->get("ReducedMotion").toBool());
    m_ui->linuxFramelessWindowCheckBox->setChecked(settings->get("LinuxFramelessWindow").toBool());
}

void AppearanceWidget::retranslateUi()
{
    m_ui->retranslateUi(this);
    if (!m_themesOnly) {
        updateAxelSliderLabels();
        updateSeedColorButton();
        updateFramelessControlState();
    }
}

void AppearanceWidget::applyIconTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalIconTheme = settings->get("IconTheme").toString();
    auto newIconTheme = m_ui->iconsComboBox->itemData(index).toString();
    if (originalIconTheme != newIconTheme) {
        settings->set("IconTheme", newIconTheme);
        APPLICATION->themeManager()->applyCurrentlySelectedTheme();
    }
}

void AppearanceWidget::applyWidgetTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalAppTheme = settings->get("ApplicationTheme").toString();
    auto newAppTheme = m_ui->widgetStyleComboBox->itemData(index).toString();
    if (originalAppTheme != newAppTheme) {
        settings->set("ApplicationTheme", newAppTheme);
        APPLICATION->themeManager()->applyCurrentlySelectedTheme();
    }

    updateConsolePreview();
}

void AppearanceWidget::applyCatTheme(int index)
{
    auto settings = APPLICATION->settings();
    auto originalCat = settings->get("BackgroundCat").toString();
    auto newCat = m_ui->catPackComboBox->itemData(index).toString();
    if (originalCat != newCat) {
        settings->set("BackgroundCat", newCat);
    }

    APPLICATION->currentCatChanged(index);
    updateCatPreview();
}

void AppearanceWidget::loadThemeSettings()
{
    if (m_themeSettingsLoaded) {
        return;
    }
    m_themeSettingsLoaded = true;

    APPLICATION->themeManager()->refresh();

    m_ui->iconsComboBox->blockSignals(true);
    m_ui->widgetStyleComboBox->blockSignals(true);
    m_ui->catPackComboBox->blockSignals(true);

    m_ui->iconsComboBox->clear();
    m_ui->widgetStyleComboBox->clear();
    m_ui->catPackComboBox->clear();

    SettingsObject* settings = APPLICATION->settings();

    const QString currentIconTheme = settings->get("IconTheme").toString();
    const auto iconThemes = APPLICATION->themeManager()->getValidIconThemes();

    {
        auto restoreOldIconTheme = qScopeGuard([prev = QIcon::themeName()] { QIcon::setThemeName(prev); });
        const auto sampleIcon = QIcon::fromTheme("appearance");
        for (int i = 0; i < iconThemes.count(); ++i) {
            const IconTheme* theme = iconThemes[i];

            QIcon::setThemeName(theme->id());
            m_ui->iconsComboBox->addItem(sampleIcon.pixmap(32, 32), theme->name(), theme->id());

            if (currentIconTheme == theme->id())
                m_ui->iconsComboBox->setCurrentIndex(i);
        }
    }

    const QString currentTheme = settings->get("ApplicationTheme").toString();
    auto themes = APPLICATION->themeManager()->getValidApplicationThemes();
    for (int i = 0; i < themes.count(); ++i) {
        ITheme* theme = themes[i];

        m_ui->widgetStyleComboBox->addItem(theme->name(), theme->id());

        if (!theme->tooltip().isEmpty())
            m_ui->widgetStyleComboBox->setItemData(i, theme->tooltip(), Qt::ToolTipRole);

        if (currentTheme == theme->id())
            m_ui->widgetStyleComboBox->setCurrentIndex(i);
    }

    if (!m_themesOnly) {
        const QString currentCat = settings->get("BackgroundCat").toString();
        const auto cats = APPLICATION->themeManager()->getValidCatPacks();
        for (int i = 0; i < cats.count(); ++i) {
            const CatPack* cat = cats[i];

            QIcon catIcon = QIcon(QString("%1").arg(cat->path()));
            m_ui->catPackComboBox->addItem(catIcon, cat->name(), cat->id());

            if (currentCat == cat->id())
                m_ui->catPackComboBox->setCurrentIndex(i);
        }
    }

    m_ui->iconsComboBox->blockSignals(false);
    m_ui->widgetStyleComboBox->blockSignals(false);
    m_ui->catPackComboBox->blockSignals(false);
}

void AppearanceWidget::updateConsolePreview()
{
    const LogColors& colors = APPLICATION->themeManager()->getLogColors();

    int fontSize = m_ui->fontSizeBox->value();
    QString fontFamily = m_ui->consoleFont->currentFont().family();
    m_ui->consolePreview->clear();
    m_defaultFormat.setFont(QFont(fontFamily, fontSize));

    auto print = [this, colors](const QString& message, MessageLevel level) {
        QTextCharFormat format(m_defaultFormat);

        QColor bg = colors.background.value(level);
        QColor fg = colors.foreground.value(level);

        if (bg.isValid())
            format.setBackground(bg);

        if (fg.isValid())
            format.setForeground(fg);

        // append a paragraph/line
        auto workCursor = m_ui->consolePreview->textCursor();
        workCursor.movePosition(QTextCursor::End);
        workCursor.insertText(message, format);
        workCursor.insertBlock();
    };

    print(QString("%1 version: %2\n").arg(BuildConfig.LAUNCHER_DISPLAYNAME, BuildConfig.printableVersionString()), MessageLevel::Launcher);

    QDate today = QDate::currentDate();

    if (today.month() == 10 && today.day() == 31)
        print(tr("[ERROR] OOoooOOOoooo! A spooky error!"), MessageLevel::Error);
    else
        print(tr("[ERROR] A spooky error!"), MessageLevel::Error);

    print(tr("[INFO] A harmless message..."), MessageLevel::Info);
    print(tr("[WARN] A not so spooky warning."), MessageLevel::Warning);
    print(tr("[DEBUG] A secret debugging message..."), MessageLevel::Debug);
    print(tr("[FATAL] A terrifying fatal error!"), MessageLevel::Fatal);
}

void AppearanceWidget::updateCatPreview()
{
    QIcon catPackIcon(APPLICATION->themeManager()->getCatPack());
    m_ui->catPreview->setIcon(catPackIcon);

    auto effect = dynamic_cast<QGraphicsOpacityEffect*>(m_ui->catPreview->graphicsEffect());
    if (effect)
        effect->setOpacity(m_ui->catOpacitySlider->value() / 100.0);
}

void AppearanceWidget::browseWallpaper()
{
    const QString currentPath = m_ui->wallpaperPathEdit->text().trimmed();
    QString startDir = currentPath.isEmpty() ? QStandardPaths::writableLocation(QStandardPaths::PicturesLocation)
                                             : QFileInfo(currentPath).absolutePath();
    const QString path = QFileDialog::getOpenFileName(this, tr("Select Wallpaper Image"), startDir,
                                                      tr("Images (*.png *.jpg *.jpeg *.webp)"));
    if (path.isEmpty()) {
        return;
    }

    m_ui->wallpaperPathEdit->setText(path);
    m_ui->wallpaperClearButton->setEnabled(true);
    APPLICATION->settings()->set("WallpaperPath", path);
    APPLICATION->themeManager()->updateAppearance();
}

void AppearanceWidget::clearWallpaper()
{
    if (m_ui->wallpaperPathEdit->text().isEmpty()) {
        return;
    }

    m_ui->wallpaperPathEdit->clear();
    m_ui->wallpaperClearButton->setEnabled(false);
    APPLICATION->settings()->set("WallpaperPath", QString());
    APPLICATION->themeManager()->updateAppearance();
}

void AppearanceWidget::pickSeedColor()
{
    const QColor chosen = QColorDialog::getColor(effectiveSeedColor(), this, tr("Select Accent Seed Color"));
    if (!chosen.isValid()) {
        return;
    }

    m_seedColor = chosen;
    updateSeedColorButton();
    APPLICATION->settings()->set("MaterialSeedColor", m_seedColor.name(QColor::HexRgb));
    APPLICATION->themeManager()->updateAppearance();
}

void AppearanceWidget::updateAxelSliderLabels()
{
    m_ui->wallpaperBlurValueLabel->setText(tr("%1 px").arg(m_ui->wallpaperBlurSlider->value()));
    m_ui->glassOpacityValueLabel->setText(tr("%1%").arg(m_ui->glassOpacitySlider->value()));
    m_ui->bgScrimOpacityValueLabel->setText(tr("%1%").arg(m_ui->bgScrimOpacitySlider->value()));
}

QColor AppearanceWidget::effectiveSeedColor() const
{
    if (m_seedColor.isValid()) {
        return m_seedColor;
    }
    const auto mode = ThemeManager::materialModeForThemeId(APPLICATION->themeManager()->activeThemeId());
    return QColor::fromRgba(MaterialPalette::defaultBrandSeedArgb(mode));
}

void AppearanceWidget::updateSeedColorButton()
{
    const QColor swatchColor =
        m_ui->materialAutoSeedCheckBox->isChecked() ? APPLICATION->themeManager()->materialTokens().primary : effectiveSeedColor();

    constexpr int kSwatchSize = 16;
    QPixmap pixmap(kSwatchSize, kSwatchSize);
    pixmap.fill(Qt::transparent);

    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setBrush(swatchColor);
    QColor border = swatchColor.lightness() > 160 ? QColor(0, 0, 0, 96) : QColor(255, 255, 255, 110);
    painter.setPen(QPen(border, 1.0));
    painter.drawRoundedRect(QRectF(0.5, 0.5, kSwatchSize - 1.0, kSwatchSize - 1.0), 4.0, 4.0);
    painter.end();

    m_ui->materialSeedColorButton->setIcon(QIcon(pixmap));
    m_ui->materialSeedColorButton->setIconSize(QSize(kSwatchSize, kSwatchSize));
    m_ui->materialSeedColorButton->setToolTip(tr("Current accent color: %1").arg(swatchColor.name(QColor::HexRgb).toUpper()));
}

void AppearanceWidget::updateFramelessControlState()
{
#ifndef Q_OS_LINUX
    m_ui->linuxFramelessWindowCheckBox->hide();
#else
    if (!FramelessWindowChrome::isSupported()) {
        m_ui->linuxFramelessWindowCheckBox->setEnabled(false);
        m_ui->linuxFramelessWindowCheckBox->setToolTip(
            tr("Frameless rounded windows require Wayland or a composited X11 desktop."));
    } else {
        m_ui->linuxFramelessWindowCheckBox->setEnabled(true);
        m_ui->linuxFramelessWindowCheckBox->setToolTip(
            tr("Uses a frameless rounded window with a frosted titlebar. Restart required to take effect."));
    }
#endif
}
