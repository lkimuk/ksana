#pragma once

#include <QStringList>
#include <atomic>

namespace ksana::ui {

// Only for the analysis copy. Never change display text or message positions.
QString normalizeResponses(QString text);
QStringList chatPhrases(QStringView clause);
bool hasPersonTag(const QString& token);
struct ExpressionMatch { qsizetype start; QString text, category; };
QVector<ExpressionMatch> chatExpressions(QStringView clause);
QStringList segmentHan(QStringView clause, const std::atomic_bool& canceled);

} // namespace ksana::ui
