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

#include "FramelessWindowChrome.h"

#include <QAbstractButton>
#include <QApplication>
#include <QCursor>
#include <QEnterEvent>
#include <QEvent>
#include <QFont>
#include <QGuiApplication>
#include <QHBoxLayout>
#include <QHoverEvent>
#include <QLabel>
#include <QMenuBar>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPalette>
#include <QPen>
#include <QSizePolicy>
#include <QWindow>

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "Application.h"
#include "settings/SettingsObject.h"
#include "ui/themes/ThemeManager.h"
#include "ui/themes/WallpaperBackdrop.h"

#ifdef Q_OS_LINUX
#if __has_include(<QtGui/qtgui-config.h>)
#include <QtGui/qtgui-config.h>
#endif
#if defined(PRISM_HAS_XCB) && defined(QT_CONFIG)
#if QT_CONFIG(xcb)
#define PRISM_FRAMELESS_USE_XCB 1
#include <xcb/xcb.h>
#endif
#endif
#endif

namespace {

bool isWindowMaximizedOrFullscreen(const QWidget* window)
{
    if (!window) {
        return false;
    }
    return (window->windowState() & (Qt::WindowMaximized | Qt::WindowFullScreen)) != Qt::WindowNoState;
}

QPainterPath topRoundedRectPath(const QRectF& rect, qreal radius)
{
    QPainterPath path;
    const qreal clamped = std::clamp(radius, 0.0, std::min(rect.width() * 0.5, rect.height()));
    if (clamped <= 0.0) {
        path.addRect(rect);
        return path;
    }

    const qreal diameter = clamped * 2.0;
    path.moveTo(rect.left(), rect.bottom());
    path.lineTo(rect.left(), rect.top() + clamped);
    path.arcTo(QRectF(rect.left(), rect.top(), diameter, diameter), 180.0, -90.0);
    path.lineTo(rect.right() - clamped, rect.top());
    path.arcTo(QRectF(rect.right() - diameter, rect.top(), diameter, diameter), 90.0, -90.0);
    path.lineTo(rect.right(), rect.bottom());
    path.closeSubpath();
    return path;
}

class WindowControlButton final : public QAbstractButton {
   public:
    enum class Kind {
        Minimize,
        Maximize,
        Restore,
        Close,
    };

    explicit WindowControlButton(Kind kind, QWidget* parent = nullptr) : QAbstractButton(parent), m_kind(kind)
    {
        setFocusPolicy(Qt::NoFocus);
        setAttribute(Qt::WA_Hover, true);
        setAttribute(Qt::WA_TranslucentBackground, true);
        setFixedSize(36, 28);
        setCursor(Qt::ArrowCursor);
    }

    void setKind(Kind kind)
    {
        if (m_kind == kind) {
            return;
        }
        m_kind = kind;
        update();
    }

    void setTokens(const MaterialTokens& tokens)
    {
        m_tokens = tokens;
        m_hasTokens = true;
        update();
    }

    QSize sizeHint() const override { return { 36, 28 }; }

   protected:
    void enterEvent(QEnterEvent* event) override
    {
        m_hovered = true;
        update();
        QAbstractButton::enterEvent(event);
    }

    void leaveEvent(QEvent* event) override
    {
        m_hovered = false;
        update();
        QAbstractButton::leaveEvent(event);
    }

    void paintEvent(QPaintEvent* /*event*/) override
    {
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing, true);

        const QRectF bounds = QRectF(rect()).adjusted(2.0, 2.0, -2.0, -2.0);
        constexpr qreal hoverRadius = 7.0;

        QColor iconColor = m_hasTokens ? m_tokens.onSurface : palette().color(QPalette::WindowText);
        if (!isEnabled()) {
            iconColor.setAlphaF(0.38);
        } else {
            iconColor.setAlphaF(m_hovered || isDown() ? 1.0 : 0.85);
        }

