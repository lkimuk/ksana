#pragma once

#include <QSet>
#include <QStringList>
#include <atomic>

namespace ksana::ui {

// Only for the analysis copy. Never change display text or message positions.
QString normalizeResponses(QString text);
QStringList chatPhrases(QStringView clause);
QString wordTag(const QString& token);
bool hasPersonTag(const QString& token);
// Shared everyday vocabulary: function words plus conversational phrases and
// filler words. Used to keep ordinary speech out of topic/person candidates.
const QSet<QString>& stopWords();
const QSet<QString>& conversationalWords();
bool isEverydayWord(QStringView word);
struct ExpressionMatch { qsizetype start; QString text, category; };
QVector<ExpressionMatch> chatExpressions(QStringView clause);
QStringList segmentHan(QStringView clause, const std::atomic_bool& canceled);

} // namespace ksana::ui
