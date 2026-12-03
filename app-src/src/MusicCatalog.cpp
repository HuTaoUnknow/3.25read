#include "MusicCatalog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>

QString MusicCatalog::normalizeKey(QString key)
{
    key = key.trimmed();
    if (key.startsWith(QLatin1Char('$')))
        key = key.mid(1);
    if ((key.startsWith(QLatin1Char('"')) && key.endsWith(QLatin1Char('"')))
        || (key.startsWith(QLatin1Char('\'')) && key.endsWith(QLatin1Char('\''))))
        key = key.mid(1, key.size() - 2);
    return key.trimmed();
}

QString MusicCatalog::urlFromBankPath(const QString &path)
{
    QString n = path;
    n.replace(QLatin1Char('\\'), QLatin1Char('/'));
    const int idx = n.indexOf(QStringLiteral("/Music/"), 0, Qt::CaseInsensitive);
    if (idx < 0)
        return {};
    QString rel = n.mid(idx + 7);
    if (rel.startsWith(QLatin1String("AVG/"), Qt::CaseInsensitive))
        rel = QStringLiteral("avg/") + rel.mid(4);
    if (rel.isEmpty())
        return {};
    return QStringLiteral("https://static.prts.wiki/music/music/") + rel + QStringLiteral(".mp3");
}

QJsonObject MusicCatalog::readObject(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

bool MusicCatalog::writeObject(const QString &path, const QJsonObject &obj)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    return f.commit();
}

QJsonObject MusicCatalog::keysToJson(const QHash<QString, MusicKeyEntry> &entries,
                                     const QStringList &onlyKeys)
{
    QJsonObject keys;
    auto writeOne = [&](const MusicKeyEntry &e) {
        if (e.key.isEmpty() || e.url.isEmpty())
            return;
        QJsonObject o;
        if (!e.path.isEmpty())
            o.insert(QStringLiteral("path"), e.path);
        o.insert(QStringLiteral("url"), e.url);
        keys.insert(e.key, o);
    };
    if (onlyKeys.isEmpty()) {
        for (auto it = entries.constBegin(); it != entries.constEnd(); ++it)
            writeOne(it.value());
    } else {
        for (const QString &k : onlyKeys) {
            const auto it = entries.constFind(k);
            if (it != entries.constEnd())
                writeOne(it.value());
        }
    }
    return keys;
}

bool MusicCatalog::loadFromFile(const QString &path)
{
    const int before = m_entries.size();
    mergeKeyMapFile(path);
    return m_entries.size() > before || QFile::exists(path);
}

int MusicCatalog::mergeKeyObject(const QJsonObject &keys)
{
    int added = 0;
    for (auto it = keys.begin(); it != keys.end(); ++it) {
        const QString key = normalizeKey(it.key());
        if (key.isEmpty())
            continue;
        QString url;
        QString path;
        const QJsonValue v = it.value();
        if (v.isString()) {
            url = v.toString();
        } else if (v.isObject()) {
            const QJsonObject o = v.toObject();
            url = o.value(QStringLiteral("url")).toString();
            path = o.value(QStringLiteral("path")).toString();
        }
        if (m_entries.contains(key)) {
            MusicKeyEntry &e = m_entries[key];
            if (e.path.isEmpty() && !path.isEmpty())
                e.path = path;
            // 已有 URL 一律保留，避免整表覆盖丢掉旧条目。
            continue;
        }
        if (url.isEmpty()) {
            MusicKeyGap g;
            g.key = key;
            g.path = path;
            g.proposedUrl = urlFromBankPath(path);
            g.reason = QStringLiteral("对照表条目没有可播放地址，未写入。");
            addGap(g);
            continue;
        }
        MusicKeyEntry e;
        e.key = key;
        e.path = path;
        e.url = url;
        m_entries.insert(key, e);
        if (!m_addedKeys.contains(key))
            m_addedKeys.append(key);
        ++added;
    }
    return added;
}

int MusicCatalog::mergeKeyMapFile(const QString &path)
{
    const QJsonObject root = readObject(path);
    if (root.isEmpty())
        return 0;
    const QJsonObject keys = root.contains(QStringLiteral("keys"))
                                 ? root.value(QStringLiteral("keys")).toObject()
                                 : root;
    return mergeKeyObject(keys);
}

void MusicCatalog::recordVariable(const QString &keyRaw, const QString &path)
{
    const QString key = normalizeKey(keyRaw);
    if (key.isEmpty() || path.isEmpty())
        return;
    if (!path.contains(QStringLiteral("/Music/"), Qt::CaseInsensitive)
        && !path.startsWith(QLatin1String("Sound_Beta_2/Music"), Qt::CaseInsensitive))
        return;
    const QString proposed = urlFromBankPath(path);
    if (m_entries.contains(key)) {
        MusicKeyEntry &e = m_entries[key];
        if (e.path.isEmpty())
            e.path = path;
        return;
    }
    MusicKeyGap g;
    g.key = key;
    g.path = path;
    g.proposedUrl = proposed;
    g.reason = QStringLiteral("已从 story_variables 取得资源路径，但播放地址尚未核实，未写入对照表。");
    addGap(g);
}

