#include "controller/DatabaseController.h"
#include "controller/DecryptionController.h"
#include "controller/MessageController.h"
#include "controller/MomentController.h"
#include "core/AppInitializer.h"
#include "service/ChatTokenizer.h"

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
        QVERIFY(messages->openAnalysis("team@chatroom"));
        QTRY_VERIFY(!messages->analysis()->busy());
        QCOMPARE(messages->analysis()->stats().value("speakers").toInt(), 3);
        QCOMPARE(messages->analysis()->stats().value("me").toInt(), 1);
        messages->analysis()->clear();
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

    static QStringList collectTexts(QQuickItem* item)
    {
        QStringList texts;
        if (!item) {
            return texts;
        }
        const auto text = item->property("text").toString();
        if (!text.isEmpty()) {
            texts << text;
        }
        for (auto* child : item->childItems()) {
            texts += collectTexts(child);
        }
        return texts;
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
        QVERIFY(messages->openGlobalAnalysis());
        QTRY_VERIFY(!messages->globalAnalysis()->busy());
        QCOMPARE(messages->globalAnalysis()->stats().value("total").toInt(), 236);
        QCOMPARE(messages->globalAnalysis()->stats().value("contacts").toList().first().toMap().value("total").toInt(), 235);
        messages->globalAnalysis()->clear();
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
        const QStringList phrases{"周末一起去公园散步[微笑]", "下班去喝咖啡", "公园的樱花开了", "记得带相机", "晚安🤦", "咖啡 咖啡", "公园见！", "小李去杭州了",
            "下班后去吃海底捞", "周五去看演唱会", "明天去看电影吧", "周末去咖啡馆", "路上注意安全", "哈哈哈哈哈哈", "打羽毛球吗", "人民广场地铁站见"};
        const QStringList expressions{"我爱你", "我也爱你", "我很爱你", "爱你呀", "爱你", "想你了", "宝贝", "好开心", "抱抱", "我爱你"};
        for (int i = 0; i < 420; ++i) {
            if ((i % 11) < 4 || (i > 125 && i < 156)) continue;
            const auto date = today.addDays(i - 420);
            const int length = 1 + ((i / 30 * 13 + 3) % 19) + i % 5;
            const int hour = i % 3 ? 18 + i % 5 : (8 + i % 10);
            for (int j = 0; j < length; ++j) {
                const int kind = j % 9 == 3 ? 3 : j % 11 == 4 ? 47 : j == 5 ? 34 : 1;
                const int mine = (i + j) % (i % 4 + 3) < 2;
                auto text = kind == 1 ? phrases[(i + j) % phrases.size()] : QString{};
                if (kind == 1 && j == 0) text += "，" + expressions[i % expressions.size()];
                if (kind == 1 && j == 1 && i % 7 == 0) text += "，明天带上水杯、雨伞、背包、手套和帽子";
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
                auto* search = visibleItem(window->contentItem(), "wordSearch");
                QVERIFY(search);
                QVERIFY(report->wordPage({}, 0).value("pages").toInt() >= 2);
                click("wordNext");
                QTRY_VERIFY(visibleItem(window->contentItem(), "keyword0"));
                QTRY_COMPARE(visibleItem(window->contentItem(), "keyword0")->property("text").toString(),
                    report->wordPage({}, 1).value("rows").toList().first().toMap().value("label").toString());
                search->setProperty("text", "我爱你");
                QTRY_VERIFY(visibleItem(window->contentItem(), "keyword0"));
                shot("exact");
                click("keyword0");
                QTRY_VERIFY(!report->busy() && !report->details().isEmpty());
                const int exactCount = report->matches();
                QCOMPARE(exactCount, 49);
                QVERIFY(report->details().first().toMap().value("text").toString().contains("我爱你"));
                QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
                click("wordMatch1");
                search->setProperty("text", "爱你");
                QTRY_COMPARE(report->literalResult().value("total").toInt(), 150);
                QCOMPARE(report->literalResult().value("me").toInt(), 87);
                QCOMPARE(report->literalResult().value("peer").toInt(), 63);
                shot("contains");
                click("keyword0");
                QTRY_VERIFY(!report->busy() && report->matches() > exactCount);
                QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
                search->setProperty("text", "");
                click("wordMatch0");
                click("analysisChoice7");
                shot("expressions");
                click("keyword0");
                QTRY_VERIFY(visibleItem(window->contentItem(), "expressionMessages"));
                shot("variants");
                click("keyword0");
                QTRY_VERIFY(!report->busy() && !report->details().isEmpty());
                const auto variantMessages = report->matches();
                QCOMPARE(variantMessages, exactCount);
                QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
                click("expressionMessages");
                QTRY_VERIFY(!report->busy() && report->matches() > variantMessages);
                QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
                click("expressionBack");
                for (int mode : {1, 2, 3, 4, 5, 6, 0}) {
                    click(QStringLiteral("analysisChoice%1").arg(mode));
                    QTest::qWait(30);
                    if (mode == 1 || mode == 2) {
                        const auto rows = mode == 1 ? report->topics() : report->collocations();
                        QVERIFY(!rows.isEmpty());
                        shot(mode == 1 ? "topics" : "collocations");
                        click("keyword0");
                        QTRY_VERIFY(!report->busy() && !report->details().isEmpty());
                        const auto label = rows.first().toMap().value("label").toString();
                        QVERIFY(report->details().first().toMap().value("text").toString().contains(label));
                        QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
                    }
                    if (mode == 6) {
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
        const auto previousTopics = report->topics();
        click("analysisChoice1");
        shot("compact-topics");
        auto* lastOption = visibleItem(window->contentItem(), "analysisChoice7");
        QVERIFY(lastOption && lastOption->mapToItem(scroll, QPointF(lastOption->width(), 0)).x() <= scroll->width());
        report->searchText("咖啡");
        report->searchText("公园");
        QTRY_COMPARE(report->literalResult().value("label").toString(), "公园");
        report->searchText("咖啡");
        report->setRange(1990);
        QTRY_VERIFY(!report->busy());
        QVERIFY(report->literalResult().isEmpty());
        QCOMPARE(report->stats().value("total").toInt(), 0);
        QVERIFY(report->topics().isEmpty() && report->collocations().isEmpty());
        // A completed range is cached in memory, even if the source is temporarily unavailable.
        const auto moved = path + ".cached";
        QVERIFY(QFile::rename(path, moved));
        report->setRange(-3);
        QTRY_VERIFY(!report->busy());
        QVERIFY(QFile::rename(moved, path));
        QVERIFY(report->indexed() && report->keywordError().isEmpty());
        QCOMPARE(report->topics(), previousTopics);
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

    void checkInsights(MessageController* messages, QQuickWindow* window, const QString& path)
    {
        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        const auto today = QDate::currentDate();
        const int year = today.year();
        const qint64 now = today.startOfDay().toSecsSinceEpoch();
        QString sql = QStringLiteral(
            "BEGIN;CREATE TABLE contact(id INTEGER,username TEXT,nick_name TEXT,remark TEXT,province TEXT,city TEXT);"
            "CREATE TABLE chat_room(id INTEGER,username TEXT,owner TEXT,ext_buffer BLOB);"
            "CREATE TABLE chatroom_member(room_id INTEGER,member_id INTEGER);"
            "INSERT INTO contact VALUES(1,'hike@chatroom','周末徒步队','','',''),(2,'me','小周','','上海市','上海'),"
            "(3,'a','小林','','浙江省','杭州'),(4,'b','阿宁','','广东','深圳'),(5,'c','小乔','','北京','北京'),"
            "(6,'d','小乔','','四川','成都'),(7,'e','晓雨','','浙江','宁波'),(8,'f','小满','','',''),"
            "(9,'g','阿泽','','湖北','武汉'),(10,'h','佳佳','','江苏','苏州');"
            "INSERT INTO chat_room VALUES(1,'hike@chatroom','me',NULL);"
            "INSERT INTO chatroom_member VALUES(1,2),(1,3),(1,4),(1,5),(1,6),(1,7),(1,8),(1,9);"
            "CREATE TABLE Msg_0(strTalker TEXT,strSender TEXT,createTime INTEGER,type INTEGER,content TEXT,isSend INTEGER);"
            "INSERT INTO Msg_0 VALUES('hike@chatroom','me',%1+20,1,'@小林 @小林 周末出发',1),"
            "('hike@chatroom','a',%1+30,49,'<msg><appmsg><type>57</type><title>@阿宁 周末见</title><refermsg>"
            "<fromusr>hike@chatroom</fromusr><chatusr>b</chatusr><displayname>阿宁</displayname></refermsg></appmsg></msg>',0),"
            "('hike@chatroom','a',%1+40,1,'@阿宁 周末见',NULL),('hike@chatroom','b',%1+50,1,'@小乔 同名不计 @阿宁',0),"
            "('hike@chatroom','b',%1+60,1,'@小周 好',0),('hike@chatroom','',%1+70,1,'@阿宁 未知',NULL),"
            "('hike@chatroom','e',%1+80,47,'<emoji md5=\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\" caption=\"出发\"/>',0),"
            "('hike@chatroom','a',%1+90,47,'<emoji md5=\"AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\"/>',0),"
            "('hike@chatroom','h',%1+110,1,'@晓雨 好',0),('hike@chatroom','me',%1+120,10000,'系统',1),"
            "('hike@chatroom','me',0,1,'无时间',1),('gh_notice','',%1+15,1,'通知',0),"
            "('filehelper','',%1+18,1,'附件',1),('me','',%1+19,1,'备忘',1),('a','',%1+21,10002,'系统',0),"
            "('a','',%1+86400,1,'明天',0),('a','',0,1,'无时间',0);").arg(now);
        const QStringList names{"a", "b", "c", "d", "e", "f", "g", "h"};
        for (int i = 0; i < 60; ++i) {
            const auto at = today.addDays(-i - 1).startOfDay().addSecs((i * 7 % 22 + 1) * 3600).toSecsSinceEpoch();
            for (int j = 0; j <= i % 5; ++j) {
                sql += QStringLiteral("INSERT INTO Msg_0 VALUES('hike@chatroom','%1',%2,1,'周末爬山',0);")
                    .arg(QStringList{"a", "b", "c", "e", "g"}[j]).arg(at + j);
            }
        }
        int direct = 0;
        for (int y = 0; y < 4; ++y) {
            const auto date = QDate(year - 3 + y, 1, 1);
            for (int i = 0; i < names.size(); ++i) {
                if ((y == 0 && i == 7) || (y == 3 && i == 6)) continue;
                const int count = (i * 7 + 5 * y) % 9 + 1;
                for (int j = 0; j < count; ++j) {
                    const auto at = date.startOfDay().addSecs((i + 9) * 3600 + j).toSecsSinceEpoch();
                    sql += QStringLiteral("INSERT INTO Msg_0 VALUES('%1','',%2,1,'你好',0);").arg(names[i]).arg(at);
                    ++direct;
                }
            }
        }
        sql += "COMMIT;";
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);
        messages->setMessageDbPath(path);
        messages->setContactsDbPath(path);
        messages->setSelfUsername("me");
        messages->loadMessages();
        QTRY_VERIFY(!messages->busy());
        QCOMPARE(messages->conversationCount(), 12);
        const auto click = [window](const QString& name, Qt::MouseButton button = Qt::LeftButton) {
            QTRY_VERIFY2(visibleItem(window->contentItem(), name), qPrintable(name));
            auto* item = visibleItem(window->contentItem(), name);
            QTest::mouseClick(window, button, Qt::NoModifier, item->mapToScene(item->boundingRect().center()).toPoint());
        };
        const auto shot = [window](QString name) {
            const auto folder = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
            QTest::qWait(120);
            if (!folder.isEmpty()) QVERIFY(window->grabWindow().save(QDir(folder).filePath(name + ".png")));
        };
        window->resize(1220, 780);
        auto* dialog = window->findChild<QObject*>("chatAnalysisDialog");
        auto* global = window->findChild<QObject*>("globalAnalysisDialog");
        QVERIFY(dialog && global);
        auto* group = messages->analysis();
        auto* account = messages->globalAnalysis();
        messages->filterConversations("徒步");
        QTRY_COMPARE(messages->filteredConversations()->rowCount(), 1);
        QTest::qWait(100);
        click("chatConversation0", Qt::RightButton);
        click("chatAnalysisAction");
        QTRY_VERIFY(dialog->property("visible").toBool() && !group->busy());
        QVERIFY(group->group());
        const auto stats = group->stats();
        QCOMPARE(stats.value("total").toInt(), 189);
        QCOMPARE(stats.value("unidentified").toInt(), 1);
        QCOMPARE(stats.value("unknown").toInt(), 1);
        QCOMPARE(stats.value("listed").toInt(), 8);
        QCOMPARE(stats.value("participating").toInt(), 6);
        QCOMPARE(stats.value("speakers").toInt(), 7);
        QCOMPARE(stats.value("peakSpeakers").toInt(), 5);
        QCOMPARE(stats.value("dailySpeakers").toList().size(), 61);
        QCOMPARE(stats.value("members").toList().first().toMap().value("total").toInt(), 63);
        QCOMPARE(stats.value("provinces").toMap().value("浙江").toInt(), 2);
        QCOMPARE(stats.value("noRegion").toInt(), 1);
        shot("group-overview");
        click("analysisTab1");
        shot("group-trends");
        click("analysisTab2");
        shot("group-members");
        click("insightRow0");
        QTRY_COMPARE(group->details().size(), 50);
        QCOMPARE(group->matches(), 63);
        QCOMPARE(group->details().first().toMap().value("sender").toString(), "小林");
        QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
        click("analysisChoice1");
        shot("group-hours");
        click("analysisTab3");
        QTRY_VERIFY(group->indexed() && !group->words().isEmpty());
        QVERIFY(!group->topics().isEmpty());
        group->searchText("周末爬山");
        QTRY_COMPARE(group->literalResult().value("peer").toInt(), 180);
        QCOMPARE(group->people().first().toMap().value("label").toString(), "阿宁");
        QCOMPARE(group->people().first().toMap().value("total").toInt(), 4);
        click("analysisChoice1");
        shot("group-topics");
        click("keyword0");
        QTRY_VERIFY(!group->busy() && !group->details().isEmpty());
        const auto topTopic = group->topics().first().toMap().value("label").toString();
        QVERIFY(group->details().first().toMap().value("text").toString().contains(topTopic));
        QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
        click("analysisTab5");
        QTRY_VERIFY(!group->busy());
        QCOMPARE(group->edges().size(), 4);
        const auto top = group->edges().first().toMap();
        QCOMPARE(top.value("source").toString(), "小林");
        QCOMPARE(top.value("target").toString(), "阿宁");
        QCOMPARE(top.value("quotes").toInt(), 1);
        QCOMPARE(top.value("mentions").toInt(), 1);
        QCOMPARE(group->stickers().size(), 1);
        QCOMPARE(group->stickers().first().toMap().value("total").toInt(), 2);
        QVERIFY(group->stickers().first().toMap().value("image").toUrl().isLocalFile());
        shot("group-links");
        click("interactionRow0");
        QTRY_COMPARE(group->details().size(), 2);
        QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
        click("analysisChoice1");
        shot("group-stickers");
        click("stickerRow0");
        QTRY_COMPARE(group->details().size(), 2);
        QVERIFY(QMetaObject::invokeMethod(dialog, "back"));
        click("analysisTab6");
        shot("group-regions");
        group->setRange(year - 3);
        QTRY_VERIFY(!group->busy());
        QCOMPARE(group->stats().value("total").toInt(), 0);
        QVERIFY(group->edges().isEmpty() && group->stickers().isEmpty());
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(group->stats().isEmpty());
        click("globalAnalysisAction");
        QTRY_VERIFY(global->property("visible").toBool() && !account->busy());
        const auto result = account->stats();
        QCOMPARE(result.value("total").toInt(), direct + 189 + 3);
        QCOMPARE(result.value("direct").toInt(), direct);
        QCOMPARE(result.value("other").toInt(), 3);
        QCOMPARE(result.value("rooms").toInt(), 189);
        QCOMPARE(result.value("contactCount").toInt(), 8);
        QCOMPARE(result.value("groupCount").toInt(), 1);
        QCOMPARE(result.value("yearly").toList().size(), 4);
        QCOMPARE(result.value("monthly").toList().first().toMap().value("total").toInt(), 7);
        QCOMPARE(result.value("newContacts").toList().at(12).toMap().value("total").toInt(), 1);
        QCOMPARE(result.value("flows").toList().size(), 3);
        QCOMPARE(result.value("dormant").toList().first().toMap().value("id").toString(), "g");
        shot("global-overview");
        click("globalTab1");
        shot("global-trends");
        click("globalTab2");
        shot("global-ranks");
        click("analysisChoice1");
        click("insightRow0");
        QTRY_VERIFY(dialog->property("visible").toBool() && group->group() && !group->busy());
        QCOMPARE(group->stats().value("total").toInt(), 189);
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        QVERIFY(global->property("visible").toBool());
        click("globalTab3");
        shot("global-years");
        const auto firstYear = result.value("rankings").toList().first().toMap().value("top").toList();
        QCOMPARE(firstYear.first().toMap().value("id").toString(), "f");
        QVERIFY(firstYear[3].toMap().value("label") != firstYear[4].toMap().value("label"));
        int transitionCount = 0;
        for (const auto& flow : result.value("flows").toList().last().toMap().value("links").toList()) {
            transitionCount += flow.toMap().value("total").toInt();
        }
        QCOMPARE(transitionCount, 8);
        click("annualContact0_0");
        QTRY_VERIFY(dialog->property("visible").toBool() && !group->busy());
        QCOMPARE(group->range(), year - 3);
        QVERIFY(!group->group());
        QVERIFY(QMetaObject::invokeMethod(dialog, "close"));
        QTRY_VERIFY(!dialog->property("visible").toBool());
        click("globalTab4");
        window->resize(980, 620);
        shot("global-regions");
        auto* map = visibleItem(window->contentItem(), "regionTiles");
        QVERIFY(map && map->property("unit").toInt() >= 42);
        auto* scroll = window->findChild<QQuickItem*>("globalScroll");
        QVERIFY(scroll && scroll->property("contentHeight").toReal() <= scroll->height() + 1);
        click("globalTab3");
        account->setRange(-3);
        account->setRange(year - 2);
        QTRY_VERIFY(!account->busy());
        QCOMPARE(account->stats().value("contactCount").toInt(), 8);
        QCOMPARE(account->stats().value("newContacts").toList().first().toMap().value("total").toInt(), 1);
        QCOMPARE(account->stats().value("flows").toList().size(), 0);
        account->setRange(0);
        messages->clear();
        messages->filterConversations({});
        messages->setContactsDbPath({});
        QTRY_VERIFY(!global->property("visible").toBool());
        QVERIFY(!account->busy() && account->stats().isEmpty());
        QVERIFY(!messages->openGlobalAnalysis());
    }

private slots:
    void stopDuringStartup()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        DecryptionController controller;
        controller.setKeyCachePath(temp.filePath("empty.cache"));
        controller.setAccountSubdirectory("test");
        controller.setOutputDir(temp.filePath("out"));
        controller.setSnapshotDir(temp.filePath("copy"));
        controller.setNoScan(true);
        controller.setUseKeyCache(false);
        QSignalSpy finished(&controller, &DecryptionController::taskFinished);
        bool regressed = false;
        connect(&controller, &DecryptionController::keyStatusChanged, &controller, [&]() {
            if (controller.cancelling() && controller.keyStatus() != "Cancelling") regressed = true;
        });
        connect(&controller, &DecryptionController::taskStarted, &controller, [&]() {
            controller.cancelDecryption();
            controller.cancelDecryption();
        });
        for (int run = 0; run < 2; ++run) {
            controller.decryptDatabases({temp.filePath("src/missing.db")});
            QVERIFY(controller.cancelling());
            QCOMPARE(controller.keyStatus(), "Cancelling");
            QTRY_COMPARE(finished.size(), run + 1);
            QCOMPARE(finished.last().at(1).toString(), "cancelled");
            QVERIFY(!controller.busy() && !controller.cancelling());
            QVERIFY(!regressed);
        }
    }

    void artifactFailures()
    {
        ArtifactListModel model;
        auto* failures = model.failures();
        QSignalSpy changes(&model, &ArtifactListModel::failureCountChanged);
        model.setEntries({{"sqlite", "available.sqlite", {}, {}}, {"snapshot", "copy.db", {}, {}},
                          {"failed", "sample.db", "private diagnostic", {}}, {"not-failed", {}, {}, {}}});
        QCOMPARE(model.rowCount(), 4);
        QCOMPARE(model.failureCount(), 1);
        QCOMPARE(failures->index(0, 0).data(ArtifactListModel::PathRole).toString(), "sample.db");
        model.addEntry({"failed", "second.db", {}, {}});
        QCOMPARE(model.failureCount(), 2);
        QCOMPARE(model.rowCount(), 5);
        model.clear();
        QCOMPARE(failures->rowCount(), 0);
        QVERIFY(changes.size() >= 3);
    }

    void keywordSemantics()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const auto path = temp.filePath("synthetic.sqlite");
        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        const auto today = QDate::currentDate();
        const auto t = today.addDays(-1).startOfDay().toSecsSinceEpoch();
        const auto sql = QStringLiteral(
            "CREATE TABLE Msg_0(strTalker TEXT,createTime INTEGER,isSend INTEGER,type INTEGER,content TEXT);"
            "INSERT INTO Msg_0 VALUES('demo',%1,1,1,'哈哈哈哈哈哈哈哈'),('demo',%1+1,0,1,'哈哈！哈哈'),"
            "('demo',%1+2,NULL,1,'收到收到收到'),('demo',%1+3,1,1,'好的好的好的'),"
            "('demo',%1+4,0,1,'下班后一起去吃海底捞火锅'),('demo',%1+5,1,1,'明天去北京大学图书馆'),"
            "('demo',%1+6,0,1,'我在人民广场地铁站等你'),('demo',%1+7,1,1,'周五晚上去看演唱会'),"
            "('demo',%1+8,1,1,'今晚去看电影吧'),('demo',%1+9,0,1,'下班后看电影'),"
            "('demo',%1+10,0,1,'买了桂花米糕'),('demo',%1+11,1,1,'桂花米糕很好吃'),"
            "('demo',%1+12,NULL,1,'还有桂花米糕吗'),('demo',%1+13,1,1,'喜欢桂花米糕！'),"
            "('demo',%1+14,0,1,'咖啡 咖啡'),('demo',%1+15,0,1,'打游戏打游戏打游戏'),"
            "('demo',%1+16,1,49,'<msg><appmsg><type>57</type><title>看电影</title><refermsg>"
            "<content>隐蔽词</content></refermsg></appmsg></msg>'),('demo',%1+17,0,1,'吃，火锅'),"
            "('demo',%1+18,1,1,'吃 火锅'),('demo',%1+19,1,1,'https://example.invalid/海底捞'),"
            "('demo',%1+20,1,10000,'海底捞'),('demo',%1+21,1,1,'Hello你好HELLO'),"
            "('other',%1+22,1,1,'桂花米糕'),('demo',%1-400*86400,1,1,'海底捞');").arg(t);
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);
        const ksana::core::chat_history archive({path.toStdString()}, {});
        std::atomic_bool canceled{false};
        const auto result = ksana::ui::indexKeywords(archive, "demo", -3, today, canceled);
        const auto row = [](const QVariantList& rows, const QString& term) {
            for (const auto& entry : rows) if (entry.toMap().value("label") == term) return entry.toMap();
            return QVariantMap{};
        };
        for (const auto& term : {"海底捞", "演唱会", "人民广场", "地铁站", "收到", "好的"}) {
            QCOMPARE(row(result.words, term).value("total").toInt(), 1);
        }
        // Both boundaries are reasonable, but never accept a truncated 图书 / 馆.
        QVERIFY(result.positions.contains("word:北京大学图书馆") ||
            (result.positions.contains("word:北京大学") && result.positions.contains("word:图书馆")));
#ifdef KSANA_WITH_CPPJIEBA
        const auto compoundWords = ksana::ui::segmentHan(u"去咖啡馆买电影票", canceled);
        QVERIFY(compoundWords.contains("咖啡馆"));
        QVERIFY(compoundWords.contains("电影票"));
        QVERIFY(ksana::ui::segmentHan(u"小王子", canceled).contains("小王子"));
#endif
        const auto nickname = ksana::ui::segmentHan(u"小李去杭州了", canceled);
        QVERIFY(nickname.contains("小李"));
        QVERIFY(!nickname.contains("李去"));
        QCOMPARE(row(result.words, "哈哈").value("total").toInt(), 3);
        QCOMPARE(result.positions.value("word:哈哈").size(), 2);
        QCOMPARE(row(result.words, "咖啡").value("total").toInt(), 2);
        QCOMPARE(row(result.words, "hello").value("total").toInt(), 2);
        QCOMPARE(result.positions.value("word:咖啡").size(), 1);
        QVERIFY(!result.positions.contains("word:隐蔽词"));
        QVERIFY(!result.positions.contains("topic:哈哈"));
        QVERIFY(!result.positions.contains("collocation:打游戏"));
        QVERIFY(!result.positions.contains("collocation:吃火锅"));
        QCOMPARE(result.positions.value("collocation:看电影").size(), 3);
        const auto learned = row(result.words, "桂花米糕");
        QCOMPARE(learned.value("total").toInt(), 4);
        QCOMPARE(learned.value("unknown").toInt(), 1);
        QCOMPARE(result.positions.value("topic:桂花米糕").size(), 4);
        QCOMPARE(ksana::ui::indexKeywords(archive, "other", 0, today, canceled).positions.count("word:桂花米糕"), 0);
        canceled = true;
        QVERIFY(ksana::ui::indexKeywords(archive, "demo", 0, today, canceled).positions.isEmpty());
    }

    void namesExpressionsAndRanks()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const auto path = temp.filePath("expressions.sqlite");
        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        const auto today = QDate::currentDate();
        const auto sql = QStringLiteral(
            "CREATE TABLE contact(id INTEGER,username TEXT,nick_name TEXT,remark TEXT);"
            "CREATE TABLE chat_room(id INTEGER,username TEXT,owner TEXT,ext_buffer BLOB);"
            "CREATE TABLE chatroom_member(room_id INTEGER,member_id INTEGER);"
            "INSERT INTO contact VALUES(1,'mock1','星河','松果'),(2,'mock2','小雨','小红'),(3,'team@chatroom','小组','');"
            // Everyday words used as nicknames must not turn ordinary chat into names.
            "INSERT INTO contact VALUES(4,'mock4','哈哈','周末'),(5,'mock5','我们','谢谢'),(6,'mock6','里缪','——');"
            // Dictionary words: a self-chosen nickname that is mainly used as an
            // ordinary word is dropped, an owner-set remark keeps its evidence.
            "INSERT INTO contact VALUES(7,'mock7','咖啡',''),(8,'mock8','','奶茶');"
            // A room-specific display name (海鸥) that does not appear in the address book.
            "INSERT INTO chat_room VALUES(3,'team@chatroom','mock1',x'0a0f0a056d6f636b311206e6b5b7e9b8a5');"
            "INSERT INTO chatroom_member VALUES(3,1);"
            "CREATE TABLE Msg_0(strTalker TEXT,createTime INTEGER,isSend INTEGER,type INTEGER,content TEXT);"
            "INSERT INTO Msg_0 VALUES('team@chatroom',%1,0,1,'海鸥，爱你呀'),('other',%1+1,0,1,'海鸥');"
            "INSERT INTO Msg_0 VALUES('demo',%1,1,1,'我爱你我爱你！'),('demo',%1+1,0,1,'我也爱你，爱你呀'),"
            "('demo',%1+2,NULL,1,'我很爱你'),('demo',%1+3,0,1,'爱你'),('demo',%1+4,1,1,'好想你，早点睡，宝贝，好开心，抱抱'),"
            "('demo',%1+5,1,1,'我不爱你，我爱你们'),('demo',%1+6,1,1,'我 爱 你'),"
            "('demo',%1+7,1,1,'https://example.invalid/爱你'),('demo',%1+8,1,10000,'爱你'),"
            "('demo',%1-400*86400,1,1,'爱你'),('demo',%1+9,1,49,'<msg><appmsg><type>57</type><title>早上好</title>"
            "<refermsg><content>爱你</content></refermsg></appmsg></msg>'),"
            "('demo',%1+10,1,1,'小红书上看到的，打开小程序，老毛病又犯了，今天有小雨，小黄车没电了，明天有小雨记得带伞'),"
            "('demo',%1+11,1,1,'今天约了小雨，明天找杨老师，小李去杭州了，找李白'),"
            "('demo',%1+12,0,1,'@小李 @所有人 test@example.com，星河，松果'),('other',%1,0,1,'星河，松果'),"
            "('demo',%1+13,0,1,'哈哈，周末一起，我们明天去，谢谢老师，不知道说啥，好耶'),"
            "('demo',%1+14,0,1,'周末'),('demo',%1+15,0,1,'我们'),('demo',%1+16,0,1,'里缪'),"
            "('demo',%1+17,0,1,'今天喝了咖啡，也喝了奶茶'),('demo',%1+18,0,1,'咖啡'),('demo',%1+19,0,1,'奶茶'),"
            "('demo',%1+20,0,1,'今天约了周末');"
            "WITH RECURSIVE seq(i) AS (VALUES(1) UNION ALL SELECT i+1 FROM seq WHERE i<36) "
            "INSERT INTO Msg_0 SELECT 'demo',%1+100+i,1,1,'sample'||i||' sample'||i||' sample'||i FROM seq;")
            .arg(today.addDays(-1).startOfDay().toSecsSinceEpoch());
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);
        ksana::core::message_export_options options;
        options.contacts_db_path = path.toStdString();
        const ksana::core::chat_history archive({path.toStdString()}, options);
        std::atomic_bool cancel{false};
        const auto result = ksana::ui::indexKeywords(archive, "demo", -3, today, cancel);
        for (const auto& label : {"小红", "小程", "老毛", "小黄", "所有人", "example"})
            QVERIFY2(!result.positions.contains(QString("person:") + label), label);
        // Common-word nicknames (哈哈, 周末, 我们, 谢谢) and punctuation-only
        // aliases must not be reported as people from ordinary vocabulary.
        for (const auto& label : {"哈哈", "嘻嘻", "好耶", "我们", "明天", "谢谢", "不知道", "——"})
            QVERIFY2(!result.positions.contains(QString("person:") + label), label);
        // 咖啡 is only a nickname and is mostly used as a word in the corpus;
        // 奶茶 is an owner remark and survives. An explicit address (约了周末)
        // promotes the everyday word from the standalone message.
        QVERIFY(!result.positions.contains("person:咖啡"));
        QVERIFY(result.positions.contains("person:奶茶"));
        QCOMPARE(result.positions.value("person:周末").size(), 2);
        // A real non-dictionary nickname and a surname title still count.
        QVERIFY2(result.positions.contains("person:里缪"), "里缪");
        for (const auto& label : {"小雨", "杨老师", "星河", "松果"})
            QVERIFY2(result.positions.value(QString("person:") + label).size() == 1, label);
