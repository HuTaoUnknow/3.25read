#include "StoryLibrary.h"
#include "DataStore.h"
#include "StoryUpdate.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QProcess>
#include <QSaveFile>
#include <QSet>
#include <QStandardPaths>
#include <QTimeZone>
#include <QUrl>
#include <QRegularExpression>
#include <QStringList>
#include <QUrlQuery>

const char *StoryLibrary::kOwner = "HuTaoUnknow";
const char *StoryLibrary::kRepo = "3.25read";

StoryLibrary::StoryLibrary(DataStore *store, QObject *parent)
    : QObject(parent)
    , m_store(store)
    , m_nam(new QNetworkAccessManager(this))
    , m_lastUpdate(QStringLiteral("尚未从仓库拉取"))
{
    const QString app = QCoreApplication::applicationDirPath();
    m_overlayDir = app + QStringLiteral("/user");
    QDir().mkpath(m_overlayDir);
    loadState();
    m_localVersion = resolveArknightsClientVersion();
}

QString StoryLibrary::sourceSlug() const
{
    return QStringLiteral("%1/%2").arg(QLatin1String(kOwner), QLatin1String(kRepo));
}

QString StoryLibrary::sourceUrl() const
{
    return QStringLiteral("https://github.com/%1").arg(sourceSlug());
}

QString StoryLibrary::localVersionText() const
{
    const QString fromTables = resolveArknightsClientVersion();
    if (!fromTables.isEmpty())
        return fromTables;
    return m_localVersion;
}

QString StoryLibrary::lastUpdateText() const
{
    return m_lastUpdate.isEmpty() ? QStringLiteral("尚未从仓库拉取") : m_lastUpdate;
}

bool StoryLibrary::hasOverlayStories() const
{
    return QFile::exists(overlayStoriesDir() + QStringLiteral("/manifest.json"));
}

QString StoryLibrary::overlayStoriesDir() const
{
    return m_overlayDir + QStringLiteral("/data/stories");
}

QString StoryLibrary::statePath() const
{
    return m_overlayDir + QStringLiteral("/story_library.json");
}

void StoryLibrary::loadState()
{
    QFile f(statePath());
    if (!f.open(QIODevice::ReadOnly))
        return;
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    const QString last = o.value(QStringLiteral("last_pull_at")).toString();
    if (!last.isEmpty())
        m_lastUpdate = last;
    m_lastCommitSha = o.value(QStringLiteral("last_commit")).toString();
    // 界面版本只显示明日方舟客户端号，忽略旧状态里的「随应用分发」或提交短 SHA。
}

void StoryLibrary::saveState()
{
    QDir().mkpath(m_overlayDir);
    QJsonObject o;
    o.insert(QStringLiteral("source"), sourceSlug());
    o.insert(QStringLiteral("source_url"), sourceUrl());
    o.insert(QStringLiteral("local_version"), m_localVersion);
    o.insert(QStringLiteral("last_pull_at"), m_lastUpdate);
    o.insert(QStringLiteral("last_commit"), m_lastCommitSha);
    QSaveFile f(statePath());
    if (!f.open(QIODevice::WriteOnly))
        return;
    f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    f.commit();
}

void StoryLibrary::report(int percent, const QString &statusText)
{
    emit pullProgress(qBound(0, percent, 100), statusText);
}

void StoryLibrary::finish(bool ok, const QString &message)
{
    if (m_reply) {
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    m_step = Step::Idle;
    m_pulling = false;
    emit pullFinished(ok, message);
}

void StoryLibrary::pullNewStories()
{
    if (m_pulling)
        return;
    m_lastImportSummary.clear();
    m_pulling = true;
    m_defaultBranch.clear();
    m_step = Step::Repo;
    report(6, QStringLiteral("正在连接 GitHub…"));
    get(QUrl(QStringLiteral("https://api.github.com/repos/%1").arg(sourceSlug())), Step::Repo);
}

void StoryLibrary::get(const QUrl &url, Step step)
{
    m_step = step;
    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "TerraArchive/0.1 (HuTaoUnknow; +https://github.com/HuTaoUnknow/3.25read)");
    req.setRawHeader("Accept", "application/vnd.github+json");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    req.setTransferTimeout(30000);
    if (m_reply) {
        m_reply->disconnect(this);
        m_reply->deleteLater();
        m_reply = nullptr;
    }
    m_reply = m_nam->get(req);
    connect(m_reply, &QNetworkReply::downloadProgress, this, [this](qint64 rec, qint64 tot) {
        if (m_step != Step::Zipball || tot <= 0)
            return;
        const int pct = 40 + int(qMin(45.0, rec * 45.0 / tot));
        report(pct, QStringLiteral("正在下载剧情数据包…"));
    });
    connect(m_reply, &QNetworkReply::finished, this, &StoryLibrary::onReply);
}