        if (isEnabled() && (m_hovered || isDown())) {
            QColor bgColor;
            if (m_kind == Kind::Close) {
                bgColor = m_hasTokens ? m_tokens.error : QColor(0xD9, 0x38, 0x38);
                bgColor.setAlphaF(isDown() ? 1.0 : 0.85);
                iconColor = m_hasTokens ? m_tokens.onError : QColor(Qt::white);
            } else {
                bgColor = m_hasTokens ? m_tokens.onSurface : palette().color(QPalette::WindowText);
                const bool isDark = m_hasTokens ? m_tokens.isDark : true;
                bgColor.setAlphaF(isDown() ? (isDark ? 0.18 : 0.14) : (isDark ? 0.11 : 0.08));
            }

            painter.setPen(Qt::NoPen);
            painter.setBrush(bgColor);
            painter.drawRoundedRect(bounds, hoverRadius, hoverRadius);
        }

        QPen pen(iconColor, 1.35, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
        painter.setPen(pen);
        painter.setBrush(Qt::NoBrush);

        const QPointF center = QRectF(rect()).center();

        switch (m_kind) {
            case Kind::Minimize: {
                const qreal halfW = 5.0;
                const qreal y = std::floor(center.y()) + 0.5;
                painter.drawLine(QPointF(center.x() - halfW, y), QPointF(center.x() + halfW, y));
                break;
            }
            case Kind::Maximize: {
                const QRectF box(center.x() - 4.5, center.y() - 4.5, 9.0, 9.0);
                painter.drawRoundedRect(box, 1.2, 1.2);
                break;
            }
            case Kind::Restore: {
                const QRectF front(center.x() - 5.0, center.y() - 3.0, 7.5, 7.5);
                painter.drawRoundedRect(front, 1.0, 1.0);

                QPainterPath back;
                back.moveTo(center.x() - 2.5, center.y() - 3.0);
                back.lineTo(center.x() - 2.5, center.y() - 5.0);
                back.lineTo(center.x() + 5.0, center.y() - 5.0);
                back.lineTo(center.x() + 5.0, center.y() + 2.5);
                back.lineTo(center.x() + 2.5, center.y() + 2.5);
                painter.drawPath(back);
                break;
            }
            case Kind::Close: {
                const qreal half = 4.25;
                painter.drawLine(QPointF(center.x() - half, center.y() - half), QPointF(center.x() + half, center.y() + half));
                painter.drawLine(QPointF(center.x() + half, center.y() - half), QPointF(center.x() - half, center.y() + half));
                break;
            }
        }
    }

   private:
    Kind m_kind;
    MaterialTokens m_tokens;
    bool m_hasTokens = false;
    bool m_hovered = false;
};

#ifdef Q_OS_LINUX
bool isX11CompositorRunning()
{
#ifdef PRISM_FRAMELESS_USE_XCB
    if (!qGuiApp) {
        return false;
    }

    auto* x11App = qGuiApp->nativeInterface<QNativeInterface::QX11Application>();
    if (!x11App) {
        return false;
    }

    xcb_connection_t* conn = x11App->connection();
    if (!conn || xcb_connection_has_error(conn) != 0) {
        return false;
    }

    const xcb_setup_t* setup = xcb_get_setup(conn);
    const int screenCount = setup ? std::max(1, static_cast<int>(xcb_setup_roots_length(setup))) : 1;

    for (int screen = 0; screen < screenCount; ++screen) {
        const QByteArray atomName = QByteArrayLiteral("_NET_WM_CM_S") + QByteArray::number(screen);
        const xcb_intern_atom_cookie_t atomCookie =
            xcb_intern_atom(conn, 1 /* only_if_exists */, static_cast<uint16_t>(atomName.size()), atomName.constData());
        xcb_intern_atom_reply_t* atomReply = xcb_intern_atom_reply(conn, atomCookie, nullptr);
        if (!atomReply) {
            continue;
        }

        const xcb_atom_t cmAtom = atomReply->atom;
        std::free(atomReply);

        if (cmAtom == XCB_ATOM_NONE) {
            continue;
        }

        const xcb_get_selection_owner_cookie_t ownerCookie = xcb_get_selection_owner(conn, cmAtom);
        xcb_get_selection_owner_reply_t* ownerReply = xcb_get_selection_owner_reply(conn, ownerCookie, nullptr);
        const bool hasOwner = ownerReply && ownerReply->owner != XCB_WINDOW_NONE;
        std::free(ownerReply);

        if (hasOwner) {
            return true;
        }
    }

    return false;
#else
    return false;
#endif
}
#endif

}  // namespace