#ifdef KSANA_WITH_CPPJIEBA
        QVERIFY(result.positions.contains("person:李白"));
#endif
        QCOMPARE(result.positions.value("person:小李").size(), 2);
        const auto room = ksana::ui::indexKeywords(archive, "team@chatroom", 0, today, cancel);
        QVERIFY(room.positions.contains("person:海鸥"));
        QVERIFY(room.positions.contains("variant:爱你呀"));
        QVERIFY(!ksana::ui::indexKeywords(archive, "other", 0, today, cancel).positions.contains("person:海鸥"));
        const ksana::core::chat_history emptyDirectory({path.toStdString()}, {});
        QVERIFY(ksana::ui::indexKeywords(emptyDirectory, "other", 0, today, cancel).people.isEmpty());
        QCOMPARE(result.expressions.size(), 6);
        const auto love = result.expressions.first().toMap();
        QCOMPARE(love.value("label").toString(), "爱意");
        QCOMPARE(love.value("total").toInt(), 6);
        QCOMPARE(love.value("me").toInt(), 2);
        QCOMPARE(love.value("peer").toInt(), 3);
        QCOMPARE(love.value("unknown").toInt(), 1);
        QCOMPARE(love.value("variants").toList().size(), 5);
        QCOMPARE(result.positions.value("group:爱意").size(), 4);
        QCOMPARE(result.positions.value("variant:我爱你").size(), 1);
        QCOMPARE(result.words.size(), 30);
        const auto exact = result.wordPage("我爱你", 0).value("rows").toList().value(0).toMap();
        QCOMPARE(exact.value("total").toInt(), 2);
        const int rank = exact.value("rank").toInt();
        QVERIFY(rank > 30);
        QCOMPARE(result.wordPage({}, (rank - 1) / 30).value("rows").toList().at((rank - 1) % 30).toMap(), exact);
        for (const auto& term : {"爱你", "爱你呀", "我也爱你", "我很爱你"})
            QVERIFY2(result.rankByWord.contains(term), term);
        QCOMPARE(result.wordPage(" SAMPLE1 ", 0).value("rows").toList().size(), 1);
        QVERIFY(result.wordPage("不存在", 0).value("rows").toList().isEmpty());
        const auto hits = ksana::ui::searchKeywordText(archive, "demo", -3, today, "爱你", cancel);
        QCOMPARE(hits.row.value("total").toInt(), 8);
        QCOMPARE(hits.positions.size(), 5);
        QCOMPARE(hits.row.value("unknown").toInt(), 1);
        QCOMPARE(ksana::ui::searchKeywordText(archive, "demo", 0, today, "爱你", cancel).positions.size(), 6);
        cancel = true;
        QVERIFY(ksana::ui::searchKeywordText(archive, "demo", 0, today, "爱你", cancel).positions.isEmpty());
    }

    void keywordWorkload()
    {
        if (!qEnvironmentVariableIsSet("KSANA_KEYWORD_BENCHMARK")) return;
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const auto path = temp.filePath("workload.sqlite");
        const auto today = QDate::currentDate();
        const auto base = today.addDays(-1).startOfDay().toSecsSinceEpoch();
        sqlite3* db = nullptr;
        QCOMPARE(sqlite3_open(path.toUtf8().constData(), &db), SQLITE_OK);
        const auto sql = QStringLiteral(
            "CREATE TABLE Msg_0(strTalker TEXT,create_time INTEGER,local_type INTEGER,isSend INTEGER,content TEXT);"
            "WITH RECURSIVE seq(i) AS (VALUES(0) UNION ALL SELECT i+1 FROM seq WHERE i<49999) "
            "INSERT INTO Msg_0 SELECT 'example',%1-i*3600,1,i % 2,"
            "CASE i % 4 WHEN 0 THEN '周末一起去公园散步' WHEN 1 THEN '哈哈哈哈哈哈，去看电影吧' "
            "WHEN 2 THEN '路上注意安全，地铁站等你' ELSE '海底捞火锅，吃完去看电影' END FROM seq;")
            .arg(base);
        const int rc = sqlite3_exec(db, sql.toUtf8().constData(), nullptr, nullptr, nullptr);
        sqlite3_close(db);
        QCOMPARE(rc, SQLITE_OK);
        const ksana::core::chat_history archive({path.toStdString()}, {});
        std::atomic_bool canceled{false};
        for (int range : {0, -3}) {
            QElapsedTimer timer;
            timer.start();
            const auto result = ksana::ui::indexKeywords(archive, "example", range, today, canceled);
            const auto elapsed = timer.elapsed();
            const auto start = today.addDays(1).addMonths(-3).startOfDay().toSecsSinceEpoch();
            const auto rows = range == 0 ? 50000 : (base - start) / 3600 + 1;
            const auto movies = result.positions.value("collocation:看电影").size();
            qInfo() << "keyword benchmark: 50000 source rows, range" << range << "elapsed ms" << elapsed
                    << "movie matches" << movies;
            QVERIFY(!result.topics.isEmpty() && !result.collocations.isEmpty());
            // The fixture runs backwards one hour per row: laugh at i % 4 == 1, movie at odd i.
            QCOMPARE(result.positions.value("word:哈哈").size(), (rows + 2) / 4);
            QCOMPARE(movies, rows / 2);
        }
    }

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
        auto* status = window->findChild<QObject*>("taskStatus");
        QVERIFY(notice && status);
        QVERIFY(!notice->isVisible());
        data->taskStarted(2);
        QTRY_VERIFY(notice->isVisible());
        QCOMPARE(status->property("phase").toString(), "running");
        QCOMPARE(status->property("account").toString(), first);
        QTRY_VERIFY(status->property("elapsed").toDouble() > 0);
        data->taskFinished(0, "unverified");
        QCOMPARE(status->property("phase").toString(), "failed");
        QVERIFY(!status->property("reason").toString().isEmpty());
        QVERIFY(!status->property("stamp").toString().isEmpty());
        const auto elapsed = status->property("elapsed").toDouble();
        window->resize(980, 620);
        QTRY_VERIFY(notice->width() > 0 && notice->height() >= 60);
        const auto screenshots = qEnvironmentVariable("KSANA_UI_TEST_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            QTest::qWait(150);
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("overview-failed.png")));
        }
        window->setProperty("activeView", "decrypt");
        QVERIFY(notice->isVisible());
        QCOMPARE(status->property("elapsed").toDouble(), elapsed);
        data->taskStarted(2);
        QCOMPARE(status->property("finishedAt").toDouble(), 0.0);
        QVERIFY(status->setProperty("stageCode", source + first));
        QCOMPARE(status->property("stage").toString(), "等待进度更新");
        QVERIFY(!status->property("diagnostic").toString().contains(first));
        QVERIFY(status->setProperty("stageCode", "Snapshotting"));
        QCOMPARE(status->property("stage").toString(), "创建快照");
        QVERIFY(status->setProperty("stageCode", "Decrypting databases"));
        QCOMPARE(status->property("stage").toString(), "处理数据库");
        auto* activity = window->findChild<QQuickItem*>("taskActivity");
        QTRY_VERIFY(activity && activity->isVisible() && activity->property("indeterminate").toBool());
        if (!screenshots.isEmpty()) {
            QTest::qWait(150);
            QVERIFY(window->grabWindow().save(QDir(screenshots).filePath("task-running.png")));
        }
        data->artifactModel()->setEntries({{"sqlite", "sample.sqlite", {}, {}}, {"snapshot", "sample.db", {}, {}},
            {"failed", "archive.db", "no candidate validated", "high"}});
        data->taskFinished(1, "finished");
        QCOMPARE(status->property("phase").toString(), "partial");
        QVERIFY(status->property("summary").toString().contains("1 / 2"));
        QVERIFY(status->property("summary").toString().contains("失败 1"));
        QVERIFY(!status->property("diagnostic").toString().contains("archive.db"));
        QVERIFY(!activity->isVisible());
        auto* results = window->findChild<QQuickItem*>("databaseResults");
        QTRY_VERIFY(results && results->property("count").toInt() == 3);
        window->setProperty("activeView", "overview");
        auto* inspect = window->findChild<QQuickItem*>("viewTaskFailures");
        QTRY_VERIFY(inspect && inspect->isVisible());
        QVERIFY(QMetaObject::invokeMethod(inspect, "click"));
        QTRY_COMPARE(window->property("activeView").toString(), "decrypt");
        QTRY_COMPARE(results->property("count").toInt(), 1);
        QTRY_VERIFY(collectTexts(results).contains(QStringLiteral("失败 · 未通过验证")));
        // Every stable failure category maps to a distinct, specific label.
        data->artifactModel()->setEntries({
            {"failed", "busy.db", "output in use", "high"},
            {"failed", "locked.db", "input unreadable", "high"},
            {"failed", "badkey.db", "verification failed", "high"},
            {"failed", "disk.db", "write failed", "high"},
            {"failed", "other.db", "processing failed", "high"},
        });
        QTRY_COMPARE(results->property("count").toInt(), 5);
        QTRY_VERIFY(collectTexts(results).contains(QStringLiteral("失败 · 输出正被其他操作占用")));
        QTRY_VERIFY(collectTexts(results).contains(QStringLiteral("失败 · 源文件无法读取")));
        QTRY_VERIFY(collectTexts(results).contains(QStringLiteral("失败 · 密钥验证未通过")));
        QTRY_VERIFY(collectTexts(results).contains(QStringLiteral("失败 · 写入输出失败")));
        QTRY_VERIFY(collectTexts(results).contains(QStringLiteral("失败 · 文件处理未完成")));
        data->artifactModel()->setEntries({{"sqlite", "sample.sqlite", {}, {}}, {"snapshot", "sample.db", {}, {}},
            {"failed", "archive.db", "no candidate validated", "high"}});
        QTRY_COMPARE(results->property("count").toInt(), 3);
        // A model reset clears resultsCurrent/failuresOnly; re-arm the task
        // notice and reopen the failed-only view before the toggle assertions.
        data->taskStarted(2);
        data->taskFinished(1, "finished");
        QTRY_VERIFY(inspect && inspect->isVisible());
        QVERIFY(QMetaObject::invokeMethod(inspect, "click"));
        QTRY_COMPARE(results->property("count").toInt(), 1);
        auto* toggle = window->findChild<QQuickItem*>("toggleFailedFiles");
        QVERIFY(toggle && QMetaObject::invokeMethod(toggle, "click"));
        QTRY_COMPARE(results->property("count").toInt(), 3);
        QVERIFY(QMetaObject::invokeMethod(toggle, "click"));
        QTRY_COMPARE(results->property("count").toInt(), 1);
        QVERIFY(data->loadExistingArtifacts(sources));
        QTRY_COMPARE(results->property("count").toInt(), 2);
        QVERIFY(!inspect->isVisible());
        QCOMPARE(status->property("failed").toInt(), 1);
        data->taskStarted(2);
        QCOMPARE(status->property("failed").toInt(), 0);
        data->taskProgress(10, 100);
        QCOMPARE(status->property("completedPages").toInt(), 10);
        QCOMPARE(status->property("pageText").toString(), QStringLiteral("10%  ·  10 / 100 页"));
        data->taskProgress(30, 100);
        QCOMPARE(status->property("completedPages").toInt(), 30);
        // A late or regressing update must not move the bar backwards.
        data->taskProgress(20, 100);
        data->taskProgress(0, 0);
        data->taskProgress(40, 200);
        QCOMPARE(status->property("totalPages").toInt(), 100);
        QCOMPARE(status->property("completedPages").toInt(), 30);
        data->taskProgress(100, 100);
        QCOMPARE(status->property("completedPages").toInt(), 100);
        data->taskFinished(2, "finished");
        QCOMPARE(status->property("phase").toString(), "success");
        QVERIFY(status->property("reason").toString().isEmpty());
        QCOMPARE(status->property("completedPages").toInt(), 0);
        QCOMPARE(status->property("totalPages").toInt(), 0);
        data->taskStarted(2);
        QVERIFY(!status->property("hasPageProgress").toBool());
        constexpr quint64 largePages = quint64{1} << 32;
        data->taskProgress(largePages, largePages * 2);
        QCOMPARE(status->property("completedPages").toDouble(), double(largePages));
        QCOMPARE(status->property("pageFraction").toDouble(), 0.5);
        data->taskFinished(0, "interrupted");
        QCOMPARE(status->property("phase").toString(), "interrupted");
        QCOMPARE(status->property("failed").toInt(), 0);
        QVERIFY(!status->property("summary").toString().contains("成功"));
        QVERIFY(!status->property("canInspectFailures").toBool());
        data->taskStarted(20);
        data->taskFinished(0, "cacheMiss");
        QCOMPARE(status->property("phase").toString(), "failed");
        QVERIFY(status->property("summary").toString().contains("0 / 20"));
        QVERIFY(!status->property("reason").toString().isEmpty());
        data->taskStarted(2);
        data->taskFinished(0, "private-error:" + source + first);
        const auto diagnostic = status->property("diagnostic").toString();
        QVERIFY(diagnostic.contains("0 / 2"));
        QVERIFY(!diagnostic.contains(first));
        QVERIFY(!diagnostic.contains(temp.path()));
        QVERIFY(!diagnostic.contains("private-error"));
        // Page progress and cancellation are driven by real controller signals.
        data->taskStarted(2);
        QVERIFY(!status->property("hasPageProgress").toBool());
        data->taskProgress(120, 480);
        QCOMPARE(status->property("totalPages").toInt(), 480);
        QCOMPARE(status->property("completedPages").toInt(), 120);
        QVERIFY(status->property("hasPageProgress").toBool());
        QVERIFY(status->property("resultText").toString().contains("25%"));
        QVERIFY(status->property("resultText").toString().contains("120 / 480"));
        data->taskProgress(480, 480);
        QVERIFY(status->property("finalizing").toBool());
        QVERIFY(!status->property("resultText").toString().contains("100%"));
        QVERIFY(activity->property("indeterminate").toBool());
        data->taskFinished(1, "cancelled");
        data->taskProgress(400, 480);
        QCOMPARE(status->property("phase").toString(), "cancelled");
        QVERIFY(!status->property("hasPageProgress").toBool());
        QCOMPARE(status->property("completedPages").toInt(), 0);
        QVERIFY(status->property("summary").toString().contains("已停止"));
        QVERIFY(!status->property("reason").toString().isEmpty());
        data->taskStarted(1);
        QVERIFY(status->property("cancelNote").toString().isEmpty());
        QVERIFY(status->setProperty("stageCode", "Cancelling"));
        QCOMPARE(status->property("stage").toString(), "正在停止");
        QVERIFY(status->setProperty("stageCode", "Starting"));
        QCOMPARE(status->property("stage").toString(), "准备任务");
        auto* cancelButton = window->findChild<QQuickItem*>("cancelDecryption");
        QTRY_VERIFY(cancelButton);
        window->setProperty("activeView", "decrypt");
        QTRY_VERIFY(cancelButton->isVisible());
        // The controller is idle here, so clicking is a no-op and cancelling stays false.
        QVERIFY(QMetaObject::invokeMethod(cancelButton, "click"));
        QVERIFY(!data->property("cancelling").toBool());
        window->setProperty("activeView", "overview");
        data->taskFinished(0, "cancelled");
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
        checkInsights(messages, window, temp.filePath("insights.sqlite"));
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
        QCOMPARE(status->property("phase").toString(), "idle");
        QVERIFY(status->property("account").toString().isEmpty());
        QVERIFY(!status->property("hasRun").toBool());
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
