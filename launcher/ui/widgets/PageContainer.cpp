// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
 *  Copyright (c) 2022 Jamie Mansfield <jmansfield@cadixdev.org>
 *  Copyright (C) 2023 TheKodeToad <TheKodeToad@proton.me>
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

#include "PageContainer.h"
#include "BuildConfig.h"
#include "PageContainer_p.h"

#include <QDialogButtonBox>
#include <QFontMetrics>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListView>
#include <QPaintEvent>
#include <QPainter>
#include <QPen>
#include <QPushButton>
#include <QScrollArea>
#include <QSortFilterProxyModel>
#include <QStackedLayout>
#include <QStyledItemDelegate>
#include <QUrl>
#include <algorithm>
#include <utility>

#include "settings/SettingsObject.h"

#include "ui/themes/ThemeManager.h"
#include "ui/themes/WallpaperBackdrop.h"
#include "ui/widgets/IconLabel.h"

#include "Application.h"
#include "DesktopServices.h"

namespace {

ThemeManager* activeAxelThemeManager()
{
    if (!APPLICATION) {
        return nullptr;
    }
    auto* tm = APPLICATION->themeManager();
    if (!tm || !tm->isAxelThemeActive()) {
        return nullptr;
    }
    return tm;
}

}  // namespace

QSize PageViewDelegate::sizeHint(const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    QSize size = QStyledItemDelegate::sizeHint(option, index);
    if (activeAxelThemeManager()) {
        size.setHeight(qMax(size.height(), 38));
        size.setWidth(size.width() + 24);
        return size;
    }
    size.setHeight(qMax(size.height(), 32));
    return size;
}

void PageViewDelegate::paint(QPainter* painter, const QStyleOptionViewItem& option, const QModelIndex& index) const
{
    auto* themeManager = activeAxelThemeManager();
    if (!themeManager) {
        QStyledItemDelegate::paint(painter, option, index);
        return;
    }

    const auto& tokens = themeManager->materialTokens();

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);

    // Constant pill radius (height / 2, equivalent to 9999px) across idle, hover, and selected states — no shape-morphing.
    const QRectF pillRect = QRectF(option.rect).adjusted(6.0, 2.0, -6.0, -2.0);
    const qreal pillRadius = pillRect.height() * 0.5;

    const bool selected = option.state.testFlag(QStyle::State_Selected);
    const bool hovered = option.state.testFlag(QStyle::State_MouseOver);
    const bool enabled = option.state.testFlag(QStyle::State_Enabled);

    if (selected) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(tokens.primaryContainer);
        painter->drawRoundedRect(pillRect, pillRadius, pillRadius);
    } else if (hovered && enabled) {
        QColor hoverTint = tokens.onSurface;
        hoverTint.setAlphaF(tokens.isDark ? 0.09f : 0.07f);
        painter->setPen(Qt::NoPen);
        painter->setBrush(hoverTint);
        painter->drawRoundedRect(pillRect, pillRadius, pillRadius);
    }

    if (option.state.testFlag(QStyle::State_HasFocus)) {
        QPen focusPen(tokens.primary, 1.5);
        painter->setPen(focusPen);
        painter->setBrush(Qt::NoBrush);
        const QRectF focusRect = pillRect.adjusted(0.75, 0.75, -0.75, -0.75);
        painter->drawRoundedRect(focusRect, pillRadius, pillRadius);
    }

    const qreal iconPadLeft = 12.0;
    const QSize iconSize = option.decorationSize.isValid() ? option.decorationSize : QSize(pageIconSize, pageIconSize);
    const QIcon icon = qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
    if (!icon.isNull()) {
        const int iconX = static_cast<int>(pillRect.left() + iconPadLeft);
        const int iconY = static_cast<int>(pillRect.top() + (pillRect.height() - iconSize.height()) * 0.5);
        const QIcon::Mode iconMode = !enabled ? QIcon::Disabled : (selected ? QIcon::Selected : QIcon::Normal);
        icon.paint(painter, QRect(iconX, iconY, iconSize.width(), iconSize.height()), Qt::AlignCenter, iconMode);
    }

    const QString text = index.data(Qt::DisplayRole).toString();
    QFont font = option.font;
    if (selected) {
        font.setWeight(QFont::DemiBold);
    }
    painter->setFont(font);

    QColor textColor = selected ? tokens.onPrimaryContainer : tokens.onSurface;
    if (!enabled) {
        textColor.setAlphaF(0.38f);
    }
    painter->setPen(textColor);

    const qreal textLeft = pillRect.left() + iconPadLeft + iconSize.width() + 10.0;
    const qreal textRight = pillRect.right() - 12.0;
    const QRectF textRect(textLeft, pillRect.top(), std::max<qreal>(0.0, textRight - textLeft), pillRect.height());
    const QString elided = QFontMetrics(font).elidedText(text, Qt::ElideRight, static_cast<int>(textRect.width()));
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

    painter->restore();
}

