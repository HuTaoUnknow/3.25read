#include "AssetIndex.h"
#include "MusicCatalog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QStringConverter>
#include <QTextStream>

void AssetIndex::addStoriesRoot(const QString &storiesRoot)
{
    if (storiesRoot.isEmpty() || m_storyRoots.contains(storiesRoot))
        return;
    m_storyRoots.append(storiesRoot);
}

void AssetIndex::addMusicCatalog(const MusicCatalog &catalog)
{
    for (const QString &k : catalog.allKeys())
        m_music.insert(MusicCatalog::normalizeKey(k));
}

void AssetIndex::indexFolder(const QString &storiesRoot, const QString &folder,
                             QHash<QString, QString> *into)
{
    if (!into || storiesRoot.isEmpty())
        return;
    const QDir dir(storiesRoot + QStringLiteral("/_shared/") + folder);
    const auto files = dir.entryInfoList(QDir::Files);
    for (const QFileInfo &fi : files) {
        const QString name = fi.fileName();
        if (name.endsWith(QLatin1String(".webp"), Qt::CaseInsensitive))
            continue;
        QString stem = name;
        const int dot = stem.lastIndexOf(QLatin1Char('.'));
        if (dot > 0)
            stem = stem.left(dot);
        const int cut = stem.indexOf(QStringLiteral("__"));
        if (cut > 0)
            stem = stem.left(cut);
        const QString rel = QStringLiteral("_shared/") + folder + QLatin1Char('/') + name;
        if (!into->contains(stem))
            into->insert(stem, rel);
    }
}

void AssetIndex::indexShared()
{
    for (const QString &root : m_storyRoots) {
        indexFolder(root, QStringLiteral("backgrounds"), &m_backgrounds);
        indexFolder(root, QStringLiteral("cgs"), &m_cgs);
        indexFolder(root, QStringLiteral("stickers"), &m_stickers);
    }
}

QString AssetIndex::stickerBase(const QString &scriptId)
{
    QString s = scriptId.trimmed();
    const int dol = s.indexOf(QLatin1Char('$'));
    if (dol > 0)
        s = s.left(dol);
    const int hash = s.indexOf(QLatin1Char('#'));
    if (hash > 0)
        s = s.left(hash);
    return s;
}

bool AssetIndex::isSkipSticker(const QString &id)
{
    const QString b = stickerBase(id).toLower();
    return b == QLatin1String("left") || b == QLatin1String("right")
           || b == QLatin1String("middle") || b == QLatin1String("mid")
           || b == QLatin1String("char_empty") || b == QLatin1String("empty")
           || b == QLatin1String("none") || b == QLatin1String("null");
}

QString AssetIndex::lookup(const QHash<QString, QString> &map, const QString &id) const
{
    if (id.isEmpty())
        return {};
    QStringList keys;
    keys << id;
    const QString base = stickerBase(id);
    if (base != id)
        keys << base;
    for (const QString &k : keys) {
        const QString rel = map.value(k);
        if (!rel.isEmpty())
            return rel;
    }
    for (auto it = map.constBegin(); it != map.constEnd(); ++it) {
        if (it.key().startsWith(base) || base.startsWith(it.key()))
            return it.value();
    }
    return {};
}

QString AssetIndex::resolvedRel(StoryAssetKind kind, const QString &id) const
{
    switch (kind) {
    case StoryAssetKind::Background:
        return lookup(m_backgrounds, id);
    case StoryAssetKind::Cg:
        return lookup(m_cgs, id);
    case StoryAssetKind::Sticker:
        return lookup(m_stickers, id);
    case StoryAssetKind::MusicKey:
        return hasMusic(id) ? id : QString();
    }
    return {};
}

bool AssetIndex::hasAsset(StoryAssetKind kind, const QString &id) const
{
    if (kind == StoryAssetKind::MusicKey)
        return hasMusic(id);
    return !resolvedRel(kind, id).isEmpty();
}

bool AssetIndex::hasMusic(const QString &key) const
{
    const QString k = MusicCatalog::normalizeKey(key);
    return !k.isEmpty() && m_music.contains(k);
}

