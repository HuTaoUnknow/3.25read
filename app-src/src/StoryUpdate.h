#pragma once

#include "AssetIndex.h"
#include "MusicCatalog.h"
#include "UpdatePack.h"

#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QSet>
#include <QStringList>

class DataStore;

// 一次更新导入的结果：新增条目与仍缺的资源/音乐 key。
struct UpdateReport {
    QStringList addedEvents;
    QStringList addedTimelineIds;
    QStringList addedOperators;
    QStringList addedProfessions;
    QStringList addedMusicKeys;
    QStringList musicKeysWithoutUrl;
    QStringList missingBackgrounds;
    QStringList missingCgs;
    QStringList missingStickers;
    bool clientVersionUpdated = false;
    QString clientVersion;
    QString error;
    bool ok = false;

    bool isEmpty() const;
    QString summaryZh() const;
    QJsonObject toJson() const;
};

// 统一的更新导入入口：读包 → 校验 → 合并 → 写覆盖层/索引 → 报告新增与缺口。
// 不覆盖 official_* 字段，也不改写随应用分发的官方 JSON。
class StoryUpdate : public QObject
{
    Q_OBJECT
public:
    explicit StoryUpdate(DataStore *store, const QString &overlayRoot, QObject *parent = nullptr);

    void setBundledDataDir(const QString &dir);
    QString bundledDataDir() const { return m_bundledDataDir; }
    QString overlayRoot() const { return m_overlayRoot; }
    QString overlayDataDir() const;

    // 从已经解压的目录（含 GitHub zipball 那一层）导入。失败时尽量恢复原覆盖层。
    bool importExtractedTree(const QString &extractedRoot, QString *error);
    // 从已经定位好的更新包导入。
    bool importPack(const UpdatePack &pack, QString *error);
    // 直接从一个包根目录导入（与拉取更新走同一套路径）。
    bool importDirectory(const QString &packOrExtracted, QString *error);

    const UpdateReport &report() const { return m_report; }
    bool writeReportFile(const QString &path) const;

    // 在已有资料库上扫描脚本缺口，不改文件。用于核对当前库。
    UpdateReport scanLibraryGaps() const;

    static void copyDir(const QString &from, const QString &to);

private:
    void resetReport();
    void mergeManifestFile(const QString &incomingPath, const QString &localPath);
    void mergeTimelineAdditions(const QString &incomingPath, const QString &localPath);
    void mergeJsonArrayFile(const QString &incomingPath, const QString &localPath,
                            const QString &arrayKey, const QString &idKey);
    void mergeMusic(const UpdatePack &pack);
    void scanAndRecordGaps(const UpdatePack &pack);
    QStringList snapshotEventIds() const;
    QSet<QString> existingTimelineIds() const;
    static QJsonObject readObject(const QString &path);
    static bool writeObject(const QString &path, const QJsonObject &obj);
    static QStringList jsonStringIds(const QJsonObject &obj, const QString &arrayKey, const QString &idKey);

    DataStore *m_store = nullptr;
    QString m_overlayRoot;
    QString m_bundledDataDir;
    UpdateReport m_report;
    MusicCatalog m_music;
};

