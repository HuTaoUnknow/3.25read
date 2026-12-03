#include "StoryUpdate.h"
#include "DataStore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QSet>

StoryUpdate::StoryUpdate(DataStore *store, const QString &overlayRoot, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_overlayRoot(overlayRoot)
{
    if (m_store && !m_store->dataDirectory().isEmpty())
        m_bundledDataDir = m_store->dataDirectory();
}

void StoryUpdate::setBundledDataDir(const QString &dir)
{
    m_bundledDataDir = dir;
}

QString StoryUpdate::overlayDataDir() const
{
    if (m_overlayRoot.endsWith(QStringLiteral("/data"))
        || m_overlayRoot.endsWith(QStringLiteral("\\data")))
        return m_overlayRoot;
    return m_overlayRoot + QStringLiteral("/data");
}

void StoryUpdate::resetReport()
{
    m_report = UpdateReport();
}

bool UpdateReport::isEmpty() const
{
    return addedEvents.isEmpty() && addedTimelineIds.isEmpty()
           && addedOperators.isEmpty() && addedProfessions.isEmpty()
           && addedMusicKeys.isEmpty() && musicKeysWithoutUrl.isEmpty()
           && missingBackgrounds.isEmpty() && missingCgs.isEmpty()
           && missingStickers.isEmpty() && !clientVersionUpdated;
}

QString UpdateReport::summaryZh() const
{
    if (!ok && !error.isEmpty())
        return error;
    QStringList parts;
    if (!addedEvents.isEmpty())
        parts << QStringLiteral("新活动 %1").arg(addedEvents.size());
    if (!addedTimelineIds.isEmpty())
        parts << QStringLiteral("时间线条目 %1").arg(addedTimelineIds.size());
    if (!addedOperators.isEmpty())
        parts << QStringLiteral("新干员 %1").arg(addedOperators.size());
    if (!addedProfessions.isEmpty())
        parts << QStringLiteral("职业资料 %1").arg(addedProfessions.size());
    if (!addedMusicKeys.isEmpty())
        parts << QStringLiteral("新曲子 %1").arg(addedMusicKeys.size());
    if (clientVersionUpdated && !clientVersion.isEmpty())
        parts << QStringLiteral("版本 %1").arg(clientVersion);
    QStringList gaps;
    if (!musicKeysWithoutUrl.isEmpty())
        gaps << QStringLiteral("音乐 %1").arg(musicKeysWithoutUrl.size());
    if (!missingBackgrounds.isEmpty())
        gaps << QStringLiteral("背景 %1").arg(missingBackgrounds.size());
    if (!missingCgs.isEmpty())
        gaps << QStringLiteral("CG %1").arg(missingCgs.size());
    if (!missingStickers.isEmpty())
        gaps << QStringLiteral("立牌 %1").arg(missingStickers.size());
    QString text;
    if (parts.isEmpty())
        text = QStringLiteral("没有新的剧情或资料条目。");
    else
        text = QStringLiteral("已导入：") + parts.join(QStringLiteral("、")) + QStringLiteral("。");
    if (!gaps.isEmpty())
        text += QStringLiteral(" 缺口：") + gaps.join(QStringLiteral("、")) + QStringLiteral("。");
    return text;
}

QJsonObject UpdateReport::toJson() const
{
    auto arr = [](const QStringList &list) {
        QJsonArray a;
        for (const QString &s : list)
            a.append(s);
        return a;
    };
    QJsonObject o;
    o.insert(QStringLiteral("ok"), ok);
    if (!error.isEmpty())
        o.insert(QStringLiteral("error"), error);
    o.insert(QStringLiteral("added_events"), arr(addedEvents));
    o.insert(QStringLiteral("added_timeline_ids"), arr(addedTimelineIds));
    o.insert(QStringLiteral("added_operators"), arr(addedOperators));
    o.insert(QStringLiteral("added_professions"), arr(addedProfessions));
    o.insert(QStringLiteral("added_music_keys"), arr(addedMusicKeys));
    o.insert(QStringLiteral("music_keys_without_url"), arr(musicKeysWithoutUrl));
    o.insert(QStringLiteral("missing_backgrounds"), arr(missingBackgrounds));
    o.insert(QStringLiteral("missing_cgs"), arr(missingCgs));
    o.insert(QStringLiteral("missing_stickers"), arr(missingStickers));
    o.insert(QStringLiteral("client_version_updated"), clientVersionUpdated);
    if (!clientVersion.isEmpty())
        o.insert(QStringLiteral("client_version"), clientVersion);
    o.insert(QStringLiteral("summary"), summaryZh());
    return o;
}

QJsonObject StoryUpdate::readObject(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}

bool StoryUpdate::writeObject(const QString &path, const QJsonObject &obj)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile f(path);
    if (!f.open(QIODevice::WriteOnly))
        return false;
    f.write(QJsonDocument(obj).toJson(QJsonDocument::Indented));
    return f.commit();
}

