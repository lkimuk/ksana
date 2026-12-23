#pragma once

#include "service/ChatKeywords.h"
#include <memory>

namespace ksana::ui {

struct Frequency {
    int me = 0, peer = 0, unknown = 0;
    QVector<int> positions;
    int total() const { return me + peer + unknown; }
    void record(std::optional<bool> mine, int position) {
        if (!mine.has_value()) ++unknown;
        else ++(*mine ? me : peer);
        if (positions.isEmpty() || positions.constLast() != position) positions.append(position);
    }
    QVariantMap row(const QString& label, const QString& lookup) const {
        return {{"label", label}, {"lookup", lookup}, {"me", me}, {"peer", peer},
                {"unknown", unknown}, {"total", total()}};
    }
};
using Counts = QHash<QString, Frequency>;
QVariantList ranked(const Counts& counts, KeywordIndex& index, const QString& prefix, int minimum = 1, int limit = 30);

// One instance per conversation and time range. Stores token IDs, not message bodies.
class ChatPeople;
class ChatTerms {
public:
    explicit ChatTerms(const std::atomic_bool& canceled);
    ~ChatTerms();
    void add(const QString& text, int position, std::optional<bool> outgoing, ChatPeople& people);
    void finish(KeywordIndex& index);

private:
    struct Data;
    std::unique_ptr<Data> data_;
};

} // namespace ksana::ui
