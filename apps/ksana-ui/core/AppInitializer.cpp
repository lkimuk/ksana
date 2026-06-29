#include "core/AppInitializer.h"

#include "controller/DatabaseController.h"
#include "controller/DecryptionController.h"
#include "controller/ImageRecoveryController.h"
#include "controller/MessageController.h"
#include "controller/MomentController.h"
#include "core/ApplicationController.h"
#include "core/WindowChrome.h"

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

AppInitializer::AppInitializer(QGuiApplication& app, QQmlApplicationEngine& engine)
    : app_(app)
    , engine_(engine)
{
}

void AppInitializer::initializeAll()
{
    initializeApplication();
    initializeContext();
    initializeQmlModules();
}

void AppInitializer::autoDisableDebugOutput()
{
#ifdef QT_NO_DEBUG_OUTPUT
    qputenv("QT_LOGGING_RULES", QByteArray("qml=false"));
#endif
}

void AppInitializer::initializeApplication()
{
    QGuiApplication::setApplicationName(QStringLiteral("Ksana"));
    QGuiApplication::setOrganizationName(QStringLiteral("Ksana"));
    QGuiApplication::setApplicationVersion(QStringLiteral(KSANA_VERSION));
    QGuiApplication::setWindowIcon(QIcon(QStringLiteral(":/icons/shield.svg")));
    QQuickStyle::setStyle(QStringLiteral("Material"));
}

void AppInitializer::initializeContext()
{
    applicationController_ = new ApplicationController(&engine_);
    databaseController_ = new DatabaseController(&engine_);
    decryptionController_ = new DecryptionController(&engine_);
    messageController_ = new MessageController(&engine_);
    momentController_ = new MomentController(&engine_);
    imageRecoveryController_ = new ImageRecoveryController(&engine_);
    windowChrome_ = new WindowChrome(&engine_);

    auto* context = engine_.rootContext();
    context->setContextProperty(QStringLiteral("appVersion"), QStringLiteral(KSANA_VERSION));
    context->setContextProperty(QStringLiteral("applicationController"), applicationController_);
    context->setContextProperty(QStringLiteral("databaseController"), databaseController_);
    context->setContextProperty(QStringLiteral("decryptionController"), decryptionController_);
    context->setContextProperty(QStringLiteral("messageController"), messageController_);
    context->setContextProperty(QStringLiteral("momentController"), momentController_);
    context->setContextProperty(QStringLiteral("imageRecoveryController"), imageRecoveryController_);
    context->setContextProperty(QStringLiteral("windowChrome"), windowChrome_);
}

void AppInitializer::initializeQmlModules()
{
    engine_.addImportPath(QStringLiteral("qrc:/"));
}