void StoryLibrary::onReply()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    const QByteArray body = reply->readAll();
    const QNetworkReply::NetworkError err = reply->error();
    const Step step = m_step;
    reply->deleteLater();
    if (m_reply == reply)
        m_reply = nullptr;

    if (err != QNetworkReply::NoError && status == 0) {
        finish(false, QStringLiteral("无法连接到 GitHub，请检查网络后重试。本地剧情库未改动。"));
        return;
    }
    if (status == 403) {
        finish(false, QStringLiteral("GitHub 暂时拒绝了请求（可能已达访问上限）。请稍后再试。本地剧情库未改动。"));
        return;
    }

    switch (step) {
    case Step::Repo:
        handleRepo(status, body);
        break;
    case Step::Commits:
        handleCommits(status, body);
        break;
    case Step::Zipball:
        handleZipball(status, body);
        break;
    default:
        finish(false, QStringLiteral("拉取已中断。本地剧情库未改动。"));
        break;
    }
}

void StoryLibrary::handleRepo(int status, const QByteArray &body)
{
    if (status == 404) {
        finish(false, QStringLiteral("找不到公开仓库 HuTaoUnknow/3.25read。本地剧情库未改动。"));
        return;
    }
    if (status != 200) {
        finish(false, QStringLiteral("查询仓库信息失败（HTTP %1）。本地剧情库未改动。").arg(status));
        return;
    }
    const QJsonObject o = QJsonDocument::fromJson(body).object();
    m_defaultBranch = o.value(QStringLiteral("default_branch")).toString();
    if (m_defaultBranch.isEmpty())
        m_defaultBranch = QStringLiteral("main");
    report(18, QStringLiteral("正在检查仓库是否有提交…"));
    get(QUrl(QStringLiteral("https://api.github.com/repos/%1/commits?per_page=1").arg(sourceSlug())),
        Step::Commits);
}

void StoryLibrary::handleCommits(int status, const QByteArray &body)
{
    const QJsonDocument doc = QJsonDocument::fromJson(body);
    const QString message = doc.isObject() ? doc.object().value(QStringLiteral("message")).toString()
                                           : QString();
    const bool emptyRepo = (status == 409)
                           || message.contains(QStringLiteral("empty"), Qt::CaseInsensitive)
                           || message.contains(QStringLiteral("Git Repository is empty"), Qt::CaseInsensitive)
                           || (status == 200 && doc.isArray() && doc.array().isEmpty())
                           || (status == 404 && message.contains(QStringLiteral("empty"), Qt::CaseInsensitive));
    if (emptyRepo) {
        finish(false, QStringLiteral("仓库目前还没有提交，没有可拉取的新剧情。本地剧情库未改动。"));
        return;
    }
    if (status != 200 || !doc.isArray() || doc.array().isEmpty()) {
        if (status == 0) {
            finish(false, QStringLiteral("无法连接到 GitHub，请检查网络后重试。本地剧情库未改动。"));
            return;
        }
        finish(false, QStringLiteral("无法读取仓库提交记录（HTTP %1）。本地剧情库未改动。").arg(status));
        return;
    }
    const QJsonObject first = doc.array().at(0).toObject();
    m_lastCommitSha = first.value(QStringLiteral("sha")).toString();
    report(32, QStringLiteral("正在下载并合并剧情数据…"));
    const QString url = QStringLiteral("https://api.github.com/repos/%1/zipball/%2")
                            .arg(sourceSlug(), m_defaultBranch);
    get(QUrl(url), Step::Zipball);
}