QStringList StoryUpdate::jsonStringIds(const QJsonObject &obj, const QString &arrayKey, const QString &idKey)
{
    QStringList ids;
    const QJsonArray arr = obj.value(arrayKey).toArray();
    for (const QJsonValue &v : arr) {
        const QString id = v.toObject().value(idKey).toString();
        if (!id.isEmpty())
            ids << id;
    }
    return ids;
}

void StoryUpdate::copyDir(const QString &from, const QString &to)
{
    QDir src(from);
    if (!src.exists())
        return;
    QDir().mkpath(to);
    const auto items = src.entryInfoList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
    for (const QFileInfo &fi : items) {
        const QString dst = to + QLatin1Char('/') + fi.fileName();
        if (fi.isDir()) {
            copyDir(fi.absoluteFilePath(), dst);
        } else {
            QDir().mkpath(QFileInfo(dst).absolutePath());
            QFile::remove(dst);
            QFile::copy(fi.absoluteFilePath(), dst);
        }
    }
}

QStringList StoryUpdate::snapshotEventIds() const
{
    QStringList ids;
    auto take = [&](const QString &path) {
        const QJsonObject o = readObject(path);
        ids.append(jsonStringIds(o, QStringLiteral("events"), QStringLiteral("timeline_id")));
        // also accept story_review_id so we can talk about act ids
        ids.append(jsonStringIds(o, QStringLiteral("events"), QStringLiteral("story_review_id")));
    };
    if (!m_bundledDataDir.isEmpty())
        take(m_bundledDataDir + QStringLiteral("/stories/manifest.json"));
    take(overlayDataDir() + QStringLiteral("/stories/manifest.json"));
    ids.removeDuplicates();
    return ids;
}

QSet<QString> StoryUpdate::existingTimelineIds() const
{
    QSet<QString> have;
    if (m_store) {
        for (const StoryRecord &s : m_store->stories())
            have.insert(s.id);
    }
    const QJsonObject over = readObject(overlayDataDir() + QStringLiteral("/timeline_additions.json"));
    for (const QString &id : jsonStringIds(over, QStringLiteral("stories"), QStringLiteral("id")))
        have.insert(id);
    return have;
}

bool StoryUpdate::importDirectory(const QString &packOrExtracted, QString *error)
{
    return importExtractedTree(packOrExtracted, error);
}

bool StoryUpdate::importExtractedTree(const QString &extractedRoot, QString *error)
{
    const UpdatePack pack = UpdatePack::fromDirectory(extractedRoot);
    return importPack(pack, error);
}

