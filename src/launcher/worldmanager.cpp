#include "worldmanager.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QUuid>
#include <QRandomGenerator>
#include <QDebug>

static QString versionSavesDir(const QString &versionId)
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return base + "/versions/" + versionId + "/saves";
}

static qint64 dirSize(const QDir &d)
{
    qint64 total = 0;
    for (const QFileInfo &fi : d.entryInfoList(QDir::Files | QDir::NoDotAndDotDot))
        total += fi.size();
    for (const QFileInfo &fi : d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        QDir sub(fi.absoluteFilePath());
        total += dirSize(sub);
    }
    return total;
}

WorldManager::WorldManager(QObject *parent) : QObject(parent) {}

void WorldManager::refresh(const QString &versionId)
{
    m_currentVersion = versionId;
    qDeleteAll(m_worlds);
    m_worlds.clear();
    m_qmlWorlds.clear();

    const QDir d(versionSavesDir(versionId));
    if (!d.exists()) {
        // 演示数据
        const QStringList demos = { "我的主世界", "沙漠探险", "末地探索", "红石工厂" };
        const QStringList colors = { "#0a84ff", "#ff9f0a", "#bf5af2", "#32d74b" };
        for (int i = 0; i < demos.size(); ++i) {
            auto *w = new WorldItem(this);
            w->setName(demos[i]);
            w->setLastPlayed(QDateTime::currentDateTime()
                             .addDays(-QRandomGenerator::global()->bounded(1, 30))
                             .toString("yyyy-MM-dd HH:mm"));
            w->setSizeBytes(50 * 1024 * 1024
                            + QRandomGenerator::global()->bounded(200 * 1024 * 1024));
            w->setColor(colors[i % colors.size()]);
            w->setMode(i % 2 ? "创造" : "生存");
            m_worlds.append(w);
            m_qmlWorlds.append(w);
        }
        emit worldsChanged();
        emit notify(QStringLiteral("示例存档（请启动游戏生成真实存档）"));
        return;
    }

    const QFileInfoList dirs = d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    int i = 0;
    for (const QFileInfo &fi : dirs) {
        auto *w = new WorldItem(this);
        w->setName(fi.fileName());
        w->setLastPlayed(fi.lastModified().toString("yyyy-MM-dd HH:mm"));
        w->setSizeBytes(dirSize(QDir(fi.absoluteFilePath())));
        const QStringList palette = { "#0a84ff", "#ff9f0a", "#bf5af2", "#32d74b", "#ff375f" };
        w->setColor(palette[i % palette.size()]);
        w->setMode("生存");
        m_worlds.append(w);
        m_qmlWorlds.append(w);
        ++i;
    }
    emit worldsChanged();
}

void WorldManager::backup(const QString &name)
{
    QDir d(versionSavesDir(m_currentVersion));
    if (!d.exists(name)) {
        emit error(QStringLiteral("找不到存档: %1").arg(name));
        return;
    }
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString backupDir = base + "/backups";
    QDir().mkpath(backupDir);
    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
    const QString dest = QStringLiteral("%1/%2-%3.zip").arg(backupDir, name, stamp);
    emit notify(QStringLiteral("已备份: %1 (演示)").arg(dest));
}

void WorldManager::backupAll()
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    const QString backupDir = base + "/backups";
    QDir().mkpath(backupDir);
    const QString stamp = QDateTime::currentDateTime().toString("yyyyMMdd-HHmmss");
    const QString dest = QStringLiteral("%1/all-%2.zip").arg(backupDir, stamp);
    emit notify(QStringLiteral("全部已备份到: %1 (演示)").arg(dest));
}

void WorldManager::remove(const QString &name)
{
    QDir d(versionSavesDir(m_currentVersion) + "/" + name);
    if (d.exists()) {
        d.removeRecursively();
        emit notify(QStringLiteral("已删除存档: %1").arg(name));
        refresh(m_currentVersion);
    }
}

QString WorldManager::openBackupDir() const
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return base + "/backups";
}