void StoryLibrary::handleZipball(int status, const QByteArray &body)
{
    if (status == 404) {
        finish(false, QStringLiteral("仓库目前还没有可下载的内容。本地剧情库未改动。"));
        return;
    }
    if (status != 200 || body.isEmpty()) {
        finish(false, QStringLiteral("下载剧情数据包失败（HTTP %1）。本地剧情库未改动。").arg(status));
        return;
    }
    const QString tmpRoot = m_overlayDir + QStringLiteral("/tmp");
    QDir(tmpRoot).removeRecursively();
    QDir().mkpath(tmpRoot);
    const QString zipPath = tmpRoot + QStringLiteral("/pack.zip");
    {
        QSaveFile f(zipPath);
        if (!f.open(QIODevice::WriteOnly) || f.write(body) < 0 || !f.commit()) {
            finish(false, QStringLiteral("无法保存下载的数据包。本地剧情库未改动。"));
            return;
        }
    }
    report(88, QStringLiteral("正在合并到本地剧情库…"));
    QString error;
    if (!applyArchive(zipPath, &error)) {
        QDir(tmpRoot).removeRecursively();
        finish(false, error.isEmpty()
                           ? QStringLiteral("合并剧情数据失败。本地剧情库未改动。")
                           : error);
        return;
    }
    QDir(tmpRoot).removeRecursively();

    QTimeZone shanghai(QByteArrayLiteral("Asia/Shanghai"));
    if (!shanghai.isValid())
        shanghai = QTimeZone(8 * 3600);
    const QDateTime now = QDateTime::currentDateTime().toTimeZone(shanghai);
    m_lastUpdate = now.toString(QStringLiteral("yyyy-MM-dd HH:mm"));
    const QString fromTables = resolveArknightsClientVersion();
    if (!fromTables.isEmpty())
        m_localVersion = fromTables;
    saveState();

    if (m_store) {
        m_store->setStoryOverlayDir(m_overlayDir + QStringLiteral("/data"));
        if (!m_store->load()) {
            finish(false, QStringLiteral("新剧情已保存，但重新加载本地目录失败：")
                              + m_store->lastError()
                              + QStringLiteral(" 已有剧情仍保留。"));
            return;
        }
    }
    emit libraryChanged();
    QString msg = QStringLiteral("已从仓库拉取新剧情。");
    if (!m_lastImportSummary.isEmpty())
        msg += QLatin1Char(' ') + m_lastImportSummary;
    finish(true, msg);
}

bool StoryLibrary::applyArchive(const QString &zipPath, QString *error)
{
    const QString dest = QFileInfo(zipPath).absolutePath() + QStringLiteral("/extracted");
    QDir().mkpath(dest);
    if (!extractZip(zipPath, dest, error))
        return false;
    return mergeExtractedTree(dest, error);
}

bool StoryLibrary::extractZip(const QString &zipPath, const QString &dest, QString *error)
{
    QProcess p;
    p.setProgram(QStringLiteral("tar"));
    p.setArguments({QStringLiteral("-xf"), zipPath, QStringLiteral("-C"), dest});
    p.start();
    if (p.waitForStarted(5000) && p.waitForFinished(60000) && p.exitCode() == 0)
        return true;

    // Windows PowerShell fallback (no $ in the script body passed here).
    QProcess ps;
    ps.setProgram(QStringLiteral("powershell"));
    ps.setArguments({
        QStringLiteral("-NoProfile"),
        QStringLiteral("-Command"),
        QStringLiteral("Expand-Archive -LiteralPath '%1' -DestinationPath '%2' -Force")
            .arg(zipPath, dest)
    });
    ps.start();
    if (ps.waitForStarted(5000) && ps.waitForFinished(60000) && ps.exitCode() == 0)
        return true;

    if (error) {
        *error = QStringLiteral("无法解压仓库数据包。本地剧情库未改动。");
    }
    return false;
}

bool StoryLibrary::mergeExtractedTree(const QString &root, QString *error)
{
    StoryUpdate update(m_store, m_overlayDir);
    if (m_store && !m_store->dataDirectory().isEmpty())
        update.setBundledDataDir(m_store->dataDirectory());
    else
        update.setBundledDataDir(QCoreApplication::applicationDirPath() + QStringLiteral("/data"));
    if (!update.importExtractedTree(root, error)) {
        m_lastImportSummary.clear();
        return false;
    }
    m_lastImportSummary = update.report().summaryZh();
    return true;
}