// ============================================================================
// FramelessWindowChrome
// ============================================================================

bool FramelessWindowChrome::isSupported()
{
#ifdef Q_OS_LINUX
    const QString platform = QGuiApplication::platformName();
    if (platform.startsWith(QStringLiteral("wayland"), Qt::CaseInsensitive)) {
        return true;
    }
    if (platform.compare(QStringLiteral("xcb"), Qt::CaseInsensitive) == 0) {
        return isX11CompositorRunning();
    }
    return false;
#else
    return false;
#endif
}

bool FramelessWindowChrome::shouldEnable()
{
#ifdef Q_OS_LINUX
    if (!isSupported()) {
        return false;
    }
    if (!APPLICATION || !APPLICATION->settings()) {
        return false;
    }
    if (!APPLICATION->themeManager() || !APPLICATION->themeManager()->isAxelThemeActive()) {
        return false;
    }
    return APPLICATION->settings()->get(QStringLiteral("LinuxFramelessWindow")).toBool();
#else
    return false;
#endif
}

FramelessWindowChrome::FramelessWindowChrome(QWidget* window, QObject* parent) : QObject(parent), m_window(window)
{
#ifdef Q_OS_LINUX
    if (!m_window || !shouldEnable()) {
        return;
    }

    m_active = true;
    m_window->setWindowFlags(m_window->windowFlags() | Qt::FramelessWindowHint | Qt::Window);
    m_window->setAttribute(Qt::WA_TranslucentBackground, true);
    m_window->setAttribute(Qt::WA_Hover, true);
    m_window->installEventFilter(this);
    m_lastRadius = currentCornerRadius();
#else
    Q_UNUSED(window);
#endif
}

qreal FramelessWindowChrome::currentCornerRadius() const
{
#ifdef Q_OS_LINUX
    if (!m_active || !m_window) {
        return 0.0;
    }
    if (isWindowMaximizedOrFullscreen(m_window)) {
        return 0.0;
    }
    return WindowCornerRadius;
#else
    return 0.0;
#endif
}

QPainterPath FramelessWindowChrome::clipPath(const QRectF& rect) const
{
    QPainterPath path;
    const qreal radius = currentCornerRadius();
    if (radius > 0.0) {
        path.addRoundedRect(rect, radius, radius);
    } else {
        path.addRect(rect);
    }
    return path;
}

void FramelessWindowChrome::paintWindowFrame(QPainter* painter, const QRect& rect, const MaterialTokens& tokens) const
{
#ifdef Q_OS_LINUX
    if (!painter || !m_active || rect.isEmpty()) {
        return;
    }

    const qreal radius = currentCornerRadius();
    if (radius <= 0.0 || !tokens.glassBorder.isValid() || tokens.glassBorder.alpha() <= 0) {
        return;
    }

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setBrush(Qt::NoBrush);
    painter->setPen(QPen(tokens.glassBorder, 1.0));

    const QRectF insetRect = QRectF(rect).adjusted(0.5, 0.5, -0.5, -0.5);
    const qreal insetRadius = std::max<qreal>(0.0, radius - 0.5);
    painter->drawRoundedRect(insetRect, insetRadius, insetRadius);
    painter->restore();
#else
    Q_UNUSED(painter);
    Q_UNUSED(rect);
    Q_UNUSED(tokens);
#endif
}

