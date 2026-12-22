#pragma once

#include "service/ChatStatistics.h"
#include <QHash>

namespace ksana::ui {

struct KeywordIndex {
    QVariantList words;
    QVariantList emoji;
    QVariantList phrases;
    QVariantList people;
    QVariantList places;
    QHash<QString, QVector<int>> positions;
};

KeywordIndex indexKeywords(const core::chat_history& archive, const QString& conversation,
    int range, QDate today, const std::atomic_bool& canceled);

} // namespace ksana::ui
