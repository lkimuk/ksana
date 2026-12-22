#include "controller/DatabaseController.h"
#include "controller/DecryptionController.h"
#include "controller/MessageController.h"
#include "controller/MomentController.h"
#include "core/AppInitializer.h"

#include <QBuffer>
#include <QClipboard>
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
        QVERIFY(!messages->openAnalysis("team@chatroom"));
        QVERIFY(!messages->openAnalysis("missing"));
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
        checkTextSelection(window);
        messages->selectConversation("alice");
        QTRY_COMPARE(thread->rowCount(), 2);
        QCOMPARE(senderAvatar(0), alice);
        QCOMPARE(senderAvatar(1).fileName(), "self_image.png");
        QTRY_COMPARE(header->property("source").toUrl(), alice);
        QTRY_VERIFY(header->property("hasPhoto").toBool());
    }

    static QQuickItem* visibleItem(QQuickItem* item, const QString& name)
    {
        if (!item->isVisible()) {
            return nullptr;
        }
        if (item->objectName() == name) {
            return item;
        }
        for (auto* child : item->childItems()) {
            if (auto* found = visibleItem(child, name)) {
                return found;
            }
        }
        return nullptr;
    }

    void checkStickers(MessageController* messages, QQuickWindow* window, const QString& account,
        const QString& path)
    {
        const QString pngId(32, 'a'), gifId(32, 'b'), brokenId(32, 'c');
        const QString folder = account + "/business/emoticon/Persist";
        QVERIFY(QDir().mkpath(folder));
        QImage png(80, 40, QImage::Format_RGB32);
        png.fill(QColor("#53ad98"));
        QVERIFY(png.save(folder + '/' + pngId, "PNG"));
        const QString cache = account + "/cache/2026-12/Emoticon";
        QVERIFY(QDir().mkpath(cache));
        QFile gif(cache + '/' + gifId + ".gif");
        QVERIFY(gif.open(QIODevice::WriteOnly));
        QVERIFY(gif.write(QByteArray::fromBase64(
            "R0lGODlhCAAIAIEAAEetlQAAAAAAAAAAACH/C05FVFNDQVBFMi4wAwEAAAAh+QQAFAAAACwAAAAACAAI"
            "AAAIDwABCBxIsKDBgwgTKkwYEAAh+QQBFAABACwAAAAACAAIAIH5lVsAAAAAAAAAAAAIDwABCBxIsKDBgwgTKkwYEAA7")) > 0);
        gif.close();
        QFile invalid(folder + '/' + brokenId);
        QVERIFY(invalid.open(QIODevice::WriteOnly));
        invalid.write("not an image");
        invalid.close();

        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        const auto sql = QStringLiteral(
            "CREATE TABLE kNonStoreEmoticonTable(md5 TEXT, caption TEXT, cdn_url TEXT);"
            "INSERT INTO kNonStoreEmoticonTable VALUES('%3','Wave','https://example.invalid/wave');"
            "CREATE TABLE Msg_0(strTalker TEXT, create_time INTEGER, local_type INTEGER, message_content TEXT);"
            "INSERT INTO Msg_0 VALUES('alice',100,1,'Hi[Facepalm][捂脸][not-a-tag]'),"
            "('alice',110,47,'<msg><emoji md5=\"%1\"/></msg>'),"
            "('alice',120,47,'<msg><emoji androidmd5=\"%2\"/></msg>'),"
            "('alice',130,47,'<msg><emoji md5=\"%3\"/></msg>'),"
            "('alice',140,47,'<msg><emoji cdnurl=\"https://example.invalid/remote\"/></msg>'),"
            "('bob',90,47,'<msg><emoticon md5=\"%2\"/></msg>'),"
            "('carol',95,1,'Hi[Facepalm]');").arg(pngId.toUpper(), gifId, brokenId);
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);
        messages->setMessageDbPath(path);
        messages->setHeadImagesDbPath({});
        messages->loadMessages(path);
        QTRY_VERIFY(!messages->busy());
        auto* thread = messages->threadMessageModel();
        QCOMPARE(thread->rowCount(), 5);
        messages->filterConversations("[捂脸]");
        QCOMPARE(messages->filteredConversations()->rowCount(), 1);
        messages->filterConversations({});
        QCOMPARE(thread->entries().at(0).content, QStringLiteral("Hi🤦🤦[not-a-tag]"));
        QCOMPARE(thread->entries().at(1).sticker.image.size, QSize(80, 40));
        QVERIFY(!thread->entries().at(1).sticker.image.animated);
        QVERIFY(thread->entries().at(2).sticker.image.animated);
        QCOMPARE(thread->entries().at(3).content, QStringLiteral("[表情] Wave"));
        QVERIFY(thread->entries().at(3).sticker.image.url.isEmpty());
        QCOMPARE(thread->entries().at(4).content, QStringLiteral("[表情]"));
        QVERIFY(thread->entries().at(4).sticker.image.url.isEmpty());
        QTRY_VERIFY(visibleItem(window->contentItem(), "staticStickerImage"));
        QTRY_VERIFY(visibleItem(window->contentItem(), "stickerText"));
        QCOMPARE(visibleItem(window->contentItem(), "stickerText")->property("text").toString(),
            QStringLiteral("[表情] Wave"));
        QTRY_VERIFY(visibleItem(window->contentItem(), "animatedStickerImage"));
        auto* animated = visibleItem(window->contentItem(), "animatedStickerImage");
        QTRY_VERIFY(animated->property("playing").toBool());
        const int frame = animated->property("currentFrame").toInt();
        QTRY_VERIFY(animated->property("currentFrame").toInt() != frame);
        const auto screenshots = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("messages-stickers.png")));
        }
        messages->selectConversation("bob");
        QTRY_COMPARE(thread->rowCount(), 1);
        QCOMPARE(thread->entries().first().sticker.image.url, QUrl::fromLocalFile(gif.fileName()));
        const auto xml = QStringLiteral("<emoji md5=\"%1\"/>").arg(gifId);
        ksana::ui::ChatEmoticons isolated({}, {});
        QVERIFY(isolated.resolve(xml).image.url.isEmpty());
        QVERIFY(isolated.resolve("<emoji md5=\"../bad\"/>").image.url.isEmpty());
    }

    void checkCopyMenu(QQuickWindow* window, const QPoint& point, const QString& label, const QString& expected)
    {
        QGuiApplication::clipboard()->clear();
        QTest::mouseClick(window, Qt::RightButton, Qt::NoModifier, point);
        QTRY_VERIFY(visibleItem(window->contentItem(), "copyMessageText"));
        auto* item = visibleItem(window->contentItem(), "copyMessageText");
        QCOMPARE(item->property("text").toString(), label);
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
            item->mapToScene(item->boundingRect().center()).toPoint());
        QTRY_COMPARE(QGuiApplication::clipboard()->text(), expected);
        QTRY_VERIFY(!visibleItem(window->contentItem(), "copyMessageText"));
    }

    void checkTextSelection(QQuickWindow* window)
    {
        // Only the offscreen platform has an isolated clipboard.
        if (QGuiApplication::platformName() != "offscreen") {
            return;
        }
        QTRY_VERIFY(visibleItem(window->contentItem(), "messageBody"));
        auto* body = visibleItem(window->contentItem(), "messageBody");
        QCOMPARE(body->property("text").toString(), QStringLiteral("Hello team"));
        QVERIFY(body->property("readOnly").toBool());
        const auto point = [body](qreal x) {
            return body->mapToScene(QPointF(x, body->height() / 2)).toPoint();
        };
        checkCopyMenu(window, point(-5), QStringLiteral("复制"), QStringLiteral("Hello team"));
        QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, point(1));
        QTest::mouseMove(window, point(body->width() * 0.5));
        QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, point(body->width() * 0.5));
        const auto selected = body->property("selectedText").toString();
        QVERIFY(!selected.isEmpty() && selected.size() < 10);
        QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
        QCOMPARE(QGuiApplication::clipboard()->text(), selected);
        checkCopyMenu(window, point(3), QStringLiteral("复制选中内容"), selected);
        QTest::mouseDClick(window, Qt::LeftButton, Qt::NoModifier, point(body->width() * 0.8));
        QTRY_COMPARE(body->property("selectedText").toString().trimmed(), QStringLiteral("team"));
    }

    void checkReplies(MessageController* messages, QQuickWindow* window, const QString& path)
    {
        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        const auto sql = QStringLiteral(
            "CREATE TABLE Msg_0(strTalker TEXT, create_time INTEGER, local_type INTEGER, isSend INTEGER, message_content TEXT);"
            "INSERT INTO Msg_0 VALUES"
            "('alice',100,49,0,'<msg><appmsg><title>那我们周六见[微笑]</title><type>57</type><refermsg>"
            "<type>1</type><displayname>小林</displayname><content>周六上午一起去公园吧[Facepalm]。%1\n东门  集合</content>"
            "</refermsg></appmsg></msg>'),"
            "('alice',110,49,1,'<msg><appmsg><title>好，九点半到。</title><type>57</type><refermsg>"
            "<type>49</type><displayname>阿宁</displayname><content>&lt;msg&gt;&lt;appmsg appid=&quot;&quot;&gt;"
            "&lt;title&gt;那我们周六见[微笑]&lt;/title&gt;&lt;type&gt;57&lt;/type&gt;"
            "&lt;refermsg&gt;&lt;content&gt;older message&lt;/content&gt;&lt;/refermsg&gt;&lt;/appmsg&gt;&lt;/msg&gt;"
            "</content></refermsg></appmsg></msg>'),"
            "('alice',120,49,0,'<msg><appmsg><title>这张拍得真好</title><type>57</type><refermsg>"
            "<type>3</type><displayname>小林</displayname><content><![CDATA[<msg><img width=\"50\"/></msg>]]></content>"
            "</refermsg></appmsg></msg>'),"
            "('alice',130,49,1,'<msg><appmsg><title>听到了</title><type>57</type><refermsg>"
            "<type>34</type><displayname>阿宁</displayname><content>voice</content></refermsg></appmsg></msg>'),"
            "('bob',90,49,0,'<msg><appmsg><title>收到</title><type>57</type><refermsg>"
            "<type>47</type><fromusr>me</fromusr><content><![CDATA[<emoji md5=\"abc\"/>]]></content></refermsg></appmsg></msg>'),"
            "('bob',95,49,1,'<msg><appmsg><title>再发一次吧</title><type>57</type><refermsg>"
            "<type>49</type><content>&lt;msg&gt;&lt;appmsg&gt;&lt;broken&gt;</content></refermsg></appmsg></msg>'),"
            "('bob',98,49,0,'<msg><appmsg><title>正文保留[Facepalm]</title><type>57</type><refermsg/></appmsg></msg>');")
            .arg(QStringLiteral("天气不错，带上相机和水，咱们在公园东门集合。").repeated(5));
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);
        messages->setMessageDbPath(path);
        messages->setSelfUsername("me");
        messages->loadMessages();
        QTRY_VERIFY(!messages->busy());
        auto* thread = messages->threadMessageModel();
        QCOMPARE(thread->rowCount(), 4);
        const auto& entries = thread->entries();
        QCOMPARE(entries[0].content, QStringLiteral("那我们周六见🙂"));
        QCOMPARE(entries[0].quoteAuthor, QStringLiteral("小林"));
        QVERIFY(entries[0].quoteText.contains(QStringLiteral("公园吧🤦")));
        QCOMPARE(entries[1].content, QStringLiteral("好，九点半到。"));
        QCOMPARE(entries[1].quoteText, entries[0].content);
        QCOMPARE(entries[2].quoteText, QStringLiteral("[图片]"));
        QCOMPARE(entries[3].quoteText, QStringLiteral("[语音]"));
        QCOMPARE(messages->conversationModel()->entries().first().preview, entries[3].content);
        QTRY_VERIFY(visibleItem(window->contentItem(), "incomingQuote"));
        QTRY_VERIFY(visibleItem(window->contentItem(), "outgoingQuote"));
        auto* incoming = visibleItem(window->contentItem(), "incomingQuote");
        auto* outgoing = visibleItem(window->contentItem(), "outgoingQuote");
        QTRY_COMPARE(incoming->property("lineCount").toInt(), 2);
        QVERIFY(incoming->property("truncated").toBool());
        QCOMPARE(outgoing->property("text").toString(), QStringLiteral("阿宁：那我们周六见🙂"));
        const auto screenshots = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            QTest::qWait(150);
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("messages-replies.png")));
        }
        if (QGuiApplication::platformName() == "offscreen") {
            const auto pos = incoming->mapToScene(QPointF(12, 6)).toPoint();
            QVERIFY(entries[0].quoteText.endsWith(QStringLiteral("\n东门  集合")));
            checkCopyMenu(window, pos, QStringLiteral("复制引用原文"), entries[0].quoteText);
            auto* editor = visibleItem(window->contentItem(), "quoteEditor");
            QVERIFY(editor);
            QTest::mousePress(window, Qt::LeftButton, Qt::NoModifier, pos);
            QTest::mouseMove(window, pos + QPoint(55, 0));
            QTest::mouseRelease(window, Qt::LeftButton, Qt::NoModifier, pos + QPoint(55, 0));
            const auto part = editor->property("selectedText").toString();
            QVERIFY(!part.isEmpty() && part.size() < entries[0].quoteText.size());
            QTest::keyClick(window, Qt::Key_C, Qt::ControlModifier);
            QCOMPARE(QGuiApplication::clipboard()->text(), part);
            checkCopyMenu(window, pos, QStringLiteral("复制选中内容"), part);
            auto* body = visibleItem(window->contentItem(), "messageBody");
            QVERIFY(body);
            checkCopyMenu(window, body->mapToScene(body->boundingRect().center()).toPoint(),
                QStringLiteral("复制"), entries[0].content);
        }
        messages->selectConversation("bob");
        QTRY_COMPARE(thread->rowCount(), 3);
        QCOMPARE(entries[0].quoteText, QStringLiteral("[表情]"));
        QCOMPARE(entries[0].quoteAuthor, QStringLiteral("我"));
        QCOMPARE(entries[1].quoteText, QStringLiteral("[原消息不可用]"));
        QCOMPARE(entries[2].content, QStringLiteral("正文保留🤦"));
        QCOMPARE(entries[2].quoteText, QStringLiteral("[原消息不可用]"));
    }

    void checkHistory(MessageController* messages, QQuickWindow* window, const QString& root)
    {
        const auto recent = root + "/014_message_0.db.sqlite";
        const auto older = root + "/015_message_1.db.sqlite";
        const auto noon = QDate::currentDate().addDays(-1).startOfDay().addSecs(43200).toSecsSinceEpoch();
        for (const auto& path : {recent, older}) {
            const bool old = path == older;
            sqlite3* db = nullptr;
            QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
            QString sql = QStringLiteral(
                "BEGIN; CREATE TABLE Name2Id(user_name TEXT);"
                "CREATE TABLE Msg_0(talkerId INTEGER, server_id INTEGER, create_time INTEGER,"
                "local_type INTEGER, isSend INTEGER, message_content TEXT);");
            sql += old ? "INSERT INTO Name2Id VALUES('bob'),('alice');"
                         "INSERT INTO Msg_0 VALUES(1,1,123,1,0,'older only');"
                       : "INSERT INTO Name2Id VALUES('alice');";
            // Different Name2Id maps, one overlapping server ID, and ties across page boundaries.
            for (int i = old ? 1 : 126; i <= (old ? 126 : 235); ++i) {
                const auto time = noon + (i - 1) / 25;
                QString text = QString::number(i);
                if (i >= 228) {
                    const QStringList sample = {"周六有空吗？", "有啊，怎么了？", "一起去拍照吧", "去上次那个公园？",
                        "对，听说湖边的梅花开了。", "那我带上相机", "九点在东门碰头可以吗？", "好，到时候见[微笑]"};
                    text = sample.at(i - 228);
                } else if (i % 7 == 0) {
                    text += QStringLiteral("\n第二行");
                }
                sql += QStringLiteral("INSERT INTO Msg_0 VALUES(%1,%2,%3,1,%4,'%5');")
                    .arg(old ? 2 : 1).arg(i % 3 == 0 && i != 126 ? 0 : i)
                    .arg(old ? time * 1000 : time).arg(i % 2).arg(text);
            }
            sql += "COMMIT;";
            const auto rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
            sqlite3_close(db);
            QCOMPARE(rc, SQLITE_OK);
        }
        messages->useMessageArtifacts({older, recent, recent, root + "/biz_message_0.db.sqlite",
            root + "/012_message_fts.db.sqlite", root + "/013_message_resource.db.sqlite"});
        messages->loadMessages();
        QTRY_VERIFY(!messages->busy());
        QCOMPARE(messages->exportedCount(), 236);
        QCOMPARE(messages->conversationCount(), 2);
        QCOMPARE(messages->selectedConversationMessageCount(), 235);
        QCOMPARE(messages->conversationModel()->entries().first().messageCount, 235);
        auto* model = messages->threadMessageModel();
        auto* view = window->findChild<QQuickItem*>("messageThread");
        QVERIFY(view);
        QTRY_VERIFY(view->property("atYEnd").toBool());
        QCOMPARE(model->rowCount(), 100);
        QCOMPARE(model->entries().first().content, "136");
        QVERIFY(messages->hasOlderMessages());
        const auto screenshots = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            QTest::qWait(150);
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("messages-history.png")));
        }
        messages->openHeatmap("alice", "Alice");
        QTRY_VERIFY(!messages->heatmapBusy());
        QCOMPARE(messages->heatmapTotalCount(), 235);
        QCOMPARE(messages->heatmapMaxCount(), 235);
        messages->clearHeatmap();
        QVERIFY(messages->openAnalysis("alice"));
        auto* report = messages->analysis();
        QTRY_VERIFY(!report->busy());
        QCOMPARE(report->stats().value("total").toInt(), 235);
        QCOMPARE(report->stats().value("me").toInt(), 118);
        QCOMPARE(report->stats().value("active").toInt(), 1);
        QCOMPARE(report->stats().value("startMe").toInt(), 1);
        QCOMPARE(report->stats().value("medianPeer").toDouble(), 0.0);
        report->clear();
        QCOMPARE(model->rowCount(), 100);

        QSignalSpy inserts(model, &QAbstractItemModel::rowsInserted);
        QVERIFY(QMetaObject::invokeMethod(view, "positionViewAtBeginning"));
        QVERIFY(QMetaObject::invokeMethod(view, "forceLayout"));
        auto* first = visibleItem(view, "messageBody");
        QVERIFY(first);
        QCOMPARE(first->property("text").toString(), "136");
        const auto y = first->mapToScene(QPointF()).y();
        QTRY_COMPARE(model->rowCount(), 200);
        QCOMPARE(model->entries().first().content, "36");
        QTest::qWait(80);
        QVERIFY(!view->property("atYEnd").toBool());
        QVERIFY(!view->property("atYBeginning").toBool());
        auto* content = view->property("contentItem").value<QQuickItem*>();
        QVERIFY(content);
        bool found = false;
        for (auto* item : content->childItems()) {
            auto* body = visibleItem(item, "messageBody");
            if (body && body->property("text").toString() == "136") {
                QVERIFY(qAbs(body->mapToScene(QPointF()).y() - y) < 2);
                found = true;
            }
        }
        QVERIFY(found);
        QVERIFY(QMetaObject::invokeMethod(view, "positionViewAtBeginning"));
        QTRY_COMPARE(model->rowCount(), 235);
        QCOMPARE(messages->selectedConversationMessageCount(), 235);
        for (int i = 1; i < 228; ++i) {
            QCOMPARE(model->entries().at(i - 1).content.section('\n', 0, 0), QString::number(i));
        }
        QVERIFY(!messages->hasOlderMessages());
        messages->loadOlderMessages();
        QCOMPARE(inserts.size(), 2);
        QVERIFY(!messages->pageLoading());
        messages->selectConversation("bob");
        messages->selectConversation("alice");
        QTRY_COMPARE(model->rowCount(), 100);
        messages->loadOlderMessages();
        messages->selectConversation("bob");
        QTRY_COMPARE(model->rowCount(), 1);
        QCOMPARE(model->entries().first().content, "older only");
        messages->selectConversation("alice");
        messages->clear();
        QTest::qWait(80);
        QCOMPARE(model->rowCount(), 0);
        QVERIFY(!messages->pageLoading());
        messages->loadMessages();
        QTRY_VERIFY(!messages->busy());
    }

    void checkAnalysis(MessageController* messages, QQuickWindow* window, const QString& path)
    {
        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        QString sql = "BEGIN;CREATE TABLE Msg_0(strTalker TEXT,createTime INTEGER,isSend INTEGER,type INTEGER,content TEXT);";
        const auto today = QDate::currentDate();
        int count = 0, wordCount = 0;
        const QStringList phrases{"周末一起去公园散步[微笑]", "下班去喝咖啡", "公园的樱花开了", "记得带相机", "晚安🤦", "咖啡 咖啡", "公园见！", "小李去杭州了"};
        for (int i = 0; i < 420; ++i) {
            if ((i % 11) < 4 || (i > 125 && i < 156)) continue;
            const auto date = today.addDays(i - 420);
            const int length = 1 + ((i / 30 * 13 + 3) % 19) + i % 5;
            const int hour = i % 3 ? 18 + i % 5 : (8 + i % 10);
            for (int j = 0; j < length; ++j) {
                const int kind = j % 9 == 3 ? 3 : j % 11 == 4 ? 47 : j == 5 ? 34 : 1;
                const int mine = (i + j) % (i % 4 + 3) < 2;
                const auto text = kind == 1 ? phrases[(i + j) % phrases.size()] : QString{};
                if (text.contains("公园")) ++wordCount;
                const qint64 at = QDateTime(date, QTime(hour, 0)).toSecsSinceEpoch() + j * (15 + i % 300);
                sql += QStringLiteral("INSERT INTO Msg_0 VALUES('小林',%1,%2,%3,'%4');").arg(at).arg(mine).arg(kind).arg(text);
                ++count;
            }
        }
        sql += QStringLiteral("INSERT INTO Msg_0 VALUES('小林',%1,0,10000,'系统消息'),('小林',0,1,1,'无时间'),"
            "('小林',%1,1,49,'<msg><appmsg><type>33</type><title>公园</title></appmsg></msg>'),"
            "('小林',%1,0,21474836529,'');"
            "CREATE TABLE Msg_1(strTalker TEXT,createTime INTEGER,type INTEGER,content TEXT);"
            "INSERT INTO Msg_1 VALUES('unknown',%1-3600,1,'demo@example.com'),"
            "('unknown',%1-3500,1,'@someone hello'),('unknown',%1-3400,1,'hello');COMMIT;")
            .arg(today.startOfDay().toSecsSinceEpoch());
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);
        messages->setMessageDbPath(path);
        messages->loadMessages();
        QTRY_VERIFY(!messages->busy());
        auto* report = messages->analysis();
        auto* dialog = window->findChild<QObject*>("chatAnalysisDialog");
        QVERIFY(dialog);
        const auto click = [window](const QString& name, Qt::MouseButton which = Qt::LeftButton) {
            QTRY_VERIFY(visibleItem(window->contentItem(), name));
            auto* item = visibleItem(window->contentItem(), name);
            QTest::mouseClick(window, which, Qt::NoModifier, item->mapToScene(item->boundingRect().center()).toPoint());
        };
        window->resize(1220, 780);
        QTest::qWait(90);
        click("chatConversation0", Qt::RightButton);
        click("chatAnalysisAction");
        QTRY_VERIFY(dialog->property("visible").toBool());
        QTRY_VERIFY(!report->busy());
        QVERIFY(report->error().isEmpty());
        const auto stats = report->stats();
        QCOMPARE(stats.value("total").toInt(), count + 2);
        QCOMPARE(stats.value("active").toInt(), 247);
        QCOMPARE(stats.value("hours").toList().size(), 24);
        QCOMPARE(stats.value("matrix").toList().size(), 168);
        QCOMPARE(stats.value("types").toList().size(), 6);
        QCOMPARE(stats.value("streak").toInt(), 7);
        const auto shot = [window](const QString& name) {
            const auto folder = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
            QTest::qWait(180);
            if (!folder.isEmpty()) QVERIFY(window->grabWindow().save(QDir(folder).filePath("personal-" + name + ".png")));
        };
        shot("overview");
        auto* scroll = window->findChild<QQuickItem*>("analysisScroll");
        QVERIFY(scroll);
        // No event-loop turn between starting the job and switching away.
        dialog->setProperty("tab", 3);
        QVERIFY(report->keywordsBusy());
        dialog->setProperty("tab", 0);
        QVERIFY(scroll->isVisible());
        report->showMoment(stats.value("events").toList().first().toMap().value("position").toInt());
        QVERIFY(report->keywordsBusy() && report->detailsBusy());
        QTRY_VERIFY(!report->busy());
        QVERIFY(report->indexed() && !report->details().isEmpty());
        report->clearDetails();
        for (int tab = 1; tab <= 4; ++tab) {
            click(QStringLiteral("analysisTab%1").arg(tab));
            QTRY_COMPARE(dialog->property("tab").toInt(), tab);
            QTRY_VERIFY(!report->busy());
            shot(QString::number(tab));
            if (tab == 3) {
                QVERIFY(report->indexed());
                QVERIFY(!report->emoji().isEmpty());
                QVERIFY(!report->words().isEmpty());
                QVERIFY(!report->phrases().isEmpty());
                QCOMPARE(report->people().value(0).toMap().value("label").toString(), "小李");
                QCOMPARE(report->places().value(0).toMap().value("label").toString(), "杭州");
                for (int mode : {1, 2, 3, 4, 0}) {
                    click(QStringLiteral("analysisChoice%1").arg(mode));
                    QTest::qWait(30);
                    if (mode == 4) {
                        click("keyword0");
                        QTRY_VERIFY(!report->busy() && !report->details().isEmpty());
                        QVERIFY(report->details().first().toMap().value("text").toString().contains("杭州"));
                        QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
                    }
                }
                report->showKeyword("word:公园");
                QTRY_VERIFY(!report->busy());
                QCOMPARE(report->matches(), wordCount);
                QCOMPARE(report->details().size(), 50);
                report->moreDetails();
                QTRY_VERIFY(!report->busy());
                QCOMPARE(report->details().size(), 100);
                for (const auto& value : report->details()) QVERIFY(value.toMap().value("text").toString().contains("公园"));
                report->clearDetails();
                click("keyword0");
                QTRY_VERIFY(!report->busy() && !report->details().isEmpty());
                shot("matches");
                auto* list = window->findChild<QQuickItem*>("analysisDetails");
                QVERIFY(list && list->isVisible());
                QTRY_COMPARE(list->property("count").toInt(), 50);
                QVERIFY(QMetaObject::invokeMethod(list, "positionViewAtEnd"));
                QTRY_VERIFY(list->property("contentY").toReal() > 100);
                const auto offset = list->property("contentY").toReal();
                QSignalSpy inserts(report->detailModel(), &QAbstractItemModel::rowsInserted);
                QSignalSpy resets(report->detailModel(), &QAbstractItemModel::modelReset);
                click("analysisMore");
                QTRY_COMPARE(list->property("count").toInt(), 100);
                QVERIFY(QMetaObject::invokeMethod(list, "forceLayout"));
                QCOMPARE(inserts.size(), 1);
                QCOMPARE(resets.size(), 0);
                QVERIFY(qAbs(list->property("contentY").toReal() - offset) < 2);

                // Only the test fixture is moved. The report must survive a failed page and retry.
                const auto offline = path + ".offline";
                QVERIFY(QFile::rename(path, offline));
                report->moreDetails();
                QTRY_VERIFY(!report->busy());
                QVERIFY(!report->detailError().isEmpty() && report->error().isEmpty());
                QCOMPARE(list->property("count").toInt(), 100);
                QVERIFY(QFile::rename(offline, path));
                report->moreDetails();
                QTRY_COMPARE(list->property("count").toInt(), 150);
                QVERIFY(report->detailError().isEmpty());
                QVERIFY(QFile::rename(path, offline));
                report->moreDetails();
                QTRY_VERIFY(!report->detailError().isEmpty());
                QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
                QVERIFY(report->detailError().isEmpty() && report->error().isEmpty());
                QVERIFY(scroll->isVisible());
                QCOMPARE(report->stats().value("total"), stats.value("total"));
                QVERIFY(QFile::rename(offline, path));
            }
        }
        click("milestone0");
        QTRY_VERIFY(!report->busy() && report->matches());
        QCOMPARE(report->details().first().toMap().value("focus").toBool(), true);
        shot("moment");
        QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
        window->resize(980, 620);
        click("analysisTab1");
        click("analysisChoice1");
        QCOMPARE(dialog->property("period").toInt(), 1);
        shot("compact");
        QVERIFY(scroll && scroll->property("contentHeight").toReal() <= scroll->height() + 1);
        click("analysisTab3");
        report->setRange(-12);
        report->setRange(-3);
        QTRY_VERIFY(!report->busy());
        QVERIFY(report->stats().value("total").toInt() < count);
        QTRY_VERIFY(report->indexed() && !report->words().isEmpty());
        report->setRange(1990);
        QTRY_VERIFY(!report->busy());
        QCOMPARE(report->stats().value("total").toInt(), 0);
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(report->stats().isEmpty());
        QVERIFY(messages->openAnalysis("unknown"));
        QVERIFY(QMetaObject::invokeMethod(dialog, "open"));
        QTRY_VERIFY(!report->busy());
        const auto unknown = report->stats();
        QCOMPARE(unknown.value("unknown").toInt(), 3);
        QCOMPARE(unknown.value("total").toInt(), 3);
        QCOMPARE(unknown.value("peer").toInt(), 0);
        QCOMPARE(unknown.value("startPeer").toInt(), 0);
        QCOMPARE(unknown.value("startUnknown").toInt(), 1);
        QCOMPARE(unknown.value("types").toList().first().toMap().value("unknown").toInt(), 3);
        shot("unknown");
        click("analysisTab2");
        QTRY_VERIFY(!scroll->isVisible());
        click("analysisTab3");
        QTRY_VERIFY(report->indexed());
        QCOMPARE(report->people().size(), 1);
        QCOMPARE(report->people().first().toMap().value("label").toString(), "someone");
        QCOMPARE(report->words().first().toMap().value("unknown").toInt(), 2);
        report->showKeyword("word:hello");
        QTRY_COMPARE(report->details().size(), 2);
        QCOMPARE(report->details().first().toMap().value("sender").toString(), "发送方未知");
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(report->stats().isEmpty());
        QVERIFY(messages->openAnalysis("小林"));
        messages->clear();
        QTest::qWait(80);
        QVERIFY(report->stats().isEmpty() && !report->busy() && report->words().isEmpty());
        window->resize(980, 620);
    }

