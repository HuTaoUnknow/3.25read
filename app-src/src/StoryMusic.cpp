#include "StoryMusic.h"
#include "MusicCatalog.h"

#include <QAudioOutput>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMediaPlayer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QUrl>

StoryMusic::StoryMusic(QObject *parent)
    : QObject(parent)
{
    m_net = new QNetworkAccessManager(this);
    m_audio = new QAudioOutput(this);
    m_audio->setVolume(0.4);
    m_player = new QMediaPlayer(this);
    m_player->setAudioOutput(m_audio);
    m_player->setLoops(QMediaPlayer::Infinite);

    connect(m_player, &QMediaPlayer::playbackStateChanged, this, [this](QMediaPlayer::PlaybackState) {
        emit statusChanged();
    });
    connect(m_player, &QMediaPlayer::mediaStatusChanged, this, [this](QMediaPlayer::MediaStatus st) {
        if (st == QMediaPlayer::InvalidMedia || st == QMediaPlayer::EndOfMedia) {
            if (st == QMediaPlayer::InvalidMedia)
                m_lastError = m_player->errorString();
        } else if (st == QMediaPlayer::BufferedMedia || st == QMediaPlayer::LoadedMedia) {
            if (m_player->error() == QMediaPlayer::NoError)
                m_lastError.clear();
        }
        emit statusChanged();
    });
    connect(m_player, &QMediaPlayer::errorOccurred, this, [this](QMediaPlayer::Error, const QString &err) {
        m_lastError = err;
        // Retry once with a lowercased URL if the original 404s on a mixed-case path.
        if (m_activeUrl.contains(QLatin1String("://")) && m_activeUrl != m_activeUrl.toLower()) {
            const QString lower = m_activeUrl.toLower();
            m_activeUrl = lower;
            m_lastSource = QStringLiteral("stream-lower");
            m_player->setSource(QUrl(lower));
            if (m_enabled && m_wantPlaying)
                m_player->play();
        }
        emit statusChanged();
    });
}

void StoryMusic::setDataDir(const QString &dataDir)
{
    m_dataDir = dataDir;
    loadMaps();
}

void StoryMusic::setOverlayDir(const QString &overlayDir)
{
    m_overlayDir = overlayDir;
    loadMaps();
}

void StoryMusic::reloadMaps()
{
    loadMaps();
}

void StoryMusic::loadMaps()
{
    MusicCatalog cat;
    auto loadOverrideFile = [this](const QString &path) {
        QFile f(path);
        if (!f.open(QIODevice::ReadOnly))
            return;
        const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
        const QJsonObject keys = root.contains(QStringLiteral("keys"))
                                     ? root.value(QStringLiteral("keys")).toObject()
                                     : root;
        for (auto it = keys.begin(); it != keys.end(); ++it) {
            QString url;
            const QJsonValue v = it.value();
            if (v.isString())
                url = v.toString();
            else if (v.isObject())
                url = v.toObject().value(QStringLiteral("url")).toString();
            if (url.isEmpty())
                continue;
            m_overrides.insert(it.key(), url);
        }
    };

    if (!m_dataDir.isEmpty()) {
        cat.loadFromFile(m_dataDir + QStringLiteral("/music/key_map.json"));
        cat.loadFromFile(m_dataDir + QStringLiteral("/music/overrides.json"));
    }
    if (!m_overlayDir.isEmpty()) {
        cat.loadFromFile(m_overlayDir + QStringLiteral("/music/key_map.json"));
        cat.loadFromFile(m_overlayDir + QStringLiteral("/music/key_map_additions.json"));
        cat.loadFromFile(m_overlayDir + QStringLiteral("/music/overrides.json"));
    }

    m_urls.clear();
    m_overrides.clear();
    const auto entries = cat.entries();
    for (auto it = entries.constBegin(); it != entries.constEnd(); ++it) {
        if (!it.value().url.isEmpty())
            m_urls.insert(it.key(), it.value().url);
    }
    if (!m_dataDir.isEmpty())
        loadOverrideFile(m_dataDir + QStringLiteral("/music/overrides.json"));
    if (!m_overlayDir.isEmpty())
        loadOverrideFile(m_overlayDir + QStringLiteral("/music/overrides.json"));
    for (auto it = m_overrides.constBegin(); it != m_overrides.constEnd(); ++it)
        m_urls.insert(it.key(), it.value());
}