void PageView::paintEvent(QPaintEvent* event)
{
    auto* themeManager = activeAxelThemeManager();
    if (themeManager && viewport()) {
        QPainter bgPainter(viewport());
        bgPainter.setRenderHint(QPainter::Antialiasing, true);

        QWidget* topWin = window();
        const QRect vpRect = viewport()->rect();
        const QPoint offset = topWin ? viewport()->mapTo(topWin, QPoint(0, 0)) : QPoint(0, 0);
        const QSize winSize = topWin ? topWin->size() : vpRect.size();
        const qreal dpr = viewport()->devicePixelRatioF();

        const auto& tokens = themeManager->materialTokens();
        const bool reduced = themeManager->isReducedTransparency();

        themeManager->wallpaperBackdrop()->paintFrostedRegion(&bgPainter, vpRect, offset, winSize, dpr, GlassTier::Chrome,
                                                              tokens.glassChrome, Qt::transparent, tokens.glassSpecular, 0.0, reduced);

        const QColor dividerColor = reduced ? tokens.outlineVariant : tokens.glassBorder;
        if (dividerColor.isValid() && dividerColor.alpha() > 0) {
            bgPainter.setPen(QPen(dividerColor, 1.0));
            const qreal rightX = static_cast<qreal>(vpRect.right()) + 0.5;
            bgPainter.drawLine(QPointF(rightX, 0.0), QPointF(rightX, static_cast<qreal>(vpRect.height())));
        }
        bgPainter.end();
    }

    QListView::paintEvent(event);
}

class PageEntryFilterModel : public QSortFilterProxyModel {
   public:
    explicit PageEntryFilterModel(QObject* parent = nullptr) : QSortFilterProxyModel(parent) {}

   protected:
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override
    {
        const QString pattern = filterRegularExpression().pattern();
        auto* const model = static_cast<PageModel*>(sourceModel());
        auto* const page = model->pages().at(sourceRow);
        if (!page->shouldDisplay()) {
            return false;
        }
        // Regular contents check, then check page-filter.
        return QSortFilterProxyModel::filterAcceptsRow(sourceRow, sourceParent);
    }
};

PageContainer::PageContainer(BasePageProvider* pageProvider, QString defaultId, QWidget* parent)
    : QWidget(parent), m_proxyModel(new PageEntryFilterModel(this)), m_model(new PageModel(this))
{
    createUI();
    useSidebarStyle(true);

    int counter = 0;
    auto pages = pageProvider->getPages();
    for (auto* page : pages) {
        auto* widget = dynamic_cast<QWidget*>(page);
        widget->setParent(this);
        page->stackIndex = m_pageStack->addWidget(widget);
        page->listIndex = counter;
        page->setParentContainer(this);
        counter++;
    }
    m_model->setPages(pages);

    m_proxyModel->setSourceModel(m_model);
    m_proxyModel->setFilterCaseSensitivity(Qt::CaseInsensitive);

    m_pageList->setIconSize(QSize(pageIconSize, pageIconSize));
    m_pageList->setSelectionMode(QAbstractItemView::SingleSelection);
    m_pageList->setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    m_pageList->setSizeAdjustPolicy(QAbstractScrollArea::AdjustToContents);
    m_pageList->setModel(m_proxyModel);
    connect(m_pageList->selectionModel(), &QItemSelectionModel::currentRowChanged, this, &PageContainer::currentChanged);
    m_pageStack->setStackingMode(QStackedLayout::StackOne);
    m_pageList->setFocus();
    selectPage(std::move(defaultId));

    applyAxelTheme();
    if (APPLICATION && APPLICATION->themeManager()) {
        auto* tm = APPLICATION->themeManager();
        connect(tm, &ThemeManager::themeChanged, this, [this] { applyAxelTheme(); });
        connect(tm->wallpaperBackdrop(), &WallpaperBackdrop::backdropChanged, this, [this] {
            if (m_pageList && m_pageList->viewport()) {
                m_pageList->viewport()->update();
            }
        });
    }
}

