#ifndef KSANA_UI_IMAGE_RECOVERY_CONTROLLER_H
#define KSANA_UI_IMAGE_RECOVERY_CONTROLLER_H

#include "model/ImageRecoveryListModel.h"

#include <QFutureWatcher>
#include <QObject>

class ImageRecoveryController : public QObject {
    Q_OBJECT
    Q_PROPERTY(ImageRecoveryListModel* resultModel READ resultModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(QString messageResourceDbPath READ messageResourceDbPath WRITE setMessageResourceDbPath NOTIFY optionsChanged)
    Q_PROPERTY(QString attachRoot READ attachRoot WRITE setAttachRoot NOTIFY optionsChanged)
    Q_PROPERTY(QString outputDir READ outputDir WRITE setOutputDir NOTIFY optionsChanged)
    Q_PROPERTY(QString v2AesKey READ v2AesKey WRITE setV2AesKey NOTIFY optionsChanged)
    Q_PROPERTY(bool autoFindV2Key READ autoFindV2Key WRITE setAutoFindV2Key NOTIFY optionsChanged)
    Q_PROPERTY(int messageCount READ messageCount NOTIFY summaryChanged)
    Q_PROPERTY(int foundCount READ foundCount NOTIFY summaryChanged)
    Q_PROPERTY(int decryptedCount READ decryptedCount NOTIFY summaryChanged)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    explicit ImageRecoveryController(QObject* parent = nullptr);
    ~ImageRecoveryController() override;

    [[nodiscard]] ImageRecoveryListModel* resultModel();
    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] QString messageResourceDbPath() const;
    [[nodiscard]] QString attachRoot() const;
    [[nodiscard]] QString outputDir() const;
    [[nodiscard]] QString v2AesKey() const;
    [[nodiscard]] bool autoFindV2Key() const noexcept;
    [[nodiscard]] int messageCount() const noexcept;
    [[nodiscard]] int foundCount() const noexcept;
    [[nodiscard]] int decryptedCount() const noexcept;
    [[nodiscard]] QString status() const;

    void setMessageResourceDbPath(const QString& value);
    void setAttachRoot(const QString& value);
    void setOutputDir(const QString& value);
    void setV2AesKey(const QString& value);
    void setAutoFindV2Key(bool value);

    Q_INVOKABLE void recoverImages();
    Q_INVOKABLE void clear();

    struct Request {
        QString messageResourceDbPath;
        QString attachRoot;
        QString outputDir;
        QString v2AesKey;
        bool autoFindV2Key = true;
    };

    struct Result {
        QVector<ImageRecoveryListEntry> entries;
        QString status;
        int messageCount = 0;
        int foundCount = 0;
        int decryptedCount = 0;
    };

signals:
    void busyChanged();
    void optionsChanged();
    void summaryChanged();
    void statusChanged();

private:
    void setBusy(bool value);
    void setStatus(QString status);
    void finish(Result result);

    ImageRecoveryListModel resultModel_;
    QFutureWatcher<Result>* watcher_ = nullptr;
    bool busy_ = false;
    QString messageResourceDbPath_;
    QString attachRoot_;
    QString outputDir_;
    QString v2AesKey_;
    bool autoFindV2Key_ = true;
    int messageCount_ = 0;
    int foundCount_ = 0;
    int decryptedCount_ = 0;
    QString status_ = QStringLiteral("Ready");
};

#endif // KSANA_UI_IMAGE_RECOVERY_CONTROLLER_H