bool FramelessWindowChrome::eventFilter(QObject* watched, QEvent* event)
{
#ifdef Q_OS_LINUX
    if (!m_active || !m_window || watched != m_window || !event) {
        return QObject::eventFilter(watched, event);
    }

    switch (event->type()) {
        case QEvent::HoverMove: {
            auto* hoverEvent = static_cast<QHoverEvent*>(event);
            updateResizeCursor(resizeEdgesForPos(hoverEvent->position().toPoint()));
            break;
        }
        case QEvent::HoverLeave:
        case QEvent::Leave: {
            updateResizeCursor(Qt::Edges{});
            break;
        }
        case QEvent::MouseButtonPress: {
            auto* mouseEvent = static_cast<QMouseEvent*>(event);
            if (mouseEvent->button() == Qt::LeftButton) {
                const Qt::Edges edges = resizeEdgesForPos(mouseEvent->position().toPoint());
                if (edges != Qt::Edges{}) {
                    if (QWindow* handle = m_window->windowHandle()) {
                        if (handle->startSystemResize(edges)) {
                            return true;
                        }
                    }
                }
            }
            break;
        }
        case QEvent::WindowStateChange: {
            const qreal newRadius = currentCornerRadius();
            if (!qFuzzyCompare(newRadius + 1.0, m_lastRadius + 1.0)) {
                m_lastRadius = newRadius;
                emit cornerRadiusChanged(newRadius);
            }
            if (isWindowMaximizedOrFullscreen(m_window)) {
                updateResizeCursor(Qt::Edges{});
            }
            m_window->update();
            break;
        }
        default:
            break;
    }
#else
    Q_UNUSED(watched);
    Q_UNUSED(event);
#endif

    return QObject::eventFilter(watched, event);
}

Qt::Edges FramelessWindowChrome::resizeEdgesForPos(const QPoint& pos) const
{
#ifdef Q_OS_LINUX
    if (!m_active || !m_window || isWindowMaximizedOrFullscreen(m_window)) {
        return Qt::Edges{};
    }

    const QRect r = m_window->rect();
    if (!r.isValid()) {
        return Qt::Edges{};
    }

    Qt::Edges edges;
    if (pos.x() >= r.left() && pos.x() <= r.left() + ResizeBorderWidth) {
        edges |= Qt::LeftEdge;
    } else if (pos.x() <= r.right() && pos.x() >= r.right() - ResizeBorderWidth) {
        edges |= Qt::RightEdge;
    }

    if (pos.y() >= r.top() && pos.y() <= r.top() + ResizeBorderWidth) {
        edges |= Qt::TopEdge;
    } else if (pos.y() <= r.bottom() && pos.y() >= r.bottom() - ResizeBorderWidth) {
        edges |= Qt::BottomEdge;
    }

    return edges;
#else
    Q_UNUSED(pos);
    return Qt::Edges{};
#endif
}

void FramelessWindowChrome::updateResizeCursor(Qt::Edges edges)
{
#ifdef Q_OS_LINUX
    if (!m_window) {
        return;
    }

    if (edges == Qt::Edges{}) {
        if (m_hasResizeCursor) {
            m_window->unsetCursor();
            m_hasResizeCursor = false;
        }
        return;
    }

    Qt::CursorShape shape = Qt::ArrowCursor;
    if ((edges == (Qt::TopEdge | Qt::LeftEdge)) || (edges == (Qt::BottomEdge | Qt::RightEdge))) {
        shape = Qt::SizeFDiagCursor;
    } else if ((edges == (Qt::TopEdge | Qt::RightEdge)) || (edges == (Qt::BottomEdge | Qt::LeftEdge))) {
        shape = Qt::SizeBDiagCursor;
    } else if (edges.testFlag(Qt::LeftEdge) || edges.testFlag(Qt::RightEdge)) {
        shape = Qt::SizeHorCursor;
    } else if (edges.testFlag(Qt::TopEdge) || edges.testFlag(Qt::BottomEdge)) {
        shape = Qt::SizeVerCursor;
    }

    m_window->setCursor(QCursor(shape));
    m_hasResizeCursor = true;
#else
    Q_UNUSED(edges);
#endif
}

// ============================================================================
// FrostedTitleBar
// ============================================================================