int MusicCatalog::mergeStoryVariablesFile(const QString &path)
{
    const QJsonObject root = readObject(path);
    if (root.isEmpty())
        return 0;
    const int before = m_gaps.size();
    for (auto it = root.begin(); it != root.end(); ++it) {
        if (!it.value().isString())
            continue;
        recordVariable(it.key(), it.value().toString());
    }
    return m_gaps.size() - before;
}

QString MusicCatalog::urlFor(const QString &key) const
{
    const QString k = normalizeKey(key);
    if (k.isEmpty())
        return {};
    if (k.startsWith(QLatin1String("http://")) || k.startsWith(QLatin1String("https://")))
        return k;
    if (m_entries.contains(k))
        return m_entries.value(k).url;
    if (k.contains(QStringLiteral("/Music/")) || k.startsWith(QLatin1String("Sound_Beta_2/")))
        return urlFromBankPath(k);
    return {};
}

bool MusicCatalog::contains(const QString &key) const
{
    return m_entries.contains(normalizeKey(key));
}

QStringList MusicCatalog::allKeys() const
{
    return m_entries.keys();
}

void MusicCatalog::addGap(const MusicKeyGap &gap)
{
    if (gap.key.isEmpty())
        return;
    for (const MusicKeyGap &g : m_gaps) {
        if (g.key == gap.key)
            return;
    }
    m_gaps.append(gap);
}

void MusicCatalog::resetMergeStats()
{
    m_addedKeys.clear();
    m_gaps.clear();
}

bool MusicCatalog::mergeIntoKeyMapFile(const QString &path) const
{
    MusicCatalog existing;
    if (QFile::exists(path))
        existing.loadFromFile(path);
    // 先放文件里的旧条目，再追加本次带 URL 的新条目。
    for (auto it = m_entries.constBegin(); it != m_entries.constEnd(); ++it) {
        if (it.value().url.isEmpty())
            continue;
        if (existing.m_entries.contains(it.key()))
            continue;
        existing.m_entries.insert(it.key(), it.value());
    }
    QJsonObject root = readObject(path);
    QJsonObject keys = keysToJson(existing.m_entries);
    if (root.isEmpty()) {
        root.insert(QStringLiteral("title"), QStringLiteral("Arknights story BGM key map"));
        root.insert(QStringLiteral("note"),
                    QStringLiteral("Maps official AVG PlayMusic keys to the same PRTS MP3 URLs used by ASS (https://ass.m-j.bond/)."));
    }
    root.insert(QStringLiteral("keys"), keys);
    root.insert(QStringLiteral("key_count"), keys.size());
    return writeObject(path, root);
}

bool MusicCatalog::writeAdditionsFile(const QString &path) const
{
    MusicCatalog existing;
    if (QFile::exists(path))
        existing.loadFromFile(path);
    QHash<QString, MusicKeyEntry> out = existing.entries();
    // 只把本次新增、且带可播放 URL 的 key 追加进覆盖层，不把整份基础对照表复制过去。
    for (const QString &key : m_addedKeys) {
        const auto it = m_entries.constFind(key);
        if (it == m_entries.constEnd() || it.value().url.isEmpty())
            continue;
        if (out.contains(key))
            continue;
        out.insert(key, it.value());
    }
    QJsonObject root;
    if (QFile::exists(path))
        root = readObject(path);
    root.insert(QStringLiteral("title"), QStringLiteral("Story BGM key map additions"));
    root.insert(QStringLiteral("note"),
                QStringLiteral("Incremental overlay. Existing keys are kept; entries without a verified URL are omitted."));
    const QJsonObject keys = keysToJson(out);
    root.insert(QStringLiteral("keys"), keys);
    root.insert(QStringLiteral("key_count"), keys.size());
    return writeObject(path, root);
}

bool MusicCatalog::writeGapsFile(const QString &path) const
{
    QJsonObject root;
    if (QFile::exists(path))
        root = readObject(path);
    QJsonObject keys = root.value(QStringLiteral("keys")).toObject();
    for (const MusicKeyGap &g : m_gaps) {
        QJsonObject o = keys.value(g.key).toObject();
        if (!g.path.isEmpty())
            o.insert(QStringLiteral("path"), g.path);
        if (!g.proposedUrl.isEmpty())
            o.insert(QStringLiteral("proposed_url"), g.proposedUrl);
        o.insert(QStringLiteral("url_verified"), false);
        if (!g.reason.isEmpty())
            o.insert(QStringLiteral("reason"), g.reason);
        keys.insert(g.key, o);
    }
    root.insert(QStringLiteral("title"), QStringLiteral("Unresolved story BGM keys"));
    root.insert(QStringLiteral("note"),
                QStringLiteral("这些 key 已出现在剧情脚本或 story_variables 中，但还没有已核实的播放地址，因此未写入可播放对照表，避免写入无效链接。"));
    root.insert(QStringLiteral("keys"), keys);
    root.insert(QStringLiteral("key_count"), keys.size());
    return writeObject(path, root);
}