bool StoryUpdate::importPack(const UpdatePack &pack, QString *error)
{
    resetReport();
    if (!pack.isValid()) {
        const QString msg = pack.errorString().isEmpty()
                                ? QStringLiteral("更新包无效。本地资料库未改动。")
                                : pack.errorString();
        m_report.error = msg;
        m_report.ok = false;
        if (error)
            *error = msg;
        return false;
    }

    const QStringList eventsBefore = snapshotEventIds();
    const QSet<QString> timelineBefore = existingTimelineIds();
    const QJsonObject opsBefore = readObject(overlayDataDir() + QStringLiteral("/operators_additions.json"));
    const QStringList opNamesBefore = jsonStringIds(opsBefore, QStringLiteral("operators"),
                                                    QStringLiteral("name_zh"));
    const QJsonObject profBefore = readObject(overlayDataDir()
                                              + QStringLiteral("/unofficial/operator_professions_additions.json"));
    const QStringList profBeforeIds = jsonStringIds(profBefore, QStringLiteral("operators"),
                                                    QStringLiteral("char_id"));

    const QString liveData = overlayDataDir();
    const QString staging = m_overlayRoot + QStringLiteral("/tmp/overlay-staging");
    const QString backup = m_overlayRoot + QStringLiteral("/tmp/overlay-backup");
    QDir(staging).removeRecursively();
    QDir().mkpath(staging + QStringLiteral("/data/stories"));

    // 先把已有覆盖层拷进暂存，失败或残包不会丢掉以前拉过的内容。
    if (QDir(liveData).exists())
        copyDir(liveData, staging + QStringLiteral("/data"));

    if (pack.hasStories()) {
        copyDir(pack.storiesDir(), staging + QStringLiteral("/data/stories"));
        const QString incomingMan = pack.storiesDir() + QStringLiteral("/manifest.json");
        if (QFile::exists(incomingMan)) {
            // 包里的 manifest 不能直接覆盖已有覆盖层，先按 id 合并。
            const QString stagedMan = staging + QStringLiteral("/data/stories/manifest.json");
            const QString previous = liveData + QStringLiteral("/stories/manifest.json");
            if (QFile::exists(previous)) {
                QFile::remove(stagedMan);
                QFile::copy(previous, stagedMan);
            }
            mergeManifestFile(incomingMan, stagedMan);
        }
    }

    auto copyIfExists = [](const QString &from, const QString &to) {
        if (!QFile::exists(from))
            return;
        QDir().mkpath(QFileInfo(to).absolutePath());
        QFile::remove(to);
        QFile::copy(from, to);
    };
    if (pack.hasTimeline())
        copyIfExists(pack.timelineAdditionsPath(), staging + QStringLiteral("/data/timeline_incoming.json"));
    if (pack.hasOperators())
        copyIfExists(pack.operatorsAdditionsPath(), staging + QStringLiteral("/data/operators_incoming.json"));
    if (pack.hasProfessions())
        copyIfExists(pack.professionsAdditionsPath(),
                     staging + QStringLiteral("/data/unofficial/professions_incoming.json"));
    if (pack.hasClientVersion())
        copyIfExists(pack.clientVersionPath(), staging + QStringLiteral("/data/client_version.json"));
    if (pack.hasMusicMap())
        copyIfExists(pack.musicKeyMapPath(), staging + QStringLiteral("/data/music/incoming_key_map.json"));
    if (pack.hasStoryVariables())
        copyIfExists(pack.storyVariablesPath(), staging + QStringLiteral("/data/music/incoming_story_variables.json"));

    QDir(backup).removeRecursively();
    if (QDir(liveData).exists())
        copyDir(liveData, backup);

    QDir(liveData).removeRecursively();
    copyDir(staging, liveData);

    if (!QDir(liveData).exists() && QDir(backup).exists()) {
        copyDir(backup, liveData);
        const QString msg = QStringLiteral("合并到本地资料库失败，已恢复原覆盖层。");
        m_report.error = msg;
        m_report.ok = false;
        if (error)
            *error = msg;
        return false;
    }

    const QString incomingTl = liveData + QStringLiteral("/timeline_incoming.json");
    if (QFile::exists(incomingTl)) {
        mergeTimelineAdditions(incomingTl, liveData + QStringLiteral("/timeline_additions.json"));
        QFile::remove(incomingTl);
    }
    const QString incomingOps = liveData + QStringLiteral("/operators_incoming.json");
    if (QFile::exists(incomingOps)) {
        mergeJsonArrayFile(incomingOps,
                           liveData + QStringLiteral("/operators_additions.json"),
                           QStringLiteral("operators"),
                           QStringLiteral("name_zh"));
        QFile::remove(incomingOps);
    }
    const QString incomingProf = liveData + QStringLiteral("/unofficial/professions_incoming.json");
    if (QFile::exists(incomingProf)) {
        mergeJsonArrayFile(incomingProf,
                           liveData + QStringLiteral("/unofficial/operator_professions_additions.json"),
                           QStringLiteral("operators"),
                           QStringLiteral("char_id"));
        QFile::remove(incomingProf);
    }

    UpdatePack applied = pack;
    mergeMusic(applied);
    scanAndRecordGaps(applied);

    const QStringList eventsAfter = jsonStringIds(
        readObject(liveData + QStringLiteral("/stories/manifest.json")),
        QStringLiteral("events"), QStringLiteral("timeline_id"));
    for (const QString &id : eventsAfter) {
        if (!id.isEmpty() && !eventsBefore.contains(id))
            m_report.addedEvents.append(id);
    }
    const QStringList tlAfter = jsonStringIds(
        readObject(liveData + QStringLiteral("/timeline_additions.json")),
        QStringLiteral("stories"), QStringLiteral("id"));
    for (const QString &id : tlAfter) {
        if (!id.isEmpty() && !timelineBefore.contains(id))
            m_report.addedTimelineIds.append(id);
    }
    const QStringList opAfter = jsonStringIds(
        readObject(liveData + QStringLiteral("/operators_additions.json")),
        QStringLiteral("operators"), QStringLiteral("name_zh"));
    for (const QString &name : opAfter) {
        if (!name.isEmpty() && !opNamesBefore.contains(name))
            m_report.addedOperators.append(name);
    }
    const QStringList profAfter = jsonStringIds(
        readObject(liveData + QStringLiteral("/unofficial/operator_professions_additions.json")),
        QStringLiteral("operators"), QStringLiteral("char_id"));
    for (const QString &id : profAfter) {
        if (!id.isEmpty() && !profBeforeIds.contains(id))
            m_report.addedProfessions.append(id);
    }
    if (pack.hasClientVersion() && QFile::exists(liveData + QStringLiteral("/client_version.json"))) {
        m_report.clientVersionUpdated = true;
        const QJsonObject cv = readObject(liveData + QStringLiteral("/client_version.json"));
        const QStringList keys = {QStringLiteral("client"), QStringLiteral("clientVersion"),
                                  QStringLiteral("client_version")};
        for (const QString &k : keys) {
            const QString v = cv.value(k).toString().trimmed();
            if (!v.isEmpty()) {
                m_report.clientVersion = v;
                break;
            }
        }
    }

    m_report.ok = true;
    writeReportFile(liveData + QStringLiteral("/update_report.json"));
    return true;
}

