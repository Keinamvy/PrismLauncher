// SPDX-License-Identifier: GPL-3.0-only
/*
 *  Prism Launcher - Minecraft Launcher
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
 */

#include "HintOverrideProxyStyle.h"

#include <QGuiApplication>
#include <QMenu>
#include <QWidget>

#include "Application.h"
#include "settings/SettingsObject.h"
#include "ui/themes/ThemeManager.h"

#ifdef Q_OS_LINUX
#include <QLibrary>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#if __has_include(<QtGui/qtgui-config.h>)
#include <QtGui/qtgui-config.h>
#endif
#endif

namespace {

#ifdef Q_OS_LINUX
bool isCompositedLinux()
{
    static const bool s_composited = []() -> bool {
        if (!qGuiApp) {
            return false;
        }
        const QString platform = QGuiApplication::platformName();
        if (platform.startsWith(QLatin1String("wayland"), Qt::CaseInsensitive)) {
            return true;
        }
#if defined(QT_CONFIG)
#if QT_CONFIG(xcb)
        if (platform == QLatin1String("xcb")) {
            auto* x11App = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
            if (!x11App) {
                return false;
            }
            void* conn = x11App->connection();
            if (!conn) {
                return false;
            }

            // Query _NET_WM_CM_S0 dynamically via libxcb so no extra link dependency is required.
            QLibrary xcbLib(QStringLiteral("xcb"), 1);
            if (!xcbLib.load()) {
                return false;
            }

            struct XcbCookie {
                uint32_t sequence;
            };
            struct XcbInternAtomReply {
                uint8_t response_type;
                uint8_t pad0;
                uint16_t sequence;
                uint32_t length;
                uint32_t atom;
            };
            struct XcbGetSelectionOwnerReply {
                uint8_t response_type;
                uint8_t pad0;
                uint16_t sequence;
                uint32_t length;
                uint32_t owner;
            };

            using InternAtomFn = XcbCookie (*)(void*, uint8_t, uint16_t, const char*);
            using InternAtomReplyFn = XcbInternAtomReply* (*)(void*, XcbCookie, void**);
            using GetSelectionOwnerFn = XcbCookie (*)(void*, uint32_t);
            using GetSelectionOwnerReplyFn = XcbGetSelectionOwnerReply* (*)(void*, XcbCookie, void**);

            auto internAtom = reinterpret_cast<InternAtomFn>(xcbLib.resolve("xcb_intern_atom"));
            auto internAtomReply = reinterpret_cast<InternAtomReplyFn>(xcbLib.resolve("xcb_intern_atom_reply"));
            auto getSelectionOwner = reinterpret_cast<GetSelectionOwnerFn>(xcbLib.resolve("xcb_get_selection_owner"));
            auto getSelectionOwnerReply = reinterpret_cast<GetSelectionOwnerReplyFn>(xcbLib.resolve("xcb_get_selection_owner_reply"));

            if (!internAtom || !internAtomReply || !getSelectionOwner || !getSelectionOwnerReply) {
                return false;
            }

            const char* atomName = "_NET_WM_CM_S0";
            const XcbCookie atomCookie = internAtom(conn, 1, static_cast<uint16_t>(std::strlen(atomName)), atomName);
            XcbInternAtomReply* atomReply = internAtomReply(conn, atomCookie, nullptr);
            if (!atomReply) {
                return false;
            }
            const uint32_t cmAtom = atomReply->atom;
            std::free(atomReply);
            if (cmAtom == 0) {
                return false;
            }

            const XcbCookie ownerCookie = getSelectionOwner(conn, cmAtom);
            XcbGetSelectionOwnerReply* ownerReply = getSelectionOwnerReply(conn, ownerCookie, nullptr);
            if (!ownerReply) {
                return false;
            }
            const bool hasCompositor = (ownerReply->owner != 0);
            std::free(ownerReply);
            return hasCompositor;
        }
#endif
#endif
        return false;
    }();
    return s_composited;
}
#endif

}  // namespace

HintOverrideProxyStyle::HintOverrideProxyStyle(QStyle* style) : QProxyStyle(style)
{
    setObjectName(baseStyle()->objectName());
}

void HintOverrideProxyStyle::polish(QWidget* widget)
{
    QProxyStyle::polish(widget);

    if (!widget) {
        return;
    }

#ifdef Q_OS_LINUX
    if (APPLICATION && APPLICATION->themeManager() && APPLICATION->themeManager()->isAxelThemeActive()) {
        const bool isPopup = (qobject_cast<QMenu*>(widget) != nullptr) || ((widget->windowFlags() & Qt::ToolTip) != 0);
        if (isPopup && isCompositedLinux()) {
            if (!widget->testAttribute(Qt::WA_TranslucentBackground)) {
                widget->setAttribute(Qt::WA_TranslucentBackground, true);
            }
            if (!widget->isVisible() && !(widget->windowFlags() & Qt::NoDropShadowWindowHint)) {
                widget->setWindowFlag(Qt::NoDropShadowWindowHint, true);
            }
        }
    }
#endif
}

int HintOverrideProxyStyle::styleHint(QStyle::StyleHint hint,
                                      const QStyleOption* option,
                                      const QWidget* widget,
                                      QStyleHintReturn* returnData) const
{
    // Disable widget animations when Reduced Motion accessibility setting is enabled
    if (hint == QStyle::SH_Widget_Animate) {
        if (APPLICATION && APPLICATION->settings() && APPLICATION->settings()->get("ReducedMotion").toBool()) {
            return 0;
        }
    }

    // Prevent instances from being activated on single click
    if (hint == QStyle::SH_ItemView_ActivateItemOnSingleClick)
        return 0;

    // Make clicks on sliders directly set absolute position
    if (hint == QStyle::SH_Slider_AbsoluteSetButtons)
        return Qt::LeftButton | Qt::MiddleButton;
    if (hint == QStyle::SH_Slider_PageSetButtons)
        return Qt::RightButton;

    // Disable popups, they ignore QComboBox#maxVisibleItems
    if (hint == QStyle::SH_ComboBox_Popup)
        return 0;

    return QProxyStyle::styleHint(hint, option, widget, returnData);
}
