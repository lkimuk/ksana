#pragma once

#include <ksana/core/message_exporter.h>
#include <QDate>
#include <QVariantMap>
#include <atomic>
#include <optional>

namespace ksana::ui {

struct Activity {
    qint64 timeMs;
    int position;
    int category;
    std::optional<bool> outgoing;
};

using ActivityLog = QVector<Activity>;
ActivityLog readActivity(const core::chat_history& archive, const QString& conversation,
    const std::atomic_bool& canceled);

// 0 = all dates, -3/-12 = trailing calendar months, positive = a calendar year.
QPair<QDate, QDate> analysisRange(int range, QDate today);
QVariantMap summarizeActivity(const ActivityLog& log, int range, QDate today);

} // namespace ksana::ui
