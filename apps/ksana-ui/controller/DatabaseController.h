#ifndef KSANA_UI_DATABASE_CONTROLLER_H
#define KSANA_UI_DATABASE_CONTROLLER_H

#include "model/DatabaseListModel.h"

#include <QFutureWatcher>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>

class DatabaseController : public QObject {
    Q_OBJECT
    Q_PROPERTY(DatabaseListModel* databaseModel READ databaseModel CONSTANT)
    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    Q_PROPERTY(bool hasDatabases READ hasDatabases NOTIFY databasesChanged)
    Q_PROPERTY(int accountCount READ accountCount NOTIFY databasesChanged)
    Q_PROPERTY(QStringList accountIds READ accountIds NOTIFY databasesChanged)
    Q_PROPERTY(QString selectedAccount READ selectedAccount NOTIFY databasesChanged)
    Q_PROPERTY(QVariantList accountSummaries READ accountSummaries NOTIFY databasesChanged)
    Q_PROPERTY(QVariantList storageSummaries READ storageSummaries NOTIFY databasesChanged)
    Q_PROPERTY(int databaseCount READ databaseCount NOTIFY databasesChanged)
    Q_PROPERTY(QString rootPath READ rootPath NOTIFY rootPathChanged)
    Q_PROPERTY(QString defaultRootPath READ defaultRootPath CONSTANT)
    Q_PROPERTY(QString status READ status NOTIFY statusChanged)

public:
    struct DiscoveryResult {
        QVector<DatabaseListEntry> entries;
        QString rootPath;
        QString error;
        int accountCount = 0;
    };

    explicit DatabaseController(QObject* parent = nullptr);
    ~DatabaseController() override;

    [[nodiscard]] DatabaseListModel* databaseModel();
    [[nodiscard]] bool busy() const noexcept;
    [[nodiscard]] bool hasDatabases() const noexcept;
    [[nodiscard]] int accountCount() const noexcept;
    [[nodiscard]] QStringList accountIds() const;
    [[nodiscard]] QString selectedAccount() const { return selectedAccount_; }
    [[nodiscard]] QString accountSubdirectory() const;
    [[nodiscard]] QString selectedAccountRoot() const;
    Q_INVOKABLE void selectAccount(const QString& accountId);
    [[nodiscard]] QVariantList accountSummaries() const;
    [[nodiscard]] QVariantList storageSummaries() const;
    [[nodiscard]] int databaseCount() const noexcept;
    [[nodiscard]] QString rootPath() const;
    [[nodiscard]] QString defaultRootPath() const;
    [[nodiscard]] QString status() const;

    Q_INVOKABLE void discoverDefault();
    Q_INVOKABLE void discoverFromRoot(const QString& rootPath);
    Q_INVOKABLE void discoverFromUrl(const QUrl& rootUrl);
    Q_INVOKABLE QStringList databasePaths() const;
    Q_INVOKABLE QStringList databasePathsForStorage(const QString& storageName) const;
    Q_INVOKABLE QString databasePathForRole(const QString& role) const;
    Q_INVOKABLE QString selfUsernameForRole(const QString& role) const;
    Q_INVOKABLE QString attachRootForRole(const QString& role) const;
    Q_INVOKABLE void clear();

signals:
    void busyChanged();
    void databasesChanged();
    void accountReady();
    void rootPathChanged();
    void statusChanged();

private:
    void startDiscovery(QString rootPath);
    void setBusy(bool busy);
    void setStatus(QString status);
    void finishDiscovery(DiscoveryResult result);
    [[nodiscard]] const DatabaseListEntry* entryForRole(const QString& role) const;

    void applyAccount(const QString& accountId);
    [[nodiscard]] QString rootKey() const;
    DatabaseListModel databaseModel_;
    QFutureWatcher<DiscoveryResult>* watcher_ = nullptr;
    bool busy_ = false;
    QVector<DatabaseListEntry> allEntries_;
    QString selectedAccount_;
    QString rootPath_;
    QString status_;
};

#endif // KSANA_UI_DATABASE_CONTROLLER_H
