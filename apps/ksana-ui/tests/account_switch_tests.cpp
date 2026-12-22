#include "controller/DatabaseController.h"
#include "controller/DecryptionController.h"
#include "controller/MessageController.h"
#include "controller/MomentController.h"
#include "core/AppInitializer.h"

#include <QBuffer>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSettings>
#include <QTemporaryDir>
#include <QtTest>
#include <sqlite3.h>

class AccountSwitchTests : public QObject {
    Q_OBJECT

private:
    void checkLocalAvatars(MessageController* messages, QQuickWindow* window, const QString& path)
    {
        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        const auto avatarRow = [](const QString& username, const QString& id, QColor color) {
            QImage image(48, 48, QImage::Format_RGB32);
            image.fill(color);
            QBuffer buffer;
            buffer.open(QIODevice::WriteOnly);
            image.save(&buffer, "PNG");
            return QStringLiteral("INSERT INTO head_image VALUES('%1','%2',x'%3',1);")
                .arg(username, id, QString::fromLatin1(buffer.data().toHex()));
        };
        const auto sql = QStringLiteral(
            "CREATE TABLE head_image(username TEXT, md5 TEXT, image_buffer BLOB, update_time INTEGER);"
            "CREATE TABLE Msg_0(strTalker TEXT, strSender TEXT, createTime INTEGER, type INTEGER, content TEXT, isSend INTEGER);"
            "INSERT INTO Msg_0 VALUES('alice','',100,1,'Hello',0),"
            "('alice','',110,1,'Hi',1),"
            "('team@chatroom','alice',200,1,'Hello team',0),"
            "('team@chatroom','me',300,1,'Hi Alice',0),"
            "('team@chatroom','bob',400,1,'No avatar',0);")
            + avatarRow("alice", "alice_image", QColor("#ed9150"))
            + avatarRow("team@chatroom", "team_image", QColor("#579ddd"))
            + avatarRow("me", "self_image", QColor("#5cbba5"));
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);

        messages->setMessageDbPath(path);
        messages->setHeadImagesDbPath(path);
        messages->setSelfUsername("me");
        messages->loadMessages();
        QTRY_VERIFY(!messages->busy());
        QCOMPARE(messages->conversationCount(), 2);
        auto* list = messages->filteredConversations();
        const auto team = list->index(0, 0).data(ChatConversationListModel::AvatarUrlRole).toUrl();
        const auto alice = list->index(1, 0).data(ChatConversationListModel::AvatarUrlRole).toUrl();
        QVERIFY(team.isLocalFile() && alice.isLocalFile());
        QCOMPARE(team.fileName(), "team_image.png");
        QCOMPARE(alice.fileName(), "alice_image.png");
        QCOMPARE(messages->selectedConversationAvatarUrl(), team);
        auto* thread = messages->threadMessageModel();
        const auto senderAvatar = [thread](int row) {
            return thread->index(row, 0).data(ChatMessageListModel::SenderAvatarUrlRole).toUrl();
        };
        QCOMPARE(thread->rowCount(), 3);
        QCOMPARE(senderAvatar(0), alice);
        QCOMPARE(senderAvatar(1).fileName(), "self_image.png");
        QVERIFY(senderAvatar(2).isEmpty());
        auto* header = window->findChild<QQuickItem*>("threadHeaderAvatar");
        QVERIFY(header);
        QTRY_VERIFY(header->property("hasPhoto").toBool());
        QCOMPARE(header->property("source").toUrl(), team);
        const auto screenshots = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            QTest::qWait(150);
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("messages-avatars.png")));
        }
        messages->selectConversation("alice");
        QCOMPARE(thread->rowCount(), 2);
        QCOMPARE(senderAvatar(0), alice);
        QCOMPARE(senderAvatar(1).fileName(), "self_image.png");
        QTRY_COMPARE(header->property("source").toUrl(), alice);
        QTRY_VERIFY(header->property("hasPhoto").toBool());
    }

private slots:
    void switchAccounts()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QSettings::setDefaultFormat(QSettings::IniFormat);
        QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temp.path());
        qputenv("USERPROFILE", temp.path().toLocal8Bit());
        qputenv("HOME", temp.path().toLocal8Bit());
#ifdef Q_OS_WIN
        const QString source = temp.filePath("xwechat_files");
#else
        const QString source = temp.filePath("Documents/xwechat_files");