QVector<StoryAssetRef> AssetIndex::scanScriptFile(const QString &path, const QString &eventId)
{
    QVector<StoryAssetRef> out;
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return out;
    static const QRegularExpression cmdRe(
        QStringLiteral(R"(^\[([A-Za-z_][\w.]*)\s*(?:\((.*)\))?\s*\](.*)$)"));
    static const QRegularExpression attrRe(
        QStringLiteral(R"(([A-Za-z_]\w*)\s*=\s*("(?:\\.|[^"])*"|'(?:\\.|[^'])*'|[^,\s)]+))"));

    auto unquote = [](QString v) {
        v = v.trimmed();
        if ((v.startsWith(QLatin1Char('"')) && v.endsWith(QLatin1Char('"')))
            || (v.startsWith(QLatin1Char('\'')) && v.endsWith(QLatin1Char('\''))))
            v = v.mid(1, v.size() - 2);
        return v;
    };

    QSet<QString> seen;
    auto push = [&](StoryAssetKind kind, const QString &id) {
        const QString trimmed = id.trimmed();
        if (trimmed.isEmpty())
            return;
        const QString sig = QString::number(int(kind)) + QLatin1Char('|') + trimmed;
        if (seen.contains(sig))
            return;
        seen.insert(sig);
        StoryAssetRef ref;
        ref.kind = kind;
        ref.id = trimmed;
        ref.eventId = eventId;
        ref.scriptRel = path;
        out.push_back(ref);
    };

    QTextStream in(&f);
    in.setEncoding(QStringConverter::Utf8);
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (!line.startsWith(QLatin1Char('[')))
            continue;
        const QRegularExpressionMatch m = cmdRe.match(line);
        if (!m.hasMatch())
            continue;
        const QString cmd = m.captured(1).toLower();
        const QString args = m.captured(2);
        QHash<QString, QString> attr;
        auto ait = attrRe.globalMatch(args);
        while (ait.hasNext()) {
            const QRegularExpressionMatch am = ait.next();
            attr.insert(am.captured(1).toLower(), unquote(am.captured(2)));
        }
        if (cmd == QLatin1String("background")) {
            push(StoryAssetKind::Background, attr.value(QStringLiteral("image")));
        } else if (cmd == QLatin1String("image")) {
            push(StoryAssetKind::Cg, attr.value(QStringLiteral("image")));
        } else if (cmd == QLatin1String("character") || cmd == QLatin1String("charslot")) {
            const QStringList nameKeys = {QStringLiteral("name"), QStringLiteral("name2"), QStringLiteral("name3")};
            for (const QString &key : nameKeys) {
                const QString v = attr.value(key);
                if (v.isEmpty() || isSkipSticker(v))
                    continue;
                const QString base = stickerBase(v);
                push(StoryAssetKind::Sticker, base.isEmpty() ? v : base);
            }
        } else if (cmd == QLatin1String("playmusic")) {
            if (attr.contains(QStringLiteral("key")))
                push(StoryAssetKind::MusicKey, MusicCatalog::normalizeKey(attr.value(QStringLiteral("key"))));
            if (attr.contains(QStringLiteral("intro")))
                push(StoryAssetKind::MusicKey, MusicCatalog::normalizeKey(attr.value(QStringLiteral("intro"))));
        }
    }
    return out;
}

QVector<StoryAssetRef> AssetIndex::scanStoriesDir(const QString &storiesDir) const
{
    QVector<StoryAssetRef> out;
    if (storiesDir.isEmpty())
        return out;
    const QDir eventsDir(storiesDir + QStringLiteral("/events"));
    const auto events = eventsDir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &ev : events) {
        const QString eventId = ev.fileName();
        const QStringList subs = {QStringLiteral("avg"), QStringLiteral("story")};
        for (const QString &sub : subs) {
            const QDir d(ev.absoluteFilePath() + QLatin1Char('/') + sub);
            const auto files = d.entryInfoList(QStringList() << QStringLiteral("*.txt"), QDir::Files);
            for (const QFileInfo &fi : files)
                out += scanScriptFile(fi.absoluteFilePath(), eventId);
        }
    }
    return out;
}

AssetIndex::GapList AssetIndex::collectGaps(const QVector<StoryAssetRef> &refs) const
{
    GapList g;
    QSet<QString> b, c, s, m;
    for (const StoryAssetRef &ref : refs) {
        switch (ref.kind) {
        case StoryAssetKind::Background:
            if (!hasAsset(ref.kind, ref.id) && !b.contains(ref.id)) {
                b.insert(ref.id);
                g.backgrounds.append(ref.id);
            }
            break;
        case StoryAssetKind::Cg:
            if (!hasAsset(ref.kind, ref.id) && !c.contains(ref.id)) {
                c.insert(ref.id);
                g.cgs.append(ref.id);
            }
            break;
        case StoryAssetKind::Sticker:
            if (!hasAsset(ref.kind, ref.id) && !s.contains(ref.id)) {
                s.insert(ref.id);
                g.stickers.append(ref.id);
            }
            break;
        case StoryAssetKind::MusicKey:
            if (!hasMusic(ref.id) && !m.contains(ref.id)) {
                m.insert(ref.id);
                g.musicKeys.append(ref.id);
            }
            break;
        }
    }
    return g;
}
