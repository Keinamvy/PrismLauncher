#pragma once
#include <QAbstractItemView>
#include <QPlainTextEdit>

class QAbstractItemModel;
class QTimer;

class LogView : public QPlainTextEdit {
    Q_OBJECT
   public:
    explicit LogView(QWidget* parent = nullptr);
    virtual ~LogView();

    virtual void setModel(QAbstractItemModel* model);
    QAbstractItemModel* model() const;
    void cancelPendingThemeRefresh();

   public slots:
    void setWordWrap(bool wrapping);
    void setColorLines(bool colorLines);
    void findNext(const QString& what, bool reverse);
    void scrollToBottom();
    void refreshTheme();

   protected slots:
    void repopulate();
    // note: this supports only appending
    void rowsInserted(const QModelIndex& parent, int first, int last);
    void rowsAboutToBeInserted(const QModelIndex& parent, int first, int last);
    // note: this supports only removing from front
    void rowsRemoved(const QModelIndex& parent, int first, int last);
    void modelDestroyed(QObject* model);
    void scheduleThemeRefresh();

   protected:
    void applyThemeStyle();

    QAbstractItemModel* m_model = nullptr;
    QTextCharFormat* m_defaultFormat = nullptr;
    QTimer* m_themeRefreshTimer = nullptr;
    bool m_scroll = false;
    bool m_scrolling = false;
    bool m_colorLines = true;
};
