#pragma once

#include "service/ChatTerms.h"
#include <QSet>

namespace ksana::ui {
// Names are evidence for a spelling, not a mapping to an individual account.
class ChatPeople {
public:
    ChatPeople(const core::chat_history& archive, const QString& conversation, const std::atomic_bool& canceled);
    void add(QStringView clause, const QStringList& tokens, int position, std::optional<bool> mine);
    void mentions(const QString& text, int position, std::optional<bool> mine);
    bool mentioned(qsizetype start) const { return mentions_.contains(start); }
    // Corpus-level demotion: drops everyday words (unless explicitly @mentioned)
    // and nickname-only dictionary words whose ordinary-word use outweighs their
    // direct mentions. Must be called with the populated word ranking before
    // ranking people candidates.
    void finish(const KeywordIndex& index);
    Counts counts;
private:
    QSet<qsizetype> mentions_;
    QSet<QString> explicitlyMentioned_;
    QHash<QString, int> weakMentions_;
    QHash<QString, int> strongMentions_;
    QSet<QString> confirmedNames_; // owner-set remark, stronger evidence than a nickname
    QHash<QChar, QVector<QString>> aliases_;
    QHash<QString, bool> personTags_;
};
} // namespace ksana::ui