bool PageContainer::selectPage(QString pageId)
{
    // now find what we want to have selected...
    auto* page = m_model->findPageEntryById(pageId);
    QModelIndex index;
    if (page) {
        index = m_proxyModel->mapFromSource(m_model->index(page->listIndex));
    }
    if (!index.isValid()) {
        index = m_proxyModel->index(0, 0);
    }
    if (index.isValid()) {
        m_pageList->setCurrentIndex(index);
        return true;
    }
    return false;
}

BasePage* PageContainer::getPage(QString pageId)
{
    return m_model->findPageEntryById(pageId);
}

BasePage* PageContainer::selectedPage() const
{
    return m_currentPage;
}

const QList<BasePage*>& PageContainer::getPages() const
{
    return m_model->pages();
}

void PageContainer::refreshContainer()
{
    m_proxyModel->invalidate();
    if (!m_currentPage->shouldDisplay()) {
        auto index = m_proxyModel->index(0, 0);
        if (index.isValid()) {
            m_pageList->setCurrentIndex(index);
        } else {
            // FIXME: unhandled corner case: what to do when there's no page to select?
        }
    }
}

void PageContainer::createUI()
{
    m_pageStack = new QStackedLayout;
    m_pageList = new PageView;
    m_header = new QLabel();

    QFont headerLabelFont = m_header->font();
    headerLabelFont.setBold(true);
    const int pointSize = headerLabelFont.pointSize();
    if (pointSize > 0) {
        headerLabelFont.setPointSize(pointSize + 2);
    }
    m_header->setFont(headerLabelFont);

    auto* headerHLayout = new QHBoxLayout;
    headerHLayout->addWidget(m_header);
    headerHLayout->setContentsMargins(0, 6, 0, 0);

    m_pageStack->setContentsMargins(0, 0, 0, 0);
    m_pageStack->addWidget(new QWidget(this));

    m_layout = new QGridLayout;
    m_layout->addLayout(headerHLayout, 0, 1, 1, 1);
    m_layout->addWidget(m_pageList, 0, 0, 3, 1);
    m_layout->addLayout(m_pageStack, 1, 1, 1, 1);
    m_layout->setColumnStretch(1, 4);
    m_layout->setContentsMargins(0, 0, 0, 0);
    setLayout(m_layout);
}

void PageContainer::retranslate()
{
    if (m_currentPage) {
        m_header->setText(m_currentPage->displayName());
    }

    for (auto* page : m_model->pages()) {
        page->retranslate();
    }
}

void PageContainer::addButtons(QWidget* buttons)
{
    m_layout->addWidget(buttons, 2, 1, 1, 2);
}

void PageContainer::addButtons(QLayout* buttons)
{
    m_layout->addLayout(buttons, 2, 1, 1, 2);
}

void PageContainer::useSidebarStyle(bool sidebar)
{
    m_pageList->setProperty("_kde_side_panel_view", sidebar);
}

void PageContainer::showPage(int row)
{
    if (m_currentPage) {
        m_currentPage->closed();
        if (m_saveOnPageChange) {
            m_currentPage->apply();
        }
    }
    if (row != -1) {
        m_currentPage = m_model->pages().at(row);
    } else {
        m_currentPage = nullptr;
    }
    if (m_currentPage) {
        m_pageStack->setCurrentIndex(m_currentPage->stackIndex);
        m_header->setText(m_currentPage->displayName());
        m_currentPage->opened();
    } else {
        m_pageStack->setCurrentIndex(0);
        m_header->setText(QString());
    }
}

