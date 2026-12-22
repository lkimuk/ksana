#include "controller/ChatAnalysis.h"
#include "service/ChatEmoticons.h"

#include <QtConcurrent>
#include <QDateTime>
#include <algorithm>

using namespace ksana::ui;

namespace {
QString preview(const ksana::core::chat_message& message)
{
    using Kind = ksana::core::chat_message_kind;
    if (message.app && !message.app->title.empty()) return renderInlineEmoji(QString::fromStdString(message.app->title));
    switch (message.kind) {
    case Kind::text: return renderInlineEmoji(QString::fromStdString(message.content));
    case Kind::image: return "[图片]";
    case Kind::video: return "[视频]";
    case Kind::voice: return "[语音]";
    case Kind::file: return "[文件]";
    case Kind::emoticon: return "[表情]";
    case Kind::system: return "[系统消息]";
    case Kind::location: return "[位置]";
    case Kind::contact: return "[名片]";
    default: return "[消息]";
    }
}
}

QVariant AnalysisDetails::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rows_.size() || role != Qt::UserRole) return {};
    return rows_.at(index.row());
}

void AnalysisDetails::append(const QVariantList& items)
{
    if (items.isEmpty()) return;
    beginInsertRows({}, rowCount(), rowCount() + int(items.size()) - 1);
    rows_.append(items);
    endInsertRows();
}

void AnalysisDetails::clear()
{
    if (rows_.isEmpty()) return;
    beginResetModel();
    rows_.clear();
    endResetModel();
}

ChatAnalysis::~ChatAnalysis()
{
    statsTask_.reset();
    keywordTask_.reset();
    detailTask_.reset();
}

void ChatAnalysis::Task::reset()
{
    if (token) token->store(true);
    token.reset();
    error.clear();
}

template<typename Work, typename Apply>
void ChatAnalysis::run(Task& task, Work work, Apply apply)
{
    task.reset();
    const auto token = task.token = std::make_shared<std::atomic_bool>(false);
    using Result = decltype(work(*token));
    auto* watcher = new QFutureWatcher<Result>(this);
    connect(watcher, &QFutureWatcher<Result>::finished, this, [this, watcher, &task, token, apply]() {
        watcher->deleteLater();
        if (task.token != token) return;
        task.token.reset();
        try {
            apply(watcher->result());
        } catch (...) {
            task.error = QStringLiteral("读取失败，请重试。若记录已更新，请关闭分析并刷新消息。");
        }
        emit changed();
    });
    watcher->setFuture(QtConcurrent::run([work, token]() { return work(*token); }));
    emit changed();
}

void ChatAnalysis::open(const ksana::core::chat_history& archive, QString id, QString title, QUrl avatar, int count)
{
    clear();
    if (id.isEmpty() || ksana::core::is_chat_room_username(id.toStdString())) return;
    archive_ = archive;
    id_ = std::move(id);
    title_ = std::move(title);
    avatar_ = std::move(avatar);
    count_ = count;
    today_ = QDate::currentDate();
    setRange(0);
}

void ChatAnalysis::setRange(int range)
{
    if (!archive_ || (range != 0 && range != -3 && range != -12 && (range < 1970 || range > today_.year()))) return;
    range_ = range;
    keywordTask_.reset();
    clearDetails();
    keywords_ = {};
    indexed_ = false;
    emit keywordsChanged();
    run(statsTask_, [archive = *archive_, id = id_, log = log_, range, today = today_](const std::atomic_bool& canceled) {
        const auto rows = log ? *log : readActivity(archive, id, canceled);
        return std::make_pair(rows, canceled.load() ? QVariantMap{} : summarizeActivity(rows, range, today));
    }, [this](auto result) {
        log_ = std::move(result.first);
        stats_ = std::move(result.second);
        emit statsChanged();
    });
}

void ChatAnalysis::loadKeywords()
{
    if (!archive_ || !log_ || indexed_ || statsBusy() || keywordsBusy() || !error().isEmpty()) return;
    run(keywordTask_, [archive = *archive_, id = id_, range = range_, today = today_](const std::atomic_bool& canceled) {
        return indexKeywords(archive, id, range, today, canceled);
    }, [this](KeywordIndex result) {
        keywords_ = std::move(result);
        indexed_ = true;
        emit keywordsChanged();
    });
}

void ChatAnalysis::showKeyword(const QString& key)
{
    if (!keywords_.positions.contains(key)) return;
    clearDetails();
    positions_ = keywords_.positions.value(key);
    std::reverse(positions_.begin(), positions_.end());
    moreDetails();
}

void ChatAnalysis::showMoment(int position)
{
    if (!archive_ || !log_ || statsBusy() || position < 0 || position >= count_) return;
    const auto& log = *log_;
    const auto it = std::lower_bound(log.cbegin(), log.cend(), position,
        [](const Activity& item, int pos) { return item.position < pos; });
    if (it == log.cend() || it->position != position) return;
    const auto [first, last] = analysisRange(range_, today_);
    const auto start = first.startOfDay().toMSecsSinceEpoch();
    const auto end = last.addDays(1).startOfDay().toMSecsSinceEpoch();
    if (it->timeMs < start || it->timeMs >= end) return;
    clearDetails();
    focus_ = position;
    const int center = int(it - log.cbegin());
    for (int i = std::max(0, center - 4); i <= center + 4 && i < log.size(); ++i) {
        if (log[i].timeMs >= start && log[i].timeMs < end) positions_.append(log[i].position);
    }
    moreDetails();
}

void ChatAnalysis::moreDetails()
{
    if (!archive_ || detailsBusy() || details_.rowCount() >= positions_.size()) return;
    const auto page = positions_.mid(details_.rowCount(), 50);
    run(detailTask_, [archive = *archive_, id = id_, page, focus = focus_](const std::atomic_bool&) {
        QVariantList items;
        const std::vector<std::size_t> positions(page.begin(), page.end());
        for (const auto& entry : archive.messages_at(id.toStdString(), positions)) {
            const auto& message = entry.message;
            items.append(QVariantMap{{"time", QDateTime::fromSecsSinceEpoch(message.create_time).toString("yyyy-MM-dd HH:mm:ss")},
                {"sender", !message.direction_known ? "发送方未知" : message.is_outgoing ? "我" : "对方"},
                {"text", preview(message)}, {"focus", page.at(items.size()) == focus}});
        }
        return items;
    }, [this](const QVariantList& items) {
        details_.append(items);
    });
    emit detailsChanged();
}

void ChatAnalysis::clearDetails()
{
    if (positions_.isEmpty()) return;
    detailTask_.reset();
    positions_.clear();
    details_.clear();
    focus_ = -1;
    emit detailsChanged();
    emit changed();
}

void ChatAnalysis::clear()
{
    if (!archive_) return;
    statsTask_.reset();
    keywordTask_.reset();
    archive_.reset();
    log_.reset();
    id_.clear();
    title_.clear();
    avatar_.clear();
    stats_.clear();
    keywords_ = {};
    indexed_ = false;
    range_ = count_ = 0;
    clearDetails();
    emit dismissed();
    emit changed();
    emit statsChanged();
    emit keywordsChanged();
}
