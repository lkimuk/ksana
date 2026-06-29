#ifndef KSANA_UI_APPLICATION_CONTROLLER_H
#define KSANA_UI_APPLICATION_CONTROLLER_H

#include <QObject>
#include <QString>
#include <QUrl>

class ApplicationController : public QObject {
    Q_OBJECT

public:
    explicit ApplicationController(QObject* parent = nullptr);

    Q_INVOKABLE void copyToClipboard(const QString& text) const;
    Q_INVOKABLE QString defaultOutputDirectory() const;
    Q_INVOKABLE QString localPathFromUrl(const QUrl& url) const;
};

#endif // KSANA_UI_APPLICATION_CONTROLLER_H