void StoryUpdate::mergeManifestFile(const QString &incomingPath, const QString &localPath)
{
    const QJsonObject incoming = readObject(incomingPath);
    const QJsonArray evs = incoming.value(QStringLiteral("events")).toArray();
    if (evs.isEmpty())
        return;
    QJsonObject local = readObject(localPath);
    QJsonArray outEvents = local.value(QStringLiteral("events")).toArray();
    QSet<QString> have;
    for (const QJsonValue &v : outEvents) {
        const QString id = v.toObject().value(QStringLiteral("timeline_id")).toString();
        if (!id.isEmpty())
            have.insert(id);
    }
    for (const QJsonValue &v : evs) {
        const QJsonObject o = v.toObject();
        const QString id = o.value(QStringLiteral("timeline_id")).toString();
        if (id.isEmpty() || have.contains(id))
            continue;
        outEvents.append(o);
        have.insert(id);
    }
    local.insert(QStringLiteral("events"), outEvents);
    if (!local.contains(QStringLiteral("title")) && incoming.contains(QStringLiteral("title")))
        local.insert(QStringLiteral("title"), incoming.value(QStringLiteral("title")));
    writeObject(localPath, local);
}

void StoryUpdate::mergeTimelineAdditions(const QString &incomingPath, const QString &localPath)
{
    const QJsonObject incoming = readObject(incomingPath);
    const QJsonArray add = incoming.value(QStringLiteral("stories")).toArray();
    if (add.isEmpty())
        return;
    QJsonObject local = readObject(localPath);
    QJsonArray out = local.value(QStringLiteral("stories")).toArray();
    QSet<QString> have = existingTimelineIds();
    for (const QJsonValue &v : out) {
        const QString id = v.toObject().value(QStringLiteral("id")).toString();
        if (!id.isEmpty())
            have.insert(id);
    }
    for (const QJsonValue &v : add) {
        const QJsonObject o = v.toObject();
        const QString id = o.value(QStringLiteral("id")).toString();
        if (id.isEmpty() || have.contains(id))
            continue;
        out.append(o);
        have.insert(id);
    }
    local.insert(QStringLiteral("stories"), out);
    writeObject(localPath, local);
}

