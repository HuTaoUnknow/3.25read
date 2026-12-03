#pragma once

#include <QObject>
#include <QString>

class DataStore;
class QNetworkAccessManager;
class QNetworkReply;

// 剧情库的获取、更新与添加入口。本地打包剧情与从公开仓库拉取的更新分开存放，
// 拉取失败或仓库为空时不会改动、删除已有剧情。
class StoryLibrary : public QObject
{
    Q_OBJECT
public:
    static const char *kOwner;
    static const char *kRepo;

    explicit StoryLibrary(DataStore *store, QObject *parent = nullptr);

    QString sourceSlug() const;
    QString sourceUrl() const;
    QString overlayDir() const { return m_overlayDir; }
    QString localVersionText() const;
    QString lastUpdateText() const;
    bool isPulling() const { return m_pulling; }
    bool hasOverlayStories() const;
    QString lastImportSummary() const { return m_lastImportSummary; }

    void pullNewStories();
    // 从本地目录导入更新包，与拉取新剧情走同一套读包/校验/合并/报告路径。
    bool importLocalPack(const QString &packOrExtracted, QString *error = nullptr);

signals:
    void pullProgress(int percent, const QString &statusText);
    void pullFinished(bool ok, const QString &message);
    void libraryChanged();

private:
    enum class Step { Idle, Repo, Commits, Zipball, Apply };

    void loadState();
    void saveState();
    void finish(bool ok, const QString &message);
    void report(int percent, const QString &statusText);
    void get(const QUrl &url, Step step);
    void onReply();
    void handleRepo(int status, const QByteArray &body);
    void handleCommits(int status, const QByteArray &body);
    void handleZipball(int status, const QByteArray &body);
    bool applyArchive(const QString &zipPath, QString *error);
    bool extractZip(const QString &zipPath, const QString &dest, QString *error);
    bool mergeExtractedTree(const QString &root, QString *error);
    QString overlayStoriesDir() const;
    QString statePath() const;
    QString resolveArknightsClientVersion() const;
    static QString formatArknightsVersion(const QString &raw);
    static bool looksLikeClientVersion(const QString &raw);

    DataStore *m_store = nullptr;
    QNetworkAccessManager *m_nam = nullptr;
    QNetworkReply *m_reply = nullptr;
    Step m_step = Step::Idle;
    bool m_pulling = false;
    QString m_overlayDir;
    QString m_localVersion;
    QString m_lastUpdate;
    QString m_defaultBranch;
    QString m_lastCommitSha;
    QString m_lastImportSummary;
};

