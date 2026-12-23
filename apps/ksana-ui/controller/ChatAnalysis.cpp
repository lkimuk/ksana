#include "controller/ChatAnalysis.h"
#include "service/ChatEmoticons.h"

#include <QtConcurrent>
#include <QDateTime>
#include <algorithm>
#include <utility>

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
    linkTask_.reset();
    keywordTask_.reset();
    searchTask_.reset();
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

void ChatAnalysis::open(const ksana::core::chat_history& archive, QString id, QString title, QUrl avatar, int count,
    int range, QString accountRoot, QString stickerDb)
{
    clear();
    if (id.isEmpty()) return;
    if (ksana::core::is_chat_room_username(id.toStdString())) group_.emplace();
    accountRoot_ = std::move(accountRoot);
    stickerDb_ = std::move(stickerDb);
    archive_ = archive;
    id_ = std::move(id);
    title_ = std::move(title);
    avatar_ = std::move(avatar);
    count_ = count;
    today_ = QDate::currentDate();
    setRange(range);
}

void ChatAnalysis::openGlobal(const ksana::core::chat_history& archive, const QVector<ChatConversationListEntry>& conversations)
{
    clear();
    if (conversations.isEmpty()) return;
    archive_ = archive;
    conversations_ = conversations;
    title_ = QStringLiteral("全局聊天分析");
    today_ = QDate::currentDate();
    setRange(0);
}

void ChatAnalysis::setRange(int range)
{
    if (!archive_ || (range != 0 && range != -3 && range != -12 && (range < 1970 || range > today_.year()))) return;
    range_ = range;
    if (!conversations_.isEmpty()) {
        run(statsTask_, [archive = *archive_, chats = conversations_, range, today = today_](const std::atomic_bool& canceled) {
            return globalStats(archive, chats, range, today, canceled);
        }, [this](QVariantMap result) {
            stats_ = std::move(result);
            emit statsChanged();
        });
        return;
    }
    keywordTask_.reset();
    searchTask_.reset();
    literal_ = {};
    linkTask_.reset();
    links_ = {};
    linksReady_ = false;
    clearDetails();
    keywords_ = {};
    indexed_ = false;
    emit keywordsChanged();
    struct Result { ActivityLog rows; std::optional<GroupDirectory> directory; QVariantMap stats; };
    run(statsTask_, [archive = *archive_, id = id_, log = log_, group = group_, range, today = today_](const std::atomic_bool& canceled) {
        Result result{{}, group};
        result.rows = log ? *log : readActivity(archive, id, canceled, group ? &*result.directory : nullptr);
        if (!canceled.load()) {
            result.stats = group ? groupStats(result.rows, *result.directory, range, today, canceled)
                                 : summarizeActivity(result.rows, range, today, false, &canceled);
        }
        return result;
    }, [this](Result result) {
        log_ = std::move(result.rows);
        group_ = std::move(result.directory);
        stats_ = std::move(result.stats);
        emit statsChanged();
    });
}

void ChatAnalysis::loadLinks()
{
    if (!group_ || !log_ || linksReady_ || linksBusy() || statsBusy() || !error().isEmpty()) return;
    run(linkTask_, [archive = *archive_, room = id_, directory = *group_, root = accountRoot_, db = stickerDb_,
                    range = range_, today = today_](const std::atomic_bool& canceled) {
        return groupLinks(archive, room, directory, root, db, range, today, canceled);
    }, [this](GroupLinks result) {
        links_ = std::move(result);
        linksReady_ = true;
    });
}

void ChatAnalysis::showMember(int member)
{
    if (!group_ || !log_ || statsBusy() || member < 0 || member >= group_->members.size()) return;
    const auto [first, last] = analysisRange(range_, today_);
    const auto from = first.startOfDay().toMSecsSinceEpoch();
    const auto until = last.addDays(1).startOfDay().toMSecsSinceEpoch();
    clearDetails();
    for (auto it = log_->crbegin(); it != log_->crend(); ++it) {
        if (it->timeMs < from) break;
        if (it->timeMs < until && it->member == member) positions_.append(it->position);
    }
    moreDetails();
}

void ChatAnalysis::loadKeywords()
{
    if (!archive_ || !log_ || indexed_ || statsBusy() || keywordsBusy() || !error().isEmpty()) return;
    for (const auto& cached : std::as_const(keywordCache_)) {
        if (cached.first != range_) continue;
        keywords_ = cached.second;
        indexed_ = true;
        emit keywordsChanged();
        return;
    }
    run(keywordTask_, [archive = *archive_, id = id_, range = range_, today = today_](const std::atomic_bool& canceled) {
        return indexKeywords(archive, id, range, today, canceled);
    }, [this](KeywordIndex result) {
        keywords_ = std::move(result);
        // Keep only completed ranges of this open conversation. Positions are
        // implicitly shared, and never stored on disk or across account changes.
        qsizetype positions = 0;
        for (const auto& hits : std::as_const(keywords_.positions)) positions += hits.size();
        if (positions <= 1'000'000) {
            if (keywordCache_.size() == 3) keywordCache_.removeFirst();
            keywordCache_.append({range_, keywords_});
        }
        indexed_ = true;
        emit keywordsChanged();
    });
}

void ChatAnalysis::searchText(const QString& text)
{
    const auto query = text.trimmed();
    if (query.isEmpty() && !searching() && literal_.row.isEmpty() && searchTask_.error.isEmpty()) return;
    searchTask_.reset();
    literal_ = {};
    if (!archive_ || !indexed_ || query.isEmpty()) {
        emit changed();
        return;
    }
    run(searchTask_, [archive = *archive_, id = id_, range = range_, today = today_, query](const std::atomic_bool& canceled) {
        return searchKeywordText(archive, id, range, today, query, canceled);
    }, [this](TextMatches result) { literal_ = std::move(result); });
}

void ChatAnalysis::showKeyword(const QString& key)
{
    const auto& index = key.startsWith("edge:") || key.startsWith("sticker:") ? links_.positions : keywords_.positions;
    const bool literal = key.startsWith("literal:") && literal_.row.value("lookup").toString() == key;
    if (!literal && !index.contains(key)) return;
    clearDetails();
    positions_ = literal ? literal_.positions : index.value(key);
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
    run(detailTask_, [archive = *archive_, id = id_, page, focus = focus_, directory = group_](const std::atomic_bool&) {
        QVariantList items;
        const std::vector<std::size_t> positions(page.begin(), page.end());
        for (const auto& entry : archive.messages_at(id.toStdString(), positions)) {
            const auto& message = entry.message;
            QString sender = !message.direction_known ? "发送方未知" : message.is_outgoing ? "我" : "对方";
            if (directory) {
                const auto index = directory->byId.value(directory->senderId(message), -1);
                sender = index < 0 ? QStringLiteral("成员未知") : directory->members.at(index).label;
            }
            items.append(QVariantMap{{"time", QDateTime::fromSecsSinceEpoch(message.create_time).toString("yyyy-MM-dd HH:mm:ss")},
                {"sender", sender},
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
    linkTask_.reset();
    keywordTask_.reset();
    searchTask_.reset();
    literal_ = {};
    archive_.reset();
    log_.reset();
    conversations_.clear();
    group_.reset();
    links_ = {};
    linksReady_ = false;
    accountRoot_.clear();
    stickerDb_.clear();
    id_.clear();
    title_.clear();
    avatar_.clear();
    stats_.clear();
    keywordCache_.clear();
    keywords_ = {};
    indexed_ = false;
    range_ = count_ = 0;
    clearDetails();
    emit dismissed();
    emit changed();
    emit statsChanged();
    emit keywordsChanged();
}
