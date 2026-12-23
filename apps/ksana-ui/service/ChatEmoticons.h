#pragma once

#include <QHash>
#include <QSize>
#include <QString>
#include <QStringList>
#include <QUrl>

namespace ksana::ui {

QString renderInlineEmoji(const QString& text);

struct StickerImage {
    QUrl url;
    QSize size;
    bool animated = false;
};

QStringList stickerIds(const QString& xml, QString* caption = nullptr);

struct ChatSticker {
    QString caption;
    StickerImage image;
};

class ChatEmoticons {
public:
    ChatEmoticons(const QString& accountRoot, const QString& metadataPath);
    ChatSticker resolve(const QString& xml);
    static constexpr int maxBytes = 16 * 1024 * 1024;

private:
    void indexFiles();
    void loadCaptions();
    StickerImage findImage(const QString& id) const;

    QString root_;
    QString metadataPath_;
    bool indexed_ = false;
    QHash<QString, QStringList> files_;
    QHash<QString, QString> captions_;
    QHash<QString, StickerImage> images_;
};

} // namespace ksana::ui
