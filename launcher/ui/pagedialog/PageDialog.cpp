/* Copyright 2013-2021 MultiMC Contributors
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "PageDialog.h"

#include <QDialogButtonBox>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPushButton>
#include <QScreen>
#include <QStyle>
#include <QVBoxLayout>

#include "Application.h"
#include "settings/SettingsObject.h"

#include "ui/themes/ThemeManager.h"
#include "ui/themes/WallpaperBackdrop.h"
#include "ui/widgets/FramelessWindowChrome.h"
#include "ui/widgets/PageContainer.h"

PageDialog::PageDialog(BasePageProvider* pageProvider, QString defaultId, QWidget* parent) : QDialog(parent)
{
    setWindowTitle(pageProvider->dialogTitle());
    m_container = new PageContainer(pageProvider, std::move(defaultId), this);

    auto* mainLayout = new QVBoxLayout(this);

    if (FramelessWindowChrome::shouldEnable()) {
        m_framelessChrome = new FramelessWindowChrome(this, this);
        if (m_framelessChrome->isActive()) {
            m_titleBar = new FrostedTitleBar(this);
            m_titleBar->setTargetWindow(this);
            m_titleBar->setWindowControlsVisible(false, true, true);
            m_titleBar->setCornerRadius(m_framelessChrome->currentCornerRadius());
            mainLayout->addWidget(m_titleBar);

            connect(m_framelessChrome, &FramelessWindowChrome::cornerRadiusChanged, this, [this](qreal radius) {
                if (m_titleBar) {
                    m_titleBar->setCornerRadius(radius);
                }
                update();
            });
        }
    }

    auto* focusStealer = new QPushButton(this);
    mainLayout->addWidget(focusStealer);
    focusStealer->setDefault(true);
    focusStealer->hide();

    mainLayout->addWidget(m_container);
    mainLayout->setSpacing(0);
    mainLayout->setContentsMargins(0, 0, 0, 0);

    setLayout(mainLayout);

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Help | QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    auto* okButton = buttons->button(QDialogButtonBox::Ok);
    okButton->setText(tr("&OK"));
    okButton->setProperty("m3Role", QStringLiteral("primary"));
    if (auto* st = okButton->style()) {
        st->unpolish(okButton);
        st->polish(okButton);
    }
    buttons->button(QDialogButtonBox::Cancel)->setText(tr("&Cancel"));
    buttons->button(QDialogButtonBox::Help)->setText(tr("Help"));
    buttons->setContentsMargins(0, 0, 6, 6);
    m_container->addButtons(buttons);

    connect(okButton, &QPushButton::clicked, this, &PageDialog::accept);
    connect(buttons->button(QDialogButtonBox::Cancel), &QPushButton::clicked, this, &PageDialog::reject);
    connect(buttons->button(QDialogButtonBox::Help), &QPushButton::clicked, m_container, &PageContainer::help);

    updateAxelChrome();
    if (APPLICATION && APPLICATION->themeManager()) {
        auto* tm = APPLICATION->themeManager();
        connect(tm, &ThemeManager::themeChanged, this, [this] { updateAxelChrome(); });
        connect(tm->wallpaperBackdrop(), &WallpaperBackdrop::backdropChanged, this, [this] {
            if (m_titleBar) {
                m_titleBar->update();
            }
            update();
        });
    }

    restoreGeometry(QByteArray::fromBase64(APPLICATION->settings()->get("PagedGeometry").toString().toUtf8()));

    if (const QScreen* scr = screen() ? screen() : QGuiApplication::primaryScreen()) {
        const QRect avail = scr->availableGeometry();
        const int maxW = qMax(640, static_cast<int>(avail.width() * 0.90));
        const int maxH = qMax(480, static_cast<int>(avail.height() * 0.88));
        if (width() > maxW || height() > maxH) {
            resize(qMin(width(), maxW), qMin(height(), maxH));
        }
    }
}

void PageDialog::updateAxelChrome()
{
    auto* tm = APPLICATION ? APPLICATION->themeManager() : nullptr;
    if (m_titleBar && tm) {
        m_titleBar->setTokens(tm->materialTokens());
        m_titleBar->setBackdrop(tm->isAxelThemeActive() ? tm->wallpaperBackdrop() : nullptr, tm->isReducedTransparency());
        m_titleBar->setCornerRadius(m_framelessChrome ? m_framelessChrome->currentCornerRadius() : 0.0);
        m_titleBar->update();
    }
    update();
}

void PageDialog::paintEvent(QPaintEvent* event)
{
    auto* tm = APPLICATION ? APPLICATION->themeManager() : nullptr;
    if (!tm || !tm->isAxelThemeActive()) {
        QDialog::paintEvent(event);
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRect r = rect();
    const bool frameless = m_framelessChrome && m_framelessChrome->isActive();
    if (frameless) {
        painter.setCompositionMode(QPainter::CompositionMode_Source);
        painter.fillRect(r, Qt::transparent);
        painter.setCompositionMode(QPainter::CompositionMode_SourceOver);
        painter.setClipPath(m_framelessChrome->clipPath(QRectF(r)));
    }

    const auto& tokens = tm->materialTokens();
    if (tm->isReducedTransparency()) {
        painter.fillRect(r, tokens.surface);
    } else {
        tm->wallpaperBackdrop()->paintBackdrop(&painter, r, tokens.scrim, tm->bgScrimOpacity(), tokens.viewportTint);
    }

    if (frameless) {
        painter.setClipping(false);
        m_framelessChrome->paintWindowFrame(&painter, r, tokens);
    }
}

void PageDialog::accept()
{
    if (handleClose())
        QDialog::accept();
}

void PageDialog::closeEvent(QCloseEvent* event)
{
    if (handleClose())
        QDialog::closeEvent(event);
}

bool PageDialog::handleClose()
{
    qDebug() << "Paged dialog close requested";
    if (!m_container->prepareToClose())
        return false;

    qDebug() << "Paged dialog close approved";
    APPLICATION->settings()->set("PagedGeometry", QString::fromUtf8(saveGeometry().toBase64()));
    qDebug() << "Paged dialog geometry saved";

    emit applied();
    return true;
}
