// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
 *  Copyright (C) 2022 Sefa Eyeoglu <contact@scrumplex.net>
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

#include "LogView.h"
#include <QApplication>
#include <QPalette>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextDocumentFragment>
#include <QTimer>

#include "Application.h"
#include "ui/themes/ThemeManager.h"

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

}  // namespace

LogView::LogView(QWidget* parent) : QPlainTextEdit(parent)
{
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    m_defaultFormat = new QTextCharFormat(currentCharFormat());
    setUndoRedoEnabled(false);

    m_themeRefreshTimer = new QTimer(this);
    m_themeRefreshTimer->setSingleShot(true);
    m_themeRefreshTimer->setInterval(0);
    connect(m_themeRefreshTimer, &QTimer::timeout, this, &LogView::refreshTheme);

    if (auto* app = APPLICATION_DYN; app && app->themeManager()) {
        connect(app->themeManager(), &ThemeManager::themeChanged, this, &LogView::scheduleThemeRefresh);
        applyThemeStyle();
    }
}

LogView::~LogView()
{
    delete m_defaultFormat;
}

void LogView::cancelPendingThemeRefresh()
{
    if (m_themeRefreshTimer && m_themeRefreshTimer->isActive()) {
        m_themeRefreshTimer->stop();
    }
}

void LogView::scheduleThemeRefresh()
{
    if (m_themeRefreshTimer && !m_themeRefreshTimer->isActive()) {
        m_themeRefreshTimer->start();
    }
}

void LogView::applyThemeStyle()
{
    QPalette pal = QApplication::palette();
    ThemeManager* themeManager = nullptr;
    if (auto* app = APPLICATION_DYN) {
        themeManager = app->themeManager();
    }

    if (themeManager && themeManager->isAxelThemeActive()) {
        const MaterialTokens& tokens = themeManager->materialTokens();
        pal.setColor(QPalette::Base, tokens.surfaceContainerLowest);
        pal.setColor(QPalette::Window, tokens.surfaceContainerLowest);
        pal.setColor(QPalette::Text, tokens.onSurface);
        pal.setColor(QPalette::WindowText, tokens.onSurface);
        pal.setColor(QPalette::Highlight, tokens.primary);
        pal.setColor(QPalette::HighlightedText, tokens.onPrimary);

        const QColor borderColor = themeManager->isReducedTransparency() ? tokens.outlineVariant : tokens.glassBorder;
        setStyleSheet(QStringLiteral(
                          "LogView {\n"
                          "    background-color: %1;\n"
                          "    color: %2;\n"
                          "    border: 1px solid %3;\n"
                          "    border-radius: 12px;\n"
                          "    selection-background-color: %4;\n"
                          "    selection-color: %5;\n"
                          "}\n"
                          "LogView:focus {\n"
                          "    border: 1px solid %4;\n"
                          "    border-radius: 12px;\n"
                          "}\n")
                          .arg(qssColor(tokens.surfaceContainerLowest),
                               qssColor(tokens.onSurface),
                               qssColor(borderColor),
                               qssColor(tokens.primary),
                               qssColor(tokens.onPrimary)));
    } else {
        if (!styleSheet().isEmpty()) {
            setStyleSheet(QString());
        }
    }

    setPalette(pal);
    if (viewport()) {
        viewport()->setPalette(pal);
    }

    if (m_defaultFormat) {
        QTextCharFormat updatedFormat;
        updatedFormat.setFont(font());
        updatedFormat.setForeground(pal.color(QPalette::Text));
        updatedFormat.clearBackground();
        *m_defaultFormat = updatedFormat;
        setCurrentCharFormat(*m_defaultFormat);
    }
}

void LogView::refreshTheme()
{
    cancelPendingThemeRefresh();
    applyThemeStyle();

    QScrollBar* bar = verticalScrollBar();
    const int maxBar = bar ? bar->maximum() : 0;
    const int valBar = bar ? bar->value() : 0;
    const bool wasAtBottom = m_scrolling || (bar && (m_scroll ? (maxBar - valBar) <= 1 : (valBar == maxBar)));
    m_scroll = wasAtBottom;

    repopulate();

    if (!wasAtBottom && bar) {
        bar->setValue(qMin(valBar, bar->maximum()));
    }
}

void LogView::setWordWrap(bool wrapping)
{
    if (wrapping) {
        setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setLineWrapMode(QPlainTextEdit::WidgetWidth);
    } else {
        setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
        setLineWrapMode(QPlainTextEdit::NoWrap);
    }
}

