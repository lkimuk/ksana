#include "core/AppInitializer.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QStandardPaths>
#include <QUrl>

#include <iostream>
#include <memory>

namespace {

class StartupLog {
public:
    StartupLog()
    {
        const auto appData =
            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        const auto logDir =
            appData.isEmpty() ? QCoreApplication::applicationDirPath() : appData;

        if (!openInDirectory(logDir)) {
            openInDirectory(QCoreApplication::applicationDirPath());
        }
        write(QStringLiteral("startup"));
    }

    void write(const QString& message)
    {
        if (!file_) {
            return;
        }
        const auto line = QStringLiteral("[%1] %2\n")
                              .arg(QDateTime::currentDateTime().toString(Qt::ISODateWithMs),
                                  message);
        file_->write(line.toUtf8());
        file_->flush();
    }

private:
    bool openInDirectory(const QString& directory)
    {
        if (directory.isEmpty()) {
            return false;
        }
        QDir().mkpath(directory);
        file_ = std::make_unique<QFile>(QDir(directory).filePath(QStringLiteral("ksana-ui.log")));
        if (file_->open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text)) {
            return true;
        }
        file_.reset();
        return false;
    }

    std::unique_ptr<QFile> file_;
};

StartupLog* startupLog = nullptr;

void log_message(QtMsgType type, const QMessageLogContext& context, const QString& message)
{
    const char* level = "info";
    switch (type) {
    case QtDebugMsg:
        level = "debug";
        break;
    case QtInfoMsg:
        level = "info";
        break;
    case QtWarningMsg:
        level = "warning";
        break;
    case QtCriticalMsg:
        level = "critical";
        break;
    case QtFatalMsg:
        level = "fatal";
        break;
    }

    const auto formatted = QStringLiteral("%1: %2 (%3:%4)")
                               .arg(QLatin1String(level),
                                   message,
                                   QString::fromUtf8(context.file ? context.file : ""),
                                   QString::number(context.line));
    std::cerr << formatted.toStdString() << '\n';
    if (startupLog) {
        startupLog->write(formatted);
    }
}

} // namespace

int main(int argc, char** argv)
{
    AppInitializer::autoDisableDebugOutput();

    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Ksana"));
    QGuiApplication::setOrganizationName(QStringLiteral("Ksana"));
    StartupLog log;
    startupLog = &log;
    qInstallMessageHandler(log_message);

    QQmlApplicationEngine engine;

    AppInitializer initializer(app, engine);
    initializer.initializeAll();

    QObject::connect(&engine, &QQmlApplicationEngine::warnings,
        [](const QList<QQmlError>& warnings) {
            for (const QQmlError& warning : warnings) {
                std::cerr << warning.toString().toStdString() << '\n';
                if (startupLog) {
                    startupLog->write(warning.toString());
                }
            }
        });

    const QUrl url(u"qrc:/com/ksana/app/main.qml"_qs);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
        &app,
        [url](QObject* object, const QUrl& objectUrl) {
            if (!object && url == objectUrl) {
                if (startupLog) {
                    startupLog->write(QStringLiteral("failed to create QML root object: %1")
                                          .arg(objectUrl.toString()));
                }
                QCoreApplication::exit(-1);
            }
        },
        Qt::QueuedConnection);

    engine.load(url);
    return app.exec();
}