FrostedTitleBar::FrostedTitleBar(QWidget* parent) : QWidget(parent)
{
    setFixedHeight(DefaultHeight);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setAttribute(Qt::WA_TranslucentBackground, true);
    setAutoFillBackground(false);

    m_layout = new QHBoxLayout(this);
    m_layout->setContentsMargins(10, 0, 6, 0);
    m_layout->setSpacing(6);

    m_iconLabel = new QLabel(this);
    m_iconLabel->setFixedSize(18, 18);
    m_iconLabel->setScaledContents(true);
    m_iconLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_iconLabel->setVisible(false);
    m_layout->addWidget(m_iconLabel);

    m_titleLabel = new QLabel(this);
    m_titleLabel->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    m_titleLabel->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);
    QFont titleFont = m_titleLabel->font();
    titleFont.setWeight(QFont::Medium);
    m_titleLabel->setFont(titleFont);
    m_layout->addWidget(m_titleLabel);

    m_layout->addStretch(1);

    auto* minBtn = new WindowControlButton(WindowControlButton::Kind::Minimize, this);
    minBtn->setToolTip(tr("Minimize"));
    minBtn->setAccessibleName(tr("Minimize window"));
    m_minimizeButton = minBtn;
    m_layout->addWidget(m_minimizeButton);

    auto* maxBtn = new WindowControlButton(WindowControlButton::Kind::Maximize, this);
    maxBtn->setToolTip(tr("Maximize"));
    maxBtn->setAccessibleName(tr("Maximize window"));
    m_maximizeButton = maxBtn;
    m_layout->addWidget(m_maximizeButton);

    auto* closeBtn = new WindowControlButton(WindowControlButton::Kind::Close, this);
    closeBtn->setToolTip(tr("Close"));
    closeBtn->setAccessibleName(tr("Close window"));
    m_closeButton = closeBtn;
    m_layout->addWidget(m_closeButton);

    connect(m_minimizeButton, &QAbstractButton::clicked, this, [this]() {
        if (QWidget* win = m_targetWindow ? m_targetWindow.data() : window()) {
            win->showMinimized();
        }
    });

    connect(m_maximizeButton, &QAbstractButton::clicked, this, [this]() { toggleMaximizeRestore(); });

    connect(m_closeButton, &QAbstractButton::clicked, this, [this]() {
        if (QWidget* win = m_targetWindow ? m_targetWindow.data() : window()) {
            win->close();
        }
    });

    if (parent) {
        attachToWindow(parent->window());
    }
}

void FrostedTitleBar::setTargetWindow(QWidget* window)
{
    m_explicitTargetWindow = (window != nullptr);
    attachToWindow(window);
}

void FrostedTitleBar::attachToWindow(QWidget* window)
{
    if (m_targetWindow == window) {
        return;
    }

    if (m_targetWindow) {
        m_targetWindow->removeEventFilter(this);
    }

    m_targetWindow = window;
    if (m_targetWindow) {
        m_targetWindow->installEventFilter(this);
        syncFromWindow();
    }
}

void FrostedTitleBar::syncFromWindow()
{
    if (!m_targetWindow) {
        return;
    }

    if (m_titleLabel->text().isEmpty() || !m_targetWindow->windowTitle().isEmpty()) {
        m_titleLabel->setText(m_targetWindow->windowTitle());
    }

    QIcon icon = m_targetWindow->windowIcon();
    if (icon.isNull()) {
        icon = QApplication::windowIcon();
    }
    setTitleIcon(icon);
    updateWindowState();
}

void FrostedTitleBar::setTitle(const QString& title)
{
    m_titleLabel->setText(title);
}

QString FrostedTitleBar::title() const
{
    return m_titleLabel ? m_titleLabel->text() : QString();
}

void FrostedTitleBar::setTitleIcon(const QIcon& icon)
{
    if (!m_iconLabel) {
        return;
    }
    if (icon.isNull()) {
        m_iconLabel->clear();
        m_iconLabel->setVisible(false);
    } else {
        m_iconLabel->setPixmap(icon.pixmap(18, 18));
        m_iconLabel->setVisible(true);
    }
}

