#pragma once

#include <QHash>
#include <QString>
#include <QStringList>
#include <QJsonObject>
#include <QVector>

// 剧情 BGM 对照表：官方 PlayMusic key -> PRTS / ASS 同款 URL。
// 只做增量合并，不会整表覆盖丢掉已有条目。没有核实过的地址不会写进可播放对照表。
struct MusicKeyEntry {
    QString key;
    QString path;
    QString url;
};

struct MusicKeyGap {
    QString key;
    QString path;
    QString proposedUrl;
    QString reason;
};

class MusicCatalog
{
public:
    static QString normalizeKey(QString key);
    // 与现有对照表相同的规则：Sound_Beta_2/Music/ 之后的相对路径，AVG 目录发布为 avg。
    static QString urlFromBankPath(const QString &path);

    bool loadFromFile(const QString &path);
    // 合并一份 key_map（对象或 {keys: {...}}）。已有 key 保留原 path/url，只追加新的、带可播放 URL 的条目。
    int mergeKeyMapFile(const QString &path);
    // 从 story_variables 增量合并：记下 path；仅当该 key 尚无 URL 时记入缺口，不把未核实地址写入对照表。
    int mergeStoryVariablesFile(const QString &path);

    QString urlFor(const QString &key) const;
    bool contains(const QString &key) const;
    int size() const { return m_entries.size(); }
    QStringList allKeys() const;
    QHash<QString, MusicKeyEntry> entries() const { return m_entries; }

    QStringList addedKeys() const { return m_addedKeys; }
    QVector<MusicKeyGap> gaps() const { return m_gaps; }
    void addGap(const MusicKeyGap &gap);

    // 把带 URL 的条目增量写入目标 key_map，保留文件里已有的全部旧条目。
    bool mergeIntoKeyMapFile(const QString &path) const;
    // 写入覆盖层增量对照（同样不丢旧增量）。
    bool writeAdditionsFile(const QString &path) const;
    bool writeGapsFile(const QString &path) const;
    // 在载入已有对照表之后调用，使随后的 merge 只把新包条目记为新增。
    void resetMergeStats();

private:
    int mergeKeyObject(const QJsonObject &keys);
    void recordVariable(const QString &key, const QString &path);
    static QJsonObject readObject(const QString &path);
    static bool writeObject(const QString &path, const QJsonObject &obj);
    static QJsonObject keysToJson(const QHash<QString, MusicKeyEntry> &entries,
                                  const QStringList &onlyKeys = {});

    QHash<QString, MusicKeyEntry> m_entries;
    QStringList m_addedKeys;
    QVector<MusicKeyGap> m_gaps;
};
