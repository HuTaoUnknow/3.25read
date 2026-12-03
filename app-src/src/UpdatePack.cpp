#include "UpdatePack.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStringList>

QString UpdatePack::firstExisting(const QStringList &paths)
{
    for (const QString &p : paths) {
        if (!p.isEmpty() && QFile::exists(p))
            return p;
    }
    return {};
}

QString UpdatePack::findRoot(const QString &extractedOrDir)
{
    QDir dir(extractedOrDir);
    const auto subs = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    QStringList candidates;
    candidates << extractedOrDir;
    for (const QFileInfo &fi : subs)
        candidates << fi.absoluteFilePath();
    for (const QString &root : candidates) {
        if (QFile::exists(root + QStringLiteral("/data/stories/manifest.json"))
            || QFile::exists(root + QStringLiteral("/stories/manifest.json"))
            || QFile::exists(root + QStringLiteral("/data/timeline.json"))
            || QFile::exists(root + QStringLiteral("/timeline_additions.json"))
            || QFile::exists(root + QStringLiteral("/data/timeline_additions.json"))
            || QFile::exists(root + QStringLiteral("/data/music/key_map.json"))
            || QFile::exists(root + QStringLiteral("/data/operators_additions.json")))
            return root;
    }
    return subs.size() == 1 ? subs.first().absoluteFilePath() : extractedOrDir;
}

UpdatePack UpdatePack::fromDirectory(const QString &extractedOrDir)
{
    UpdatePack pack;
    if (extractedOrDir.isEmpty() || !QDir(extractedOrDir).exists()) {
        pack.m_error = QStringLiteral("找不到更新包目录。");
        pack.m_valid = false;
        return pack;
    }
    pack.m_root = findRoot(extractedOrDir);
    const QString r = pack.m_root;
    const QString storiesA = r + QStringLiteral("/data/stories");
    const QString storiesB = r + QStringLiteral("/stories");
    if (QDir(storiesA).exists())
        pack.m_storiesDir = storiesA;
    else if (QDir(storiesB).exists())
        pack.m_storiesDir = storiesB;

    pack.m_timelinePath = firstExisting({
        r + QStringLiteral("/data/timeline_additions.json"),
        r + QStringLiteral("/timeline_additions.json"),
        r + QStringLiteral("/data/timeline.json")
    });
    pack.m_operatorsPath = firstExisting({
        r + QStringLiteral("/data/operators_additions.json"),
        r + QStringLiteral("/operators_additions.json")
    });
    pack.m_professionsPath = firstExisting({
        r + QStringLiteral("/data/unofficial/operator_professions_additions.json"),
        r + QStringLiteral("/unofficial/operator_professions_additions.json")
    });
    pack.m_clientVersionPath = firstExisting({
        r + QStringLiteral("/data/client_version.json"),
        r + QStringLiteral("/client_version.json")
    });
    pack.m_musicKeyMapPath = firstExisting({
        r + QStringLiteral("/data/music/key_map_additions.json"),
        r + QStringLiteral("/data/music/key_map.json"),
        r + QStringLiteral("/music/key_map_additions.json"),
        r + QStringLiteral("/music/key_map.json")
    });
    pack.m_storyVariablesPath = firstExisting({
        r + QStringLiteral("/data/music/story_variables.json"),
        r + QStringLiteral("/data/story_variables.json"),
        r + QStringLiteral("/story_variables.json")
    });

    pack.m_valid = pack.validate(&pack.m_error);
    return pack;
}

bool UpdatePack::validate(QString *error) const
{
    if (hasStories() || hasTimeline() || hasOperators() || hasProfessions()
        || hasMusicMap() || hasStoryVariables()) {
        return true;
    }
    if (error)
        *error = QStringLiteral("仓库里没有找到可合并的剧情或资料数据（缺少 stories、timeline、干员或音乐对照）。本地资料库未改动。");
    return false;
}
