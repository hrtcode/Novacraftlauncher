#include "instancemanager.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QSettings>
#include <QDateTime>
#include <QDebug>

InstanceManager::InstanceManager(QObject *parent) : QObject(parent)
{
    QDir().mkpath(rootDir());
    QDir(rootDir()).mkpath("default");
    // 初始化 default 实例的 launcher_profiles.json
    refresh();
    QSettings s("NovaCraft", "NovaCraftLauncher");
    m_current = s.value("currentInstance", "default").toString();
    if (m_current.isEmpty()) m_current = "default";
}

QString InstanceManager::rootDir() const
{
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation))
            .filePath("instances");
}

QString InstanceManager::instancesRoot() const { return rootDir(); }

QString InstanceManager::instancePath(const QString &name) const
{
    return QDir(rootDir()).filePath(name);
}

void InstanceManager::refresh()
{
    qDeleteAll(m_items); m_items.clear(); m_qml.clear();
    m_dirs.clear();
    QDir d(rootDir());
    const QFileInfoList list = d.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo &fi : list) {
        const QString name = fi.fileName();
        const QString metaPath = QDir(fi.absoluteFilePath()).filePath("instance.json");
        auto *info = new InstanceInfo;
        info->m_name = name;
        info->m_path = fi.absoluteFilePath();
        info->m_created = fi.lastModified();
        if (QFile::exists(metaPath)) {
            QFile f(metaPath);
            if (!f.open(QIODevice::ReadOnly)) return;  // skip this instance if meta unreadable
            const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
            info->m_gameVersion = o.value("gameVersion").toString("1.20.4");
            info->m_loader = o.value("loader").toString("vanilla");
        }
        m_items.append(info);
        m_qml.append(info);
        m_dirs << name;
    }
    emit instancesChanged();
    emit instanceDirsChanged();
}

bool InstanceManager::createInstance(const QString &name, const QString &gameVersion, const QString &loader)
{
    if (name.isEmpty()) { emit error("实例名不能为空"); return false; }
    const QString path = instancePath(name);
    if (QDir(path).exists()) { emit error("实例已存在"); return false; }
    QDir().mkpath(path);
    QDir(path).mkpath("mods");
    QDir(path).mkpath("resourcepacks");
    QDir(path).mkpath("shaderpacks");
    QDir(path).mkpath("saves");
    QDir(path).mkpath("screenshots");
    QFile f(QDir(path).filePath("instance.json"));
    if (f.open(QIODevice::WriteOnly)) {
        QJsonObject o;
        o["name"] = name;
        o["gameVersion"] = gameVersion;
        o["loader"] = loader;
        o["created"] = QDateTime::currentDateTime().toString(Qt::ISODate);
        f.write(QJsonDocument(o).toJson(QJsonDocument::Indented));
    }
    refresh();
    emit notify(QStringLiteral("已创建实例 %1").arg(name));
    return true;
}

bool InstanceManager::deleteInstance(const QString &name)
{
    if (name == "default") { emit error("不能删除默认实例"); return false; }
    const QString path = instancePath(name);
    QDir d(path);
    if (!d.exists()) { emit error("实例不存在"); return false; }
    d.removeRecursively();
    if (m_current == name) m_current = "default";
    refresh();
    return true;
}

bool InstanceManager::setCurrent(const QString &name)
{
    if (!QDir(instancePath(name)).exists()) { emit error("实例不存在"); return false; }
    m_current = name;
    QSettings s("NovaCraft", "NovaCraftLauncher");
    s.setValue("currentInstance", name);
    emit currentInstanceChanged();
    return true;
}
