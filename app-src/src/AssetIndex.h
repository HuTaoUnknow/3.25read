#pragma once

#include <QHash>
#include <QSet>
#include <QString>
#include <QStringList>
#include <QVector>

class MusicCatalog;

// 剧情脚本里出现的背景 / CG / 立牌 / 音乐 key，以及本地已有资源的索引。
// 已有的保留；缺少的记为缺口，而不是静默丢弃。
enum class StoryAssetKind {
    Background,
    Cg,
    Sticker,
    MusicKey
};

struct StoryAssetRef {
    StoryAssetKind kind = StoryAssetKind::Background;
    QString id;
    QString eventId;
    QString scriptRel;
};

class AssetIndex
{
public:
    void addStoriesRoot(const QString &storiesRoot);
    void addMusicCatalog(const MusicCatalog &catalog);
    void indexShared();

    static QVector<StoryAssetRef> scanScriptFile(const QString &path, const QString &eventId);
    QVector<StoryAssetRef> scanStoriesDir(const QString &storiesDir) const;

    QString resolvedRel(StoryAssetKind kind, const QString &id) const;
    bool hasAsset(StoryAssetKind kind, const QString &id) const;
    bool hasMusic(const QString &key) const;

    struct GapList {
        QStringList backgrounds;
        QStringList cgs;
        QStringList stickers;
        QStringList musicKeys;
    };
    GapList collectGaps(const QVector<StoryAssetRef> &refs) const;

private:
    void indexFolder(const QString &storiesRoot, const QString &folder, QHash<QString, QString> *into);
    QString lookup(const QHash<QString, QString> &map, const QString &id) const;
    static QString stickerBase(const QString &scriptId);
    static bool isSkipSticker(const QString &id);

    QStringList m_storyRoots;
    QHash<QString, QString> m_backgrounds;
    QHash<QString, QString> m_cgs;
    QHash<QString, QString> m_stickers;
    QSet<QString> m_music;
};
