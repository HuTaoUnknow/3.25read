#pragma once

#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>

class QAudioOutput;
class QMediaPlayer;
class QNetworkAccessManager;
class QNetworkReply;

// Resolves official AVG PlayMusic $keys to the same PRTS MP3 URLs ASS uses,
// and plays the track that belongs to the current script position.
class StoryMusic : public QObject
{
    Q_OBJECT
public:
    explicit StoryMusic(QObject *parent = nullptr);

    void setDataDir(const QString &dataDir);
    void setOverlayDir(const QString &overlayDir);
    void reloadMaps();
    void setEnabled(bool on);
    bool isEnabled() const { return m_enabled; }

    // Apply the music state of the beat now on screen.
    void apply(bool playing, const QString &key, const QString &intro, qreal volume);
    void stop();

    // Fetch ASS chapter JSON to fill any keys missing from the local map.
    void ingestAssStory(const QString &storyTxt, const QStringList &scriptKeys);

    QString urlFor(const QString &key) const;
    int mappedKeyCount() const { return m_urls.size(); }
    QString debugReport() const;
    QString pillTip() const;

signals:
    void statusChanged();

private:
    void loadMaps();
    void saveOverrides();
    void playUrl(const QString &url, qreal volume);
    void bindUrl(const QString &key, const QString &url);
    QString cachePathForUrl(const QString &url) const;
    static QString normalizeKey(QString key);
    static QString urlFromBankPath(const QString &path);

    QString m_dataDir;
    QString m_overlayDir;
    QHash<QString, QString> m_urls;      // key -> http(s) url
    QHash<QString, QString> m_overrides; // harvested from ASS
    QNetworkAccessManager *m_net = nullptr;
    QMediaPlayer *m_player = nullptr;
    QAudioOutput *m_audio = nullptr;

    bool m_enabled = true;
    bool m_wantPlaying = false;
    QString m_wantKey;
    QString m_wantIntro;
    qreal m_wantVolume = 0.4;
    QString m_activeKey;
    QString m_activeUrl;
    QString m_lastError;
    QString m_lastSource; // cache / stream / none
};