void FrostedTitleBar::setEmbeddedMenuBar(QMenuBar* menuBar)
{
    if (m_embeddedMenuBar == menuBar) {
        return;
    }

    if (m_embeddedMenuBar) {
        m_layout->removeWidget(m_embeddedMenuBar);
    }

    m_embeddedMenuBar = menuBar;
    if (!m_embeddedMenuBar) {
        return;
    }

    m_embeddedMenuBar->setParent(this);
    m_embeddedMenuBar->setSizePolicy(QSizePolicy::Maximum, QSizePolicy::Preferred);
    m_embeddedMenuBar->setAttribute(Qt::WA_TranslucentBackground, true);
    m_embeddedMenuBar->setAutoFillBackground(false);

    // Insert right after the app icon so the menu bar sits cleanly beside it
    // while keeping the title and flexible drag region to its right.
    const int iconIndex = m_layout->indexOf(m_iconLabel);
    const int insertIndex = (iconIndex >= 0) ? (iconIndex + 1) : 0;
    m_layout->insertWidget(insertIndex, m_embeddedMenuBar);
}

void FrostedTitleBar::setTokens(const MaterialTokens& tokens)
{
    m_tokens = tokens;
    m_hasTokens = true;

    if (m_titleLabel) {
        QPalette pal = m_titleLabel->palette();
        pal.setColor(QPalette::WindowText, tokens.onSurface);
        m_titleLabel->setPalette(pal);
    }

    if (auto* minBtn = static_cast<WindowControlButton*>(m_minimizeButton)) {
        minBtn->setTokens(tokens);
    }
    if (auto* maxBtn = static_cast<WindowControlButton*>(m_maximizeButton)) {
        maxBtn->setTokens(tokens);
    }
    if (auto* closeBtn = static_cast<WindowControlButton*>(m_closeButton)) {
        closeBtn->setTokens(tokens);
    }

    update();
}

void FrostedTitleBar::setBackdrop(WallpaperBackdrop* backdrop, bool reducedTransparency)
{
    m_backdrop = backdrop;
    m_reducedTransparency = reducedTransparency;
    update();
}

void FrostedTitleBar::setCornerRadius(qreal radius)
{
    const qreal clamped = std::max<qreal>(0.0, radius);
    if (qFuzzyCompare(clamped + 1.0, m_cornerRadius + 1.0)) {
        return;
    }
    m_cornerRadius = clamped;
    update();
}

void FrostedTitleBar::setWindowControlsVisible(bool showMinimize, bool showMaximize, bool showClose)
{
    if (m_minimizeButton) {
        m_minimizeButton->setVisible(showMinimize);
    }
    if (m_maximizeButton) {
        m_maximizeButton->setVisible(showMaximize);
    }
    if (m_closeButton) {
        m_closeButton->setVisible(showClose);
    }
}

void FrostedTitleBar::updateWindowState()
{
    QWidget* win = m_targetWindow ? m_targetWindow.data() : window();
    const bool maximized = isWindowMaximizedOrFullscreen(win);

    if (auto* maxBtn = static_cast<WindowControlButton*>(m_maximizeButton)) {
        maxBtn->setKind(maximized ? WindowControlButton::Kind::Restore : WindowControlButton::Kind::Maximize);
        maxBtn->setToolTip(maximized ? tr("Restore") : tr("Maximize"));
        maxBtn->setAccessibleName(maximized ? tr("Restore window") : tr("Maximize window"));
    }

    update();
}

void FrostedTitleBar::toggleMaximizeRestore()
{
    QWidget* win = m_targetWindow ? m_targetWindow.data() : window();
    if (!win) {
        return;
    }

    if (win->isMaximized() || win->isFullScreen()) {
        win->showNormal();
    } else {
        win->showMaximized();
    }
    updateWindowState();
}

bool FrostedTitleBar::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_targetWindow && event) {
        switch (event->type()) {
            case QEvent::WindowTitleChange:
                m_titleLabel->setText(m_targetWindow->windowTitle());
                break;
            case QEvent::WindowIconChange: {
                QIcon icon = m_targetWindow->windowIcon();
                if (icon.isNull()) {
                    icon = QApplication::windowIcon();
                }
                setTitleIcon(icon);
                break;
            }
            case QEvent::WindowStateChange:
                updateWindowState();
                break;
            default:
                break;
        }
    }
    return QWidget::eventFilter(watched, event);
}

void FrostedTitleBar::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event && event->type() == QEvent::ParentChange && !m_explicitTargetWindow) {
        attachToWindow(window());
    }
}