bool StoryLibrary::importLocalPack(const QString &packOrExtracted, QString *error)
{
    if (m_pulling)
        return false;
    StoryUpdate update(m_store, m_overlayDir);
    if (m_store && !m_store->dataDirectory().isEmpty())
        update.setBundledDataDir(m_store->dataDirectory());
    else
        update.setBundledDataDir(QCoreApplication::applicationDirPath() + QStringLiteral("/data"));
    if (!update.importDirectory(packOrExtracted, error)) {
        m_lastImportSummary.clear();
        return false;
    }
    m_lastImportSummary = update.report().summaryZh();
    if (m_store) {
        m_store->setStoryOverlayDir(m_overlayDir + QStringLiteral("/data"));
        if (!m_store->load()) {
            if (error) {
                *error = QStringLiteral("资料已保存，但重新加载本地目录失败：")
                         + m_store->lastError()
                         + QStringLiteral(" 已有内容仍保留。");
            }
            return false;
        }
    }
    emit libraryChanged();
    return true;
}

static bool isClientVersionText(const QString &raw)
{
    const QString s = raw.trimmed();
    static const QRegularExpression re(QStringLiteral(R"(^(?:明日方舟\s*)?\d+\.\d+\.\d+\s*$)"));
    return re.match(s).hasMatch();
}

bool StoryLibrary::looksLikeClientVersion(const QString &raw)
{
    return isClientVersionText(raw);
}

QString StoryLibrary::formatArknightsVersion(const QString &raw)
{
    QString s = raw.trimmed();
    if (s.startsWith(QStringLiteral("明日方舟")))
        s = s.mid(QStringLiteral("明日方舟").size()).trimmed();
    if (!isClientVersionText(s))
        return {};
    return QStringLiteral("明日方舟 %1").arg(s);
}

static QString clientFieldInObject(const QJsonObject &o)
{
    const QStringList keys = {
        QStringLiteral("client"),
        QStringLiteral("clientVersion"),
        QStringLiteral("client_version"),
        QStringLiteral("Client")
    };
    for (const QString &k : keys) {
        const QString v = o.value(k).toString().trimmed();
        if (!v.isEmpty() && isClientVersionText(v))
            return v;
    }
    return {};
}

static QString extractClientVersionFromJson(const QJsonObject &root)
{
    QString v = clientFieldInObject(root);
    if (!v.isEmpty())
        return v;
    const QJsonObject meta = root.value(QStringLiteral("meta")).toObject();
    v = clientFieldInObject(meta);
    if (!v.isEmpty())
        return v;
    const QJsonObject primary = meta.value(QStringLiteral("primary_source")).toObject();
    v = clientFieldInObject(primary);
    if (!v.isEmpty())
        return v;
    const QJsonObject sources = root.value(QStringLiteral("sources")).toObject();
    v = clientFieldInObject(sources);
    if (!v.isEmpty())
        return v;
    const QJsonObject text = sources.value(QStringLiteral("text")).toObject();
    return clientFieldInObject(text);
}

static QString readClientVersionFromFile(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return {};
    const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
    if (o.isEmpty())
        return {};
    return extractClientVersionFromJson(o);
}

QString StoryLibrary::resolveArknightsClientVersion() const
{
    // Prefer a pulled overlay so a newer pack can update the displayed game version.
    QStringList dirs;
    if (!m_overlayDir.isEmpty())
        dirs << (m_overlayDir + QStringLiteral("/data"));
    if (m_store && !m_store->dataDirectory().isEmpty())
        dirs << m_store->dataDirectory();
    const QString app = QCoreApplication::applicationDirPath();
    dirs << (app + QStringLiteral("/data"));

    QStringList uniqueDirs;
    for (const QString &d : dirs) {
        if (!d.isEmpty() && !uniqueDirs.contains(d))
            uniqueDirs << d;
    }

    const QStringList rels = {
        QStringLiteral("client_version.json"),
        QStringLiteral("unofficial/operator_professions.json"),
        QStringLiteral("unofficial/operator_talents_modules.json"),
        QStringLiteral("stories/manifest.json")
    };

    for (const QString &dir : uniqueDirs) {
        for (const QString &rel : rels) {
            const QString raw = readClientVersionFromFile(dir + QLatin1Char('/') + rel);
            const QString formatted = formatArknightsVersion(raw);
            if (!formatted.isEmpty())
                return formatted;
        }
    }
    return {};
}