#endif
        const QString first = "wxid_example_1001", second = "wxid_example_2002";
        const QString output = temp.filePath("output");
        QVERIFY(QDir().mkpath(output));
        for (const auto& account : {first, second}) {
            for (const auto& name : {"message/message_0.db", "sns/sns.db"}) {
                QFile file(source + '/' + account + "/db_storage/" + name);
                QVERIFY(QDir().mkpath(QFileInfo(file).path()));
                QVERIFY(file.open(QIODevice::WriteOnly));
            }
        }
        // A shared file with the right numeric prefix is not proof of ownership.
        QVERIFY(QFile(output + "/001_message_0.db.sqlite").open(QIODevice::WriteOnly));
        QQmlApplicationEngine engine;
        AppInitializer initializer(*qGuiApp, engine);
        initializer.initializeAll();
        auto* db = engine.findChild<DatabaseController*>();
        auto* data = engine.findChild<DecryptionController*>();
        auto* messages = engine.findChild<MessageController*>();
        auto* moments = engine.findChild<MomentController*>();
        QVERIFY(db && data && messages && moments);
        data->setKeyCachePath(temp.filePath("empty.cache"));
        data->setOutputDir(output);
        messages->setAvatarOutputDir(temp.filePath("avatars"));
        engine.load(QUrl::fromLocalFile(QFileInfo("ui/qml/main.qml").absoluteFilePath()));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window);
        auto* picker = window->findChild<QQuickItem*>("accountPicker");
        QVERIFY(picker);
        QTRY_VERIFY(!db->busy());
        QCOMPARE(db->accountCount(), 2);
        QCOMPARE(db->databaseCount(), 2);
        QCOMPARE(db->selectedAccount(), first);
        QVERIFY(!data->hasDecryptedSqlites());
        const auto firstDir = data->accountOutputDir();
        QVERIFY(QDir().mkpath(firstDir));
        const auto sources = db->databasePaths();
        for (int i = 0; i < sources.size(); ++i) {
            QVERIFY(sources[i].contains(first));
            const auto path = firstDir + QString("/%1_%2.sqlite").arg(i + 1, 3, 10, QChar('0'))
                .arg(QFileInfo(sources[i]).fileName());
            sqlite3* sqlite = nullptr;
            QCOMPARE(sqlite3_open(path.toUtf8().constData(), &sqlite), SQLITE_OK);
            const auto sql = sources[i].endsWith("sns.db")
                ? QStringLiteral("CREATE TABLE SnsTimeLine(snsId TEXT,tid TEXT,userName TEXT,nickName TEXT,createTime INTEGER,type INTEGER,contentDesc BLOB,objectDesc BLOB);"
                  "INSERT INTO SnsTimeLine VALUES('1','t1','alice','Alice',100,1,'example',x'');")
                : QStringLiteral("CREATE TABLE Name2Id(user_name TEXT); INSERT INTO Name2Id VALUES('alice');"
                  "CREATE TABLE Msg_0(local_id INTEGER,msgSvrId INTEGER,talkerId INTEGER,real_sender_id INTEGER,isSend INTEGER,createTime INTEGER,type INTEGER,subType INTEGER,strTalker TEXT,strSender TEXT,content BLOB,bytesExtra BLOB);"
                  "INSERT INTO Msg_0 VALUES(1,100,1,1,0,%1,1,0,'alice','alice','example',x'');")
                      .arg(QDateTime::currentSecsSinceEpoch());
            QCOMPARE(sqlite3_exec(sqlite, sql.toUtf8().constData(), nullptr, nullptr, nullptr), SQLITE_OK);
            sqlite3_close(sqlite);
        }
        db->discoverFromRoot(source);
        QTRY_VERIFY(!db->busy());
        QCOMPARE(data->decryptedCount(), 2);

        // Loading existing files is not a run. Exercise feedback with synthetic UI
        // events only, without invoking any database processing or the clipboard.
        auto* notice = window->findChild<QQuickItem*>("taskNotice");
        QVERIFY(notice);
        QVERIFY(!notice->isVisible());
        data->taskStarted(2);
        QTRY_VERIFY(notice->isVisible());
        QCOMPARE(notice->property("phase").toString(), "running");
        QCOMPARE(notice->property("account").toString(), first);
        QTRY_VERIFY(notice->property("elapsed").toDouble() > 0);
        data->taskFinished(0, "unverified");
        QCOMPARE(notice->property("phase").toString(), "failed");
        QVERIFY(!notice->property("reason").toString().isEmpty());
        QVERIFY(!notice->property("stamp").toString().isEmpty());
        const auto elapsed = notice->property("elapsed").toDouble();
        window->resize(980, 620);
        QTRY_VERIFY(notice->width() > 0 && notice->height() >= 60);
        const auto screenshots = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            QTest::qWait(150);
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("overview-failed.png")));
        }
        window->setProperty("activeView", "decrypt");
        QVERIFY(notice->isVisible());
        QCOMPARE(notice->property("elapsed").toDouble(), elapsed);
        data->taskStarted(2);
        QCOMPARE(notice->property("finishedAt").toDouble(), 0.0);
        data->taskFinished(1, "finished");
        QCOMPARE(notice->property("phase").toString(), "partial");
        QVERIFY(notice->property("summary").toString().contains("1 / 2"));
        if (!screenshots.isEmpty()) {
            QTest::qWait(150);
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("details-partial.png")));
        }
        data->taskStarted(2);
        data->taskFinished(2, "finished");
        QCOMPARE(notice->property("phase").toString(), "success");
        QVERIFY(notice->property("reason").toString().isEmpty());
        data->taskStarted(2);
        data->taskFinished(0, "interrupted");
        QCOMPARE(notice->property("phase").toString(), "interrupted");
        data->taskStarted(20);
        data->taskFinished(0, "cacheMiss");
        QCOMPARE(notice->property("phase").toString(), "failed");
        QVERIFY(notice->property("summary").toString().contains("0 / 20"));
        QVERIFY(!notice->property("reason").toString().isEmpty());
        data->taskStarted(2);
        data->taskFinished(0, "private-error:" + source + first);
        const auto diagnostic = notice->property("diagnostic").toString();
        QVERIFY(diagnostic.contains("0 / 2"));
        QVERIFY(!diagnostic.contains(first));
        QVERIFY(!diagnostic.contains(temp.path()));
        QVERIFY(!diagnostic.contains("private-error"));
        window->setProperty("activeView", "messages");
        QVERIFY(!notice->isVisible());
        QTRY_VERIFY(!messages->busy());
        QCOMPARE(messages->exportedCount(), 1);
        auto* search = window->findChild<QQuickItem*>("conversationSearch");
        QVERIFY(search);
        search->setProperty("text", "no-matches");
        QCOMPARE(messages->filteredConversations()->rowCount(), 0);
        search->setProperty("text", "EXAMPLE");
        QCOMPARE(messages->filteredConversations()->rowCount(), 1);
        messages->openHeatmap("alice", "Alice");
        QTRY_VERIFY(!messages->heatmapBusy());
        QVERIFY2(messages->heatmapError().isEmpty(), qPrintable(messages->heatmapError()));
        QCOMPARE(messages->heatmapConversationId(), QStringLiteral("alice"));
        QCOMPARE(messages->heatmapTitle(), QStringLiteral("Alice"));
        QCOMPARE(messages->heatmapCells().size(), 371);
        QCOMPARE(messages->heatmapTotalCount(), 1);
        QCOMPARE(messages->heatmapActiveDays(), 1);
        QCOMPARE(messages->heatmapMaxCount(), 1);
        QCOMPARE(messages->heatmapLongestStreak(), 1);
        QVERIFY(!messages->heatmapMonthLabels().isEmpty());
        const auto today = QDate::currentDate();
        const auto start = today.addDays(1 - today.dayOfWeek() - 52 * 7);
        QCOMPARE(messages->heatmapRangeText(),
            QStringLiteral("%1 至 %2").arg(start.toString(Qt::ISODate), today.toString(Qt::ISODate)));
        bool foundToday = false;
        for (const auto& value : messages->heatmapCells()) {
            const auto cell = value.toMap();
            const auto date = QDate::fromString(cell.value(QStringLiteral("date")).toString(), Qt::ISODate);
            QCOMPARE(cell.value(QStringLiteral("future")).toBool(), date > today);
            if (date == today) {
                QCOMPARE(cell.value(QStringLiteral("count")).toInt(), 1);
                QVERIFY(cell.value(QStringLiteral("level")).toInt() > 0);
                foundToday = true;
            }
        }
        QVERIFY(foundToday);
        messages->clearHeatmap();
        QVERIFY(messages->heatmapConversationId().isEmpty());
        QVERIFY(messages->heatmapCells().isEmpty());
        messages->openHeatmap("alice", "Alice");
        QTRY_VERIFY(!messages->heatmapBusy());
        auto* heatmapPopup = window->findChild<QObject*>("heatmapDialog");
        QVERIFY2(heatmapPopup, "heatmap popup should be exposed");
        QVERIFY(QMetaObject::invokeMethod(heatmapPopup, "open"));
        auto* heatmapGrid = window->findChild<QQuickItem*>("heatmapGrid");
        QTRY_VERIFY(heatmapGrid && heatmapGrid->isVisible());
        const auto heatmapScreenshots = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
        if (!heatmapScreenshots.isEmpty()) {
            QTest::qWait(200);
            QVERIFY(window->grabWindow().save(QDir(heatmapScreenshots).filePath("messages-heatmap.png")));
        }
        QVERIFY(QMetaObject::invokeMethod(heatmapPopup, "close"));
        QTRY_VERIFY(messages->heatmapConversationId().isEmpty());
        search->setProperty("text", "");
        checkLocalAvatars(messages, window, temp.filePath("avatar-test.sqlite"));
        messages->openHeatmap("alice", "Alice");
        QTRY_VERIFY(!messages->heatmapBusy());
        window->setProperty("activeView", "moments");
        QTRY_VERIFY(!moments->busy());
        QCOMPARE(moments->postCount(), 1);
        QVERIFY(picker->isEnabled());
        picker->forceActiveFocus();
        QTest::keyClick(window, Qt::Key_Down);
        QTRY_COMPARE(db->selectedAccount(), second);
        QCOMPARE(notice->property("phase").toString(), "idle");
        QVERIFY(notice->property("account").toString().isEmpty());
        QVERIFY(!notice->property("hasRun").toBool());
        QVERIFY(data->accountOutputDir() != firstDir);
        QVERIFY(!data->hasDecryptedSqlites());
        QVERIFY(!data->busy());
        QCOMPARE(messages->conversationCount(), 0);
        QVERIFY(search->property("text").toString().isEmpty());
        QVERIFY(messages->selectedConversationId().isEmpty());
        QVERIFY(messages->selectedConversationAvatarUrl().isEmpty());
        QVERIFY(messages->headImagesDbPath().isEmpty());
        QVERIFY(messages->messageDbPath().isEmpty());
        QVERIFY(messages->selfUsername().isEmpty());
        QVERIFY(moments->snsDbPath().isEmpty());
        QCOMPARE(moments->postCount(), 0);
        db->selectAccount("invalid");
        QCOMPARE(db->selectedAccount(), second);
        DatabaseController restored;
        restored.discoverFromRoot(source);
        QTRY_VERIFY(!restored.busy());
        QCOMPARE(restored.selectedAccount(), second);
        for (const auto& path : restored.databasePaths()) {
            QVERIFY(path.contains(second));
        }
        db->selectAccount(first);
        QCOMPARE(data->accountOutputDir(), firstDir);
        QCOMPARE(data->decryptedCount(), 2);
        QVERIFY(!moments->snsDbPath().isEmpty());
        QTRY_VERIFY(!moments->busy());
        QVERIFY2(moments->postCount() == 1, qPrintable(moments->status()));
        QCOMPARE(picker->property("currentIndex").toInt(), 0);
        window->setProperty("activeView", "messages");
        QTRY_VERIFY(!messages->busy());
        QCOMPARE(messages->exportedCount(), 1);
        db->selectAccount(second);
        QCOMPARE(messages->exportedCount(), 0);
        QVERIFY(!data->busy());
        QVERIFY(QDir(source).rename(second, "../removed"));
        db->discoverFromRoot(source);
        QTRY_VERIFY(!db->busy() && !messages->busy());
        QCOMPARE(db->selectedAccount(), first);
        QVERIFY(!picker->isEnabled());
        QCOMPARE(messages->exportedCount(), 1);
        db->discoverFromRoot(temp.filePath("missing"));
        QTRY_VERIFY(!db->busy());
        QVERIFY(db->selectedAccount().isEmpty());
        QCOMPARE(db->databaseCount(), 0);
        QCOMPARE(messages->exportedCount(), 0);
        QVERIFY(!data->hasDecryptedSqlites());
    }
};

QTEST_MAIN(AccountSwitchTests)
#include "account_switch_tests.moc"