void StoryMusic::saveOverrides()
{
    if (m_dataDir.isEmpty() || m_overrides.isEmpty())
        return;
    QDir().mkpath(m_dataDir + QStringLiteral("/music"));
    QJsonObject keys;
    for (auto it = m_overrides.begin(); it != m_overrides.end(); ++it)
        keys.insert(it.key(), it.value());
    QJsonObject root;
    root.insert(QStringLiteral("source"),
                QStringLiteral("Harvested from ASS chapter JSON (https://ass.m-j.bond/)"));
    root.insert(QStringLiteral("keys"), keys);
    QFile f(m_dataDir + QStringLiteral("/music/overrides.json"));
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

QString StoryMusic::normalizeKey(QString key)
{
    return MusicCatalog::normalizeKey(key);
}

QString StoryMusic::urlFromBankPath(const QString &path)
{
    return MusicCatalog::urlFromBankPath(path);
}

QString StoryMusic::urlFor(const QString &keyRaw) const
{
    const QString key = normalizeKey(keyRaw);
    if (key.isEmpty())
        return {};
    if (key.startsWith(QLatin1String("http://")) || key.startsWith(QLatin1String("https://")))
        return key;
    if (m_urls.contains(key))
        return m_urls.value(key);
    if (key.contains(QStringLiteral("/Music/")) || key.startsWith(QLatin1String("Sound_Beta_2/")))
        return urlFromBankPath(key);
    return {};
}

void StoryMusic::bindUrl(const QString &keyRaw, const QString &url)
{
    const QString key = normalizeKey(keyRaw);
    if (key.isEmpty() || url.isEmpty())
        return;
    m_urls.insert(key, url);
    m_overrides.insert(key, url);
}

void StoryMusic::setEnabled(bool on)
{
    if (m_enabled == on)
        return;
    m_enabled = on;
    if (!m_enabled) {
        if (m_player)
            m_player->pause();
    } else if (m_wantPlaying) {
        apply(true, m_wantKey, m_wantIntro, m_wantVolume);
    }
    emit statusChanged();
}

void StoryMusic::stop()
{
    m_wantPlaying = false;
    m_wantKey.clear();
    m_activeKey.clear();
    m_activeUrl.clear();
    m_lastSource = QStringLiteral("none");
    if (m_player)
        m_player->stop();
    emit statusChanged();
}

void StoryMusic::apply(bool playing, const QString &key, const QString &intro, qreal volume)
{
    m_wantPlaying = playing && !normalizeKey(key).isEmpty();
    m_wantKey = normalizeKey(key);
    m_wantIntro = normalizeKey(intro);
    m_wantVolume = qBound(0.0, volume, 1.0);

    if (!m_enabled || !m_wantPlaying) {
        if (m_player && m_player->playbackState() != QMediaPlayer::StoppedState)
            m_player->stop();
        if (!m_wantPlaying) {
            m_activeKey.clear();
            m_activeUrl.clear();
            m_lastSource = QStringLiteral("none");
        }
        emit statusChanged();
        return;
    }

    if (m_audio)
        m_audio->setVolume(qreal(m_wantVolume));

    if (m_wantKey == m_activeKey && m_player
        && (m_player->playbackState() == QMediaPlayer::PlayingState
            || m_player->playbackState() == QMediaPlayer::PausedState)) {
        if (m_player->playbackState() == QMediaPlayer::PausedState)
            m_player->play();
        emit statusChanged();
        return;
    }

    const QString url = urlFor(m_wantKey);
    if (url.isEmpty()) {
        m_activeKey = m_wantKey;
        m_activeUrl.clear();
        m_lastSource = QStringLiteral("unresolved");
        m_lastError = QStringLiteral("no url for key ") + m_wantKey;
        if (m_player)
            m_player->stop();
        emit statusChanged();
        return;
    }
    playUrl(url, m_wantVolume);
}

void StoryMusic::playUrl(const QString &url, qreal volume)
{
    m_activeKey = m_wantKey;
    m_activeUrl = url;
    m_lastError.clear();
    if (m_audio)
        m_audio->setVolume(qreal(volume));

    const QString cached = cachePathForUrl(url);
    if (!cached.isEmpty() && QFile::exists(cached) && QFileInfo(cached).size() > 1024) {
        m_lastSource = QStringLiteral("cache");
        m_player->setSource(QUrl::fromLocalFile(cached));
        if (m_enabled)
            m_player->play();
        emit statusChanged();
        return;
    }

    m_lastSource = QStringLiteral("stream");
    m_player->setSource(QUrl(url));
    if (m_enabled)
        m_player->play();
    emit statusChanged();

    // Opportunistic cache for the next time this key is played.
    if (!cached.isEmpty() && !QFile::exists(cached)) {
        QNetworkRequest req;
        req.setUrl(QUrl(url));
        req.setRawHeader("User-Agent", "ArknightsTerraArchive/0.1 (personal story viewer)");
        QNetworkReply *rep = m_net->get(req);
        connect(rep, &QNetworkReply::finished, this, [this, rep, cached]() {
            const QByteArray body = rep->readAll();
            const int code = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
            rep->deleteLater();
            if (code >= 400 || body.size() < 1024)
                return;
            QDir().mkpath(QFileInfo(cached).absolutePath());
            QFile f(cached);
            if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
                f.write(body);
        });
    }
}

QString StoryMusic::cachePathForUrl(const QString &url) const
{
    if (m_dataDir.isEmpty() || url.isEmpty())
        return {};
    const QString name = QFileInfo(QUrl(url).path()).fileName();
    if (name.isEmpty())
        return {};
    return m_dataDir + QStringLiteral("/music/cache/") + name;
}

void StoryMusic::ingestAssStory(const QString &storyTxt, const QStringList &scriptKeys)
{
    if (storyTxt.isEmpty())
        return;
    bool missing = false;
    for (const QString &k : scriptKeys) {
        if (urlFor(k).isEmpty()) {
            missing = true;
            break;
        }
    }
    if (!missing)
        return;

    const QString url = QStringLiteral("https://image-1258734717.cos.ap-beijing.myqcloud.com/ASSD/zh_CN/")
                        + storyTxt + QStringLiteral(".json");
    QNetworkRequest req;
    req.setUrl(QUrl(url));
    req.setRawHeader("User-Agent", "ArknightsTerraArchive/0.1 (personal story viewer)");
    QNetworkReply *rep = m_net->get(req);
    connect(rep, &QNetworkReply::finished, this, [this, rep, scriptKeys]() {
        const QByteArray body = rep->readAll();
        const int code = rep->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        rep->deleteLater();
        if (code >= 400 || body.isEmpty())
            return;
        const QJsonObject root = QJsonDocument::fromJson(body).object();
        const QJsonArray lines = root.value(QStringLiteral("lines")).toArray();
        QStringList assUrls;
        for (const QJsonValue &v : lines) {
            const QJsonObject o = v.toObject();
            if (o.value(QStringLiteral("type")).toString() != QLatin1String("playmusic"))
                continue;
            const QString u = o.value(QStringLiteral("key")).toString();
            if (u.startsWith(QLatin1String("http")))
                assUrls.push_back(u);
        }
        int paired = 0;
        for (int i = 0; i < scriptKeys.size() && i < assUrls.size(); ++i) {
            const QString k = normalizeKey(scriptKeys.at(i));
            if (k.isEmpty() || !urlFor(k).isEmpty())
                continue;
            bindUrl(k, assUrls.at(i));
            ++paired;
        }
        // Also bind by filename stem when the official key matches the mp3 name.
        for (const QString &u : assUrls) {
            const QString stem = QFileInfo(QUrl(u).path()).completeBaseName();
            if (stem.isEmpty())
                continue;
            if (m_urls.contains(stem) == false)
                bindUrl(stem, u);
            if (stem.startsWith(QLatin1String("m_dia_")) && !m_urls.contains(stem.mid(6)))
                bindUrl(stem.mid(6), u);
            if (stem.startsWith(QLatin1String("m_avg_")) && !m_urls.contains(stem) && !m_urls.contains(stem.mid(6)))
                bindUrl(stem, u);
        }
        if (paired > 0 || !m_overrides.isEmpty())
            saveOverrides();
        if (m_wantPlaying && urlFor(m_wantKey).isEmpty() == false && m_activeUrl.isEmpty())
            apply(true, m_wantKey, m_wantIntro, m_wantVolume);
        emit statusChanged();
    });
}

QString StoryMusic::debugReport() const
{
    QString state = QStringLiteral("stopped");
    if (m_player) {
        switch (m_player->playbackState()) {
        case QMediaPlayer::PlayingState: state = QStringLiteral("playing"); break;
        case QMediaPlayer::PausedState: state = QStringLiteral("paused"); break;
        default: state = QStringLiteral("stopped"); break;
        }
    }
    QString media = QStringLiteral("unknown");
    if (m_player) {
        switch (m_player->mediaStatus()) {
        case QMediaPlayer::NoMedia: media = QStringLiteral("no-media"); break;
        case QMediaPlayer::LoadingMedia: media = QStringLiteral("loading"); break;
        case QMediaPlayer::LoadedMedia: media = QStringLiteral("loaded"); break;
        case QMediaPlayer::StalledMedia: media = QStringLiteral("stalled"); break;
        case QMediaPlayer::BufferingMedia: media = QStringLiteral("buffering"); break;
        case QMediaPlayer::BufferedMedia: media = QStringLiteral("buffered"); break;
        case QMediaPlayer::EndOfMedia: media = QStringLiteral("end"); break;
        case QMediaPlayer::InvalidMedia: media = QStringLiteral("invalid"); break;
        default: break;
        }
    }
    const QString err = m_player ? m_player->errorString() : QString();
    QString r;
    r += QStringLiteral("enabled=%1\n").arg(m_enabled ? QStringLiteral("true") : QStringLiteral("false"));
    r += QStringLiteral("wantPlaying=%1\n").arg(m_wantPlaying ? QStringLiteral("true") : QStringLiteral("false"));
    r += QStringLiteral("key=%1\n").arg(m_wantKey);
    r += QStringLiteral("intro=%1\n").arg(m_wantIntro);
    r += QStringLiteral("volume=%1\n").arg(QString::number(m_wantVolume, 'f', 3));
    r += QStringLiteral("url=%1\n").arg(m_activeUrl);
    r += QStringLiteral("source=%1\n").arg(m_lastSource);
    r += QStringLiteral("playback=%1\n").arg(state);
    r += QStringLiteral("media=%1\n").arg(media);
    r += QStringLiteral("error=%1\n").arg(m_lastError);
    r += QStringLiteral("playerError=%1\n").arg(err);
    r += QStringLiteral("mappedKeys=%1\n").arg(m_urls.size());
    return r;
}

QString StoryMusic::pillTip() const
{
    if (!m_enabled)
        return QStringLiteral("已静音。再次点击可恢复当前剧情对应的 BGM（与 ASS / PRTS 同源）。");
    if (!m_wantPlaying)
        return QStringLiteral("当前句无 BGM（StopMusic 或尚未到 PlayMusic）。曲目来自官方脚本，地址与 ASS 相同。");
    if (m_activeUrl.isEmpty())
        return QStringLiteral("未解析到当前 key 的地址，已静音占位。key：") + m_wantKey;
    return QStringLiteral("正在按脚本位置播放：") + m_wantKey + QStringLiteral("\n") + m_activeUrl
           + QStringLiteral("\n来源：PRTS / ASS 同款官方 Hypergryph·塞壬唱片 BGM。点击可静音。");
}
