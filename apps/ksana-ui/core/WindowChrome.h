#ifndef KSANA_UI_WINDOW_CHROME_H
#define KSANA_UI_WINDOW_CHROME_H

#include <QObject>
#include <QPointF>

class QWindow;

class WindowChrome : public QObject {
    Q_OBJECT

public:
    explicit WindowChrome(QObject* parent = nullptr);

    Q_INVOKABLE bool isMaximized(QWindow* window) const;
    Q_INVOKABLE void showSystemMenu(QWindow* window, const QPointF& globalPosition);
};

#endif // KSANA_UI_WINDOW_CHROME_H
