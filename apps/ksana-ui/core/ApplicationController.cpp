#include "core/ApplicationController.h"

#include "service/UiPaths.h"

#include <QClipboard>
#include <QGuiApplication>
#include <QStandardPaths>

ApplicationController::ApplicationController(QObject* parent)
    : QObject(parent)
{
}

void ApplicationController::copyToClipboard(const QString& text) const
{
    if (auto* clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(text);
    }
}

QString ApplicationController::defaultOutputDirectory() const
{
    const auto documents = QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
    return documents.isEmpty() ? QString() : documents + QStringLiteral("/ksana-output");
}

QString ApplicationController::localPathFromUrl(const QUrl& url) const
{
    return ksana::ui::localPathFromUrl(url);
}