void StoryUpdate::mergeJsonArrayFile(const QString &incomingPath, const QString &localPath,
                                     const QString &arrayKey, const QString &idKey)
{
    const QJsonObject incoming = readObject(incomingPath);
    const QJsonArray add = incoming.value(arrayKey).toArray();
    if (add.isEmpty())
        return;
    QJsonObject local = readObject(localPath);
    QJsonArray out = local.value(arrayKey).toArray();
    QSet<QString> have;
    for (const QJsonValue &v : out) {
        const QString id = v.toObject().value(idKey).toString();
        if (!id.isEmpty())
            have.insert(id);
        const QString name = v.toObject().value(QStringLiteral("name_zh")).toString();
        if (!name.isEmpty())
            have.insert(name);
    }
    for (const QJsonValue &v : add) {
        const QJsonObject o = v.toObject();
        const QString id = o.value(idKey).toString();
        const QString name = o.value(QStringLiteral("name_zh")).toString();
        if ((!id.isEmpty() && have.contains(id)) || (!name.isEmpty() && have.contains(name)))
            continue;
        if (id.isEmpty() && name.isEmpty())
            continue;
        out.append(o);
        if (!id.isEmpty())
            have.insert(id);
        if (!name.isEmpty())
            have.insert(name);
    }
    local.insert(arrayKey, out);
    if (incoming.contains(QStringLiteral("client")))
        local.insert(QStringLiteral("client"), incoming.value(QStringLiteral("client")));
    if (incoming.contains(QStringLiteral("branches")))
        local.insert(QStringLiteral("branches"), incoming.value(QStringLiteral("branches")));
    writeObject(localPath, local);
}

void StoryUpdate::mergeMusic(const UpdatePack &pack)
{
    const QString liveData = overlayDataDir();
    m_music = MusicCatalog();
    if (!m_bundledDataDir.isEmpty()) {
        m_music.loadFromFile(m_bundledDataDir + QStringLiteral("/music/key_map.json"));
        m_music.loadFromFile(m_bundledDataDir + QStringLiteral("/music/overrides.json"));
    }
    m_music.loadFromFile(liveData + QStringLiteral("/music/key_map.json"));
    m_music.loadFromFile(liveData + QStringLiteral("/music/key_map_additions.json"));
    m_music.loadFromFile(liveData + QStringLiteral("/music/overrides.json"));
    m_music.resetMergeStats();

    const QString incomingMap = liveData + QStringLiteral("/music/incoming_key_map.json");
    if (QFile::exists(incomingMap)) {
        m_music.mergeKeyMapFile(incomingMap);
        QFile::remove(incomingMap);
    } else if (pack.hasMusicMap()) {
        m_music.mergeKeyMapFile(pack.musicKeyMapPath());
    }
    const QString incomingVar = liveData + QStringLiteral("/music/incoming_story_variables.json");
    if (QFile::exists(incomingVar)) {
        m_music.mergeStoryVariablesFile(incomingVar);
        QFile::remove(incomingVar);
    } else if (pack.hasStoryVariables()) {
        m_music.mergeStoryVariablesFile(pack.storyVariablesPath());
    }

    m_music.writeAdditionsFile(liveData + QStringLiteral("/music/key_map_additions.json"));
    m_report.addedMusicKeys = m_music.addedKeys();
}

