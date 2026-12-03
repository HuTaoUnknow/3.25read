#pragma once

#include <QString>

// 一份增量更新包在磁盘上的描述。
// 覆盖一次国服/资料更新会碰到的：剧情正文与时间线、背景/CG/立牌、
// 音乐对照、干员公开资料与职业分支、clientVersion。
class UpdatePack
{
public:
    // 从解压目录或已经整理好的包根目录读取。自动识别 GitHub zipball 多出的一层文件夹。
    static QString findRoot(const QString &extractedOrDir);
    static UpdatePack fromDirectory(const QString &extractedOrDir);

    bool isValid() const { return m_valid; }
    QString errorString() const { return m_error; }
    QString root() const { return m_root; }

    QString storiesDir() const { return m_storiesDir; }
    QString timelineAdditionsPath() const { return m_timelinePath; }
    QString operatorsAdditionsPath() const { return m_operatorsPath; }
    QString professionsAdditionsPath() const { return m_professionsPath; }
    QString clientVersionPath() const { return m_clientVersionPath; }
    QString musicKeyMapPath() const { return m_musicKeyMapPath; }
    QString storyVariablesPath() const { return m_storyVariablesPath; }

    bool hasStories() const { return !m_storiesDir.isEmpty(); }
    bool hasTimeline() const { return !m_timelinePath.isEmpty(); }
    bool hasOperators() const { return !m_operatorsPath.isEmpty(); }
    bool hasProfessions() const { return !m_professionsPath.isEmpty(); }
    bool hasClientVersion() const { return !m_clientVersionPath.isEmpty(); }
    bool hasMusicMap() const { return !m_musicKeyMapPath.isEmpty(); }
    bool hasStoryVariables() const { return !m_storyVariablesPath.isEmpty(); }

    // 至少要有剧情目录或时间线条目，否则不算可导入的更新包。
    bool validate(QString *error) const;

private:
    static QString firstExisting(const QStringList &paths);

    QString m_root;
    QString m_storiesDir;
    QString m_timelinePath;
    QString m_operatorsPath;
    QString m_professionsPath;
    QString m_clientVersionPath;
    QString m_musicKeyMapPath;
    QString m_storyVariablesPath;
    QString m_error;
    bool m_valid = false;
};