void LogView::setColorLines(bool colorLines)
{
    if (m_colorLines == colorLines)
        return;
    m_colorLines = colorLines;
    repopulate();
}

void LogView::setModel(QAbstractItemModel* model)
{
    if (m_model) {
        disconnect(m_model, &QAbstractItemModel::modelReset, this, &LogView::repopulate);
        disconnect(m_model, &QAbstractItemModel::rowsInserted, this, &LogView::rowsInserted);
        disconnect(m_model, &QAbstractItemModel::rowsAboutToBeInserted, this, &LogView::rowsAboutToBeInserted);
        disconnect(m_model, &QAbstractItemModel::rowsRemoved, this, &LogView::rowsRemoved);
    }
    m_model = model;
    if (m_model) {
        connect(m_model, &QAbstractItemModel::modelReset, this, &LogView::repopulate);
        connect(m_model, &QAbstractItemModel::rowsInserted, this, &LogView::rowsInserted);
        connect(m_model, &QAbstractItemModel::rowsAboutToBeInserted, this, &LogView::rowsAboutToBeInserted);
        connect(m_model, &QAbstractItemModel::rowsRemoved, this, &LogView::rowsRemoved);
        connect(m_model, &QAbstractItemModel::destroyed, this, &LogView::modelDestroyed);
    }
    repopulate();
}

QAbstractItemModel* LogView::model() const
{
    return m_model;
}

void LogView::modelDestroyed(QObject* model)
{
    if (m_model == model) {
        setModel(nullptr);
    }
}

void LogView::repopulate()
{
    auto doc = document();
    doc->clear();
    if (!m_model) {
        return;
    }
    rowsInserted(QModelIndex(), 0, m_model->rowCount() - 1);
}

void LogView::rowsAboutToBeInserted(const QModelIndex& parent, int first, int last)
{
    Q_UNUSED(parent)
    Q_UNUSED(first)
    Q_UNUSED(last)
    QScrollBar* bar = verticalScrollBar();
    int max_bar = bar->maximum();
    int val_bar = bar->value();
    if (m_scroll) {
        m_scroll = (max_bar - val_bar) <= 1;
    } else {
        m_scroll = val_bar == max_bar;
    }
}

void LogView::rowsInserted(const QModelIndex& parent, int first, int last)
{
    QTextDocument document;
    QTextCursor cursor(&document);

    cursor.movePosition(QTextCursor::End);
    cursor.beginEditBlock();
    for (int i = first; i <= last; i++) {
        auto idx = m_model->index(i, 0, parent);
        auto text = m_model->data(idx, Qt::DisplayRole).toString();
        QTextCharFormat format(*m_defaultFormat);
        auto font = m_model->data(idx, Qt::FontRole);
        if (font.isValid()) {
            format.setFont(font.value<QFont>());
        }
        auto fg = m_model->data(idx, Qt::ForegroundRole);
        if (fg.isValid() && m_colorLines) {
            format.setForeground(fg.value<QColor>());
        }
        auto bg = m_model->data(idx, Qt::BackgroundRole);
        if (bg.isValid() && m_colorLines) {
            format.setBackground(bg.value<QColor>());
        }
        cursor.insertText(text, format);
        cursor.insertBlock();
    }
    cursor.endEditBlock();

    QTextDocumentFragment fragment(&document);
    QTextCursor workCursor = textCursor();
    workCursor.movePosition(QTextCursor::End);
    workCursor.insertFragment(fragment);

    if (m_scroll && !m_scrolling) {
        m_scrolling = true;
        QMetaObject::invokeMethod(this, "scrollToBottom", Qt::QueuedConnection);
    }
}

void LogView::rowsRemoved(const QModelIndex& parent, int first, int last)
{
    // TODO: some day... maybe
    Q_UNUSED(parent)
    Q_UNUSED(first)
    Q_UNUSED(last)
}

void LogView::scrollToBottom()
{
    m_scrolling = false;
    verticalScrollBar()->setSliderPosition(verticalScrollBar()->maximum());
}

void LogView::findNext(const QString& what, bool reverse)
{
    if (what.isEmpty())
        return;

    const QTextDocument::FindFlags flags(reverse ? QTextDocument::FindBackward : 0);

    if (find(what, flags))
        return;

    QTextCursor cursor = textCursor();

    if (reverse) {
        if (cursor.atEnd())
            return;

        cursor.movePosition(QTextCursor::End);
    } else {
        if (cursor.atStart())
            return;

        cursor.movePosition(QTextCursor::Start);
    }

    cursor = document()->find(what, cursor, flags);

    if (!cursor.isNull())
        setTextCursor(cursor);
}
