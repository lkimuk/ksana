#ifndef KSANA_UI_APP_INITIALIZER_H
#define KSANA_UI_APP_INITIALIZER_H

#include <QObject>

class ApplicationController;
class DatabaseController;
class DecryptionController;
class ImageRecoveryController;
class MessageController;
class MomentController;
class QGuiApplication;
class QQmlApplicationEngine;
class WindowChrome;

class AppInitializer {
public:
    AppInitializer(QGuiApplication& app, QQmlApplicationEngine& engine);

    void initializeAll();

    static void autoDisableDebugOutput();

private:
    void initializeApplication();
    void initializeContext();
    void initializeQmlModules();

    QGuiApplication& app_;
    QQmlApplicationEngine& engine_;
    ApplicationController* applicationController_ = nullptr;
    DatabaseController* databaseController_ = nullptr;
    DecryptionController* decryptionController_ = nullptr;
    MessageController* messageController_ = nullptr;
    MomentController* momentController_ = nullptr;
    ImageRecoveryController* imageRecoveryController_ = nullptr;
    WindowChrome* windowChrome_ = nullptr;
};

#endif // KSANA_UI_APP_INITIALIZER_H