void FrostedTitleBar::paintEvent(QPaintEvent* /*event*/)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);

    const QRect r = rect();
    if (r.isEmpty()) {
        return;
    }

    QWidget* topWin = m_targetWindow ? m_targetWindow.data() : window();
    const qreal effectiveRadius = isWindowMaximizedOrFullscreen(topWin) ? 0.0 : m_cornerRadius;

    const QRectF rf(r);
    const QPainterPath clip = topRoundedRectPath(rf, effectiveRadius);
    painter.setClipPath(clip);

    if (m_backdrop && m_hasTokens) {
        const QPoint offset = topWin ? mapTo(topWin, QPoint(0, 0)) : QPoint(0, 0);
        const QSize winSize = topWin ? topWin->size() : size();
        const qreal dpr = devicePixelRatioF();

        m_backdrop->paintFrostedRegion(&painter, r, offset, winSize, dpr, GlassTier::Chrome, m_tokens.glassChrome, Qt::transparent,
                                       m_tokens.glassSpecular, 0.0, m_reducedTransparency);
    } else if (m_hasTokens) {
        QColor fill = m_reducedTransparency ? m_tokens.surfaceContainerHigh : m_tokens.glassChrome;
        if (m_reducedTransparency) {
            fill.setAlpha(255);
        }
        painter.fillRect(rf, fill);
    }

    if (m_hasTokens && m_tokens.glassBorder.isValid() && m_tokens.glassBorder.alpha() > 0) {
        painter.setClipping(false);
        painter.setPen(QPen(m_tokens.glassBorder, 1.0));
        painter.setBrush(Qt::NoBrush);

        // Subtle bottom separator between titlebar and window content.
        const qreal bottomY = rf.bottom() - 0.5;
        painter.drawLine(QPointF(rf.left(), bottomY), QPointF(rf.right(), bottomY));

        // Preserve top inset rounded ring over the titlebar when windowed.
        if (effectiveRadius > 0.0) {
            const QRectF insetRect = rf.adjusted(0.5, 0.5, -0.5, 0.0);
            const qreal insetRadius = std::max<qreal>(0.0, effectiveRadius - 0.5);
            const QPainterPath topRing = topRoundedRectPath(insetRect, insetRadius);
            painter.setClipRect(QRectF(rf.left(), rf.top(), rf.width(), rf.height() - 1.0));
            painter.drawPath(topRing);
        }
    }
}

void FrostedTitleBar::mousePressEvent(QMouseEvent* event)
{
    if (!event || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }

    QWidget* win = m_targetWindow ? m_targetWindow.data() : window();
    if (!win) {
        QWidget::mousePressEvent(event);
        return;
    }

    // Allow top/left/right edge resize grips on windowed frameless windows
    // without startSystemMove() intercepting them.
    if (!isWindowMaximizedOrFullscreen(win)) {
        const QPoint winPos = mapTo(win, event->position().toPoint());
        const QRect winRect = win->rect();
        Qt::Edges edges;
        if (winPos.y() <= winRect.top() + FramelessWindowChrome::ResizeBorderWidth) {
            edges |= Qt::TopEdge;
        }
        if (winPos.x() <= winRect.left() + FramelessWindowChrome::ResizeBorderWidth) {
            edges |= Qt::LeftEdge;
        } else if (winPos.x() >= winRect.right() - FramelessWindowChrome::ResizeBorderWidth) {
            edges |= Qt::RightEdge;
        }

        if (edges != Qt::Edges{}) {
            if (QWindow* handle = win->windowHandle()) {
                if (handle->startSystemResize(edges)) {
                    event->accept();
                    return;
                }
            }
            event->ignore();
            return;
        }
    }

    if (QWindow* handle = win->windowHandle()) {
        if (handle->startSystemMove()) {
            event->accept();
            return;
        }
    }

    QWidget::mousePressEvent(event);
}

void FrostedTitleBar::mouseDoubleClickEvent(QMouseEvent* event)
{
    if (event && event->button() == Qt::LeftButton && m_maximizeButton && m_maximizeButton->isVisible()) {
        toggleMaximizeRestore();
        event->accept();
        return;
    }
    QWidget::mouseDoubleClickEvent(event);
}
