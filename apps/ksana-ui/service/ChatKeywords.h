#pragma once

#include "service/ChatStatistics.h"
#include <QHash>

namespace ksana::ui {

struct WordRank {
    QString label;
    int me, peer, unknown;
    int total() const { return me + peer + unknown; }
    QVariantMap row(int rank) const;
};

struct KeywordIndex {
    QVector<WordRank> ranking;
    QVariantList words; // First page only; don't materialize thousands of QML objects.
    QVariantList expressions;
    QHash<QString, int> rankByWord;
    QVariantMap wordPage(QString query, int page) const;
    QVariantList topics;
    QVariantList collocations;
    QVariantList emoji;
    QVariantList phrases;
    QVariantList people;
    QVariantList places;
    QHash<QString, QVector<int>> positions;
};

struct TextMatches {
    QVariantMap row;
    QVector<int> positions;
};

TextMatches searchKeywordText(const core::chat_history& archive, const QString& conversation,
    int range, QDate today, const QString& query, const std::atomic_bool& canceled);

KeywordIndex indexKeywords(const core::chat_history& archive, const QString& conversation,
    int range, QDate today, const std::atomic_bool& canceled);

} // namespace ksana::ui
