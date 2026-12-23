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
    int member = -1;
};

using ActivityLog = QVector<Activity>;
struct GroupDirectory;
ActivityLog readActivity(const core::chat_history& archive, const QString& conversation,
    const std::atomic_bool& canceled, GroupDirectory* group = nullptr);

// 0 = all dates, -3/-12 = trailing calendar months, positive = a calendar year.
QPair<QDate, QDate> analysisRange(int range, QDate today);
QVariantMap summarizeActivity(const ActivityLog& log, int range, QDate today, bool group = false,
    const std::atomic_bool* canceled = nullptr);

} // namespace ksana::ui