void PageContainer::help()
{
    if (m_currentPage) {
        QString pageId = m_currentPage->helpPage();
        if (pageId.isEmpty()) {
            return;
        }
        DesktopServices::openUrl(QUrl(BuildConfig.HELP_URL.arg(pageId)));
    }
}

void PageContainer::currentChanged(const QModelIndex& current)
{
    int selectedIndex = current.isValid() ? m_proxyModel->mapToSource(current).row() : -1;

    Q_ASSERT(selectedIndex < m_model->pages().size() && selectedIndex >= 0);

    auto* selected = m_model->pages().at(selectedIndex);
    auto* previous = m_currentPage;

    emit selectedPageChanged(previous, selected);

    showPage(selectedIndex);
}

bool PageContainer::prepareToClose()
{
    if (!m_saveOnPageChange && !saveAll()) {
        return false;
    }
    if (m_currentPage) {
        if (m_saveOnPageChange) {
            // NOTE: we only need to save the current page if we're saving on page change
            m_currentPage->apply();
        }
        m_currentPage->closed();
    }
    return true;
}

bool PageContainer::saveAll()
{
    for (auto* page : m_model->pages()) {
        if (!page->apply()) {
            return false;
        }
    }
    return true;
}

void PageContainer::changeEvent(QEvent* event)
{
    if (event->type() == QEvent::LanguageChange) {
        retranslate();
    }
    QWidget::changeEvent(event);
}

void PageContainer::updatePageTransparency(QWidget* widget, bool axelActive)
{
    if (!widget) {
        return;
    }

    widget->setAutoFillBackground(!axelActive);

    const auto scrollAreas = widget->findChildren<QScrollArea*>();
    for (auto* scrollArea : scrollAreas) {
        if (!scrollArea) {
            continue;
        }
        if (axelActive) {
            scrollArea->setFrameShape(QFrame::NoFrame);
            scrollArea->setAutoFillBackground(false);
            scrollArea->setStyleSheet(QStringLiteral(
                "QScrollArea { background: transparent; border: none; }"
                "QScrollArea > QWidget#qt_scrollarea_viewport { background: transparent; }"));
            if (auto* vp = scrollArea->viewport()) {
                vp->setAutoFillBackground(false);
            }
            if (auto* cw = scrollArea->widget()) {
                cw->setAutoFillBackground(false);
            }
        } else {
            scrollArea->setStyleSheet(QString());
            if (auto* vp = scrollArea->viewport()) {
                vp->setAutoFillBackground(true);
            }
            if (auto* cw = scrollArea->widget()) {
                cw->setAutoFillBackground(true);
            }
        }
    }
}

void PageContainer::applyAxelTheme()
{
    const bool axelActive = activeAxelThemeManager() != nullptr;

    setAutoFillBackground(!axelActive);
    if (m_header) {
        m_header->setAutoFillBackground(false);
        m_header->update();
    }

    if (m_pageList) {
        if (axelActive) {
            m_pageList->setFrameShape(QFrame::NoFrame);
            m_pageList->setAutoFillBackground(false);
            if (auto* vp = m_pageList->viewport()) {
                vp->setAutoFillBackground(false);
            }
            m_pageList->setStyleSheet(QStringLiteral(
                "QListView { background: transparent; border: none; border-radius: 0px; padding: 0px; outline: 0; }"
                "QListView::viewport { background: transparent; }"
                "QListView::item { background: transparent; border: none; padding: 0px; }"));
        } else {
            m_pageList->setFrameShape(QFrame::StyledPanel);
            m_pageList->setStyleSheet(QString());
            if (auto* vp = m_pageList->viewport()) {
                vp->setAutoFillBackground(true);
            }
        }
        m_pageList->doItemsLayout();
        m_pageList->updateGeometry();
        if (auto* vp = m_pageList->viewport()) {
            vp->update();
        }
        m_pageList->update();
    }

    if (m_pageStack) {
        for (int i = 0; i < m_pageStack->count(); ++i) {
            updatePageTransparency(m_pageStack->widget(i), axelActive);
        }
    }

    update();
}
