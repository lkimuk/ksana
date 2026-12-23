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
    Counts counts;
private:
    QSet<qsizetype> mentions_;
    QHash<QChar, QStringList> aliases_;
    QHash<QString, bool> personTags_;
};
} // namespace ksana::ui