private slots:
    void interactionBoundaries()
    {
        const QDate today(2026, 5, 20);
        const auto at = today.addDays(-1).startOfDay().addSecs(3600).toMSecsSinceEpoch();
        const ksana::ui::ActivityLog log{{at, 0, 0, false}, {at+30000, 1, 0, false}, {at+90000, 2, 0, true},
            {at+90000+21600000, 3, 0, false}, {at+90000+43200001, 4, 0, true}, {at+86400000, 5, 0, true}};
        const auto stats = ksana::ui::summarizeActivity(log, 0, today);
        QCOMPARE(stats.value("total").toInt(), 6);
        QCOMPARE(stats.value("startMe").toInt(), 2);
        QCOMPARE(stats.value("startPeer").toInt(), 1);
        QCOMPARE(stats.value("medianMe").toDouble(), 60.0);
        QCOMPARE(stats.value("medianPeer").toDouble(), 21600.0);
        QCOMPARE(stats.value("bins").toList().at(1).toMap().value("me").toInt(), 1);
        QCOMPARE(stats.value("streak").toInt(), 2);
    }

    void millisecondAndUnknownBoundaries()
    {
        const QDate today(2026, 5, 20);
        const auto t = today.startOfDay().addSecs(3600).toMSecsSinceEpoch();
        const ksana::ui::ActivityLog log{{t+100, 0, 0, true}, {t+21600900, 1, 0, false},
            {t+21660100, 2, 0, true}, {t+21661000, 3, 0, std::nullopt}, {t+21662000, 4, 0, false}};
        const auto stats = ksana::ui::summarizeActivity(log, 0, today);
        QCOMPARE(stats.value("total").toInt(), 5);
        QCOMPARE(stats.value("unknown").toInt(), 1);
        QCOMPARE(stats.value("me").toInt(), 2);
        QCOMPARE(stats.value("peer").toInt(), 2);
        QCOMPARE(stats.value("startMe").toInt(), 1);
        QCOMPARE(stats.value("startPeer").toInt(), 1);
        QCOMPARE(stats.value("replyPeer").toInt(), 0);
        QCOMPARE(stats.value("replyMe").toInt(), 1);
        QCOMPARE(stats.value("medianMe").toDouble(), 59.2);
        QCOMPARE(stats.value("bins").toList().first().toMap().value("me").toInt(), 1);
    }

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
        checkStickers(messages, window, source + '/' + first, temp.filePath("stickers.sqlite"));
        checkReplies(messages, window, temp.filePath("replies.sqlite"));
        checkAnalysis(messages, window, temp.filePath("analysis.sqlite"));
        if (QTest::currentTestFailed()) return;
        checkHistory(messages, window, temp.path());
        if (QTest::currentTestFailed()) return;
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
