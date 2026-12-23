#pragma once

#include "service/ChatStatistics.h"
#include "model/ChatConversationListModel.h"
#include <QHash>

namespace ksana::ui {

struct GroupDirectory {
    struct Member {
        QString id, label, province, city;
        bool listed = false;
    };
    QString self;
    QVector<Member> members;
    QHash<QString, int> byId, byName;
    void load(const core::chat_history& archive, const QString& room);
    void finish();
    int identify(const core::chat_history& archive, const core::chat_message& message);
    QString senderId(const core::chat_message& message) const;
    void add(const core::chat_contact_profile& contact, const QString& roomName, bool listed);
};

struct GroupLinks {
    QVariantList edges, stickers;
    QHash<QString, QVector<int>> positions;
};

QVariantMap groupStats(const ActivityLog& rows, const GroupDirectory& directory, int range,
    QDate today, const std::atomic_bool& canceled);
GroupLinks groupLinks(const core::chat_history& archive, const QString& room, const GroupDirectory& directory,
    const QString& root, const QString& stickerDb, int range, QDate today, const std::atomic_bool& canceled);
QVariantMap globalStats(const core::chat_history& archive, const QVector<ChatConversationListEntry>& conversations,
    int range, QDate today, const std::atomic_bool& canceled);

} // namespace ksana::ui