void StoryUpdate::scanAndRecordGaps(const UpdatePack &pack)
{
    const QString liveData = overlayDataDir();
    AssetIndex index;
    if (!m_bundledDataDir.isEmpty())
        index.addStoriesRoot(m_bundledDataDir + QStringLiteral("/stories"));
    index.addStoriesRoot(liveData + QStringLiteral("/stories"));
    index.addMusicCatalog(m_music);
    index.indexShared();

    QVector<StoryAssetRef> refs;
    if (pack.hasStories()) {
        // 只扫描本包脚本，避免把资料库里历史上已有的立牌缺口算进这一次更新。
        refs += index.scanStoriesDir(pack.storiesDir());
    }
    const AssetIndex::GapList gaps = index.collectGaps(refs);
    m_report.missingBackgrounds = gaps.backgrounds;
    m_report.missingCgs = gaps.cgs;
    m_report.missingStickers = gaps.stickers;

    QSet<QString> musicGaps;
    for (const QString &k : gaps.musicKeys)
        musicGaps.insert(k);
    for (const MusicKeyGap &g : m_music.gaps()) {
        if (!g.key.isEmpty())
            musicGaps.insert(g.key);
    }
    // 脚本里缺 URL 的 key 也写入缺口表，便于下一次更新补齐。
    for (const QString &k : musicGaps) {
        if (m_music.contains(k) && !m_music.urlFor(k).isEmpty())
            continue;
        MusicKeyGap g;
        g.key = k;
        for (const MusicKeyGap &existing : m_music.gaps()) {
            if (existing.key == k) {
                g = existing;
                break;
            }
        }
        if (g.reason.isEmpty())
            g.reason = QStringLiteral("剧情脚本中出现了该 key，但本地对照表没有已核实的播放地址。");
        m_music.addGap(g);
        if (!m_report.musicKeysWithoutUrl.contains(k))
            m_report.musicKeysWithoutUrl.append(k);
    }
    m_music.writeGapsFile(liveData + QStringLiteral("/music/key_gaps.json"));
}

UpdateReport StoryUpdate::scanLibraryGaps() const
{
    UpdateReport r;
    MusicCatalog cat;
    if (!m_bundledDataDir.isEmpty()) {
        cat.loadFromFile(m_bundledDataDir + QStringLiteral("/music/key_map.json"));
        cat.loadFromFile(m_bundledDataDir + QStringLiteral("/music/overrides.json"));
    }
    const QString liveData = overlayDataDir();
    cat.loadFromFile(liveData + QStringLiteral("/music/key_map.json"));
    cat.loadFromFile(liveData + QStringLiteral("/music/key_map_additions.json"));
    cat.loadFromFile(liveData + QStringLiteral("/music/overrides.json"));

    AssetIndex index;
    if (!m_bundledDataDir.isEmpty())
        index.addStoriesRoot(m_bundledDataDir + QStringLiteral("/stories"));
    index.addStoriesRoot(liveData + QStringLiteral("/stories"));
    index.addMusicCatalog(cat);
    index.indexShared();

    QVector<StoryAssetRef> refs;
    if (!m_bundledDataDir.isEmpty())
        refs += index.scanStoriesDir(m_bundledDataDir + QStringLiteral("/stories"));
    refs += index.scanStoriesDir(liveData + QStringLiteral("/stories"));
    const AssetIndex::GapList gaps = index.collectGaps(refs);
    r.missingBackgrounds = gaps.backgrounds;
    r.missingCgs = gaps.cgs;
    r.missingStickers = gaps.stickers;
    r.musicKeysWithoutUrl = gaps.musicKeys;
    r.ok = true;
    return r;
}

bool StoryUpdate::writeReportFile(const QString &path) const
{
    return writeObject(path, m_report.toJson());
}
