#include "versionmanager.h"
#include "mojangapi.h"

#include <QStandardPaths>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QRandomGenerator>
#include <QDebug>

VersionManager::VersionManager(QObject *parent) : QObject(parent)
{
    seedInstalled();
    seedAvailable();
    rebuildCaches();
    if (!m_installed.isEmpty()) m_currentId = m_installed.first()->id();
}

void VersionManager::setCurrentVersionId(const QString &id)
{
    if (m_currentId == id) return;
    m_currentId = id;
    emit currentVersionIdChanged();
}

void VersionManager::seedInstalled()
{
    qDeleteAll(m_installed);
    m_installed.clear();

    auto add = [&](const QString &id, const QString &type, qint64 sz, const QString &icon, int daysAgo) {
        auto *v = new Version(this);
        v->setId(id);
        v->setType(type);
        v->setMinecraftVersion(id);
        v->setInstalled(true);
        v->setSizeBytes(sz);
        v->setIcon(icon);
        v->setReleasedAt(QDateTime::currentDateTime().addDays(-daysAgo));
        m_installed.append(v);
    };
    add("1.20.4-fabric-0.15.6", "fabric", 124 * 1024 * 1024, "#bf5af2", 3);
    add("1.20.1",               "release", 86 * 1024 * 1024, "#0a84ff", 32);
}

void VersionManager::seedAvailable()
{
    qDeleteAll(m_available);
    m_available.clear();

    const QList<QPair<QString, QString>> items = {
        {"1.20.6",  "release"},
        {"1.20.5",  "release"},
        {"1.20.4",  "release"},
        {"1.20.3",  "release"},
        {"1.20.2",  "release"},
        {"1.20.1",  "release"},
        {"1.20",    "release"},
        {"1.19.4",  "release"},
        {"24w21a",  "snapshot"},
        {"24w20a",  "snapshot"},
        {"24w19a",  "snapshot"},
        {"fabric-1.20.5",  "fabric"},
        {"forge-1.20.4",   "forge"},
        {"quilt-1.20.4",   "quilt"},
    };
    for (const auto &p : items) {
        auto *v = new Version(this);
        v->setId(p.first);
        v->setType(p.second);
        v->setMinecraftVersion(p.first);
        v->setInstalled(false);
        v->setSizeBytes(60 * 1024 * 1024
                        + QRandomGenerator::global()->bounded(60 * 1024 * 1024));
        v->setReleasedAt(QDateTime::currentDateTime().addDays(
            -QRandomGenerator::global()->bounded(1, 60)));
        if (p.second == "release")  v->setIcon("#0a84ff");
        else if (p.second == "snapshot") v->setIcon("#ff9f0a");
        else if (p.second == "fabric") v->setIcon("#bf5af2");
        else if (p.second == "forge") v->setIcon("#ff375f");
        else v->setIcon("#32d74b");
        m_available.append(v);
    }
}

void VersionManager::refreshAvailable()
{
    seedAvailable();
    rebuildCaches();
    emit availableChanged();
    emit notify(QStringLiteral("Version list refreshed"));
}

void VersionManager::installVersion(const QString &id)
{
    // 如果是已安装的，切到该版本
    for (auto *v : m_installed) {
        if (v->id() == id) {
            m_currentId = id;
            emit currentVersionIdChanged();
            emit notify(QStringLiteral("已切换到 %1").arg(id));
            return;
        }
    }
    // 已经在 available 里（hardcoded seed），把它装上
    for (int i = 0; i < m_available.size(); ++i) {
        if (m_available[i]->id() == id) {
            Version *v = m_available[i];
            v->setInstalled(true);
            m_installed.append(v);
            m_available.removeAt(i);
            rebuildCaches();
            emit installedChanged();
            emit availableChanged();
            m_currentId = id;
            emit currentVersionIdChanged();
            emit notify(QStringLiteral("Installed %1").arg(v->id()));
            return;
        }
    }
    // 真联网：去 Mojang 拉这个版本的 version.json
    if (m_mojangApi) {
        m_pendingInstallId = id;
        emit notify(QStringLiteral("正在从 Mojang 拉取 %1 的元数据...").arg(id));
        m_mojangApi->fetchVersionJson(id);
    } else {
        emit notify(QStringLiteral("找不到 %1").arg(id));
    }
}

QString VersionManager::installedDir() const
{
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    return base + "/versions";
}

void VersionManager::addLocalMinecraftVersions(const QStringList &ids)
{
    if (ids.isEmpty()) return;
    int added = 0;
    for (const QString &id : ids) {
        // 已经在 installed 里就跳过
        bool exists = false;
        for (auto *v : m_installed) {
            if (v->id() == id) { exists = true; break; }
        }
        if (exists) continue;
        // 新加 — 标记为 installed（type 通过 m_mojangApi 后面确认或默认 release）
        auto *v = new Version(this);
        v->setId(id);
        v->setType(id.contains("fabric") ? "fabric"
                  : id.contains("forge")  ? "forge"
                  : id.contains("quilt")  ? "quilt"  : "release");
        v->setMinecraftVersion(id);
        v->setInstalled(true);
        // 用 1.21.11.jar 大小估算（实际文件真实存在）
        v->setSizeBytes(80 * 1024 * 1024);
        v->setIcon(v->type() == "fabric" ? "#bf5af2"
                  : v->type() == "forge"  ? "#ff375f"
                  : v->type() == "quilt"  ? "#32d74b" : "#0a84ff");
        v->setReleasedAt(QDateTime::currentDateTime());
        m_installed.append(v);
        ++added;
    }
    if (added > 0) {
        // 本地版本优先：把 m_installed 排序，本地的（用户机器真装的）放最前
        std::stable_sort(m_installed.begin(), m_installed.end(),
            [](Version *a, Version *b) {
                // 按 id 排序把更新的 vanilla 优先（1.21.x > 1.20.x > 1.19.x）
                auto score = [](const QString &id) -> int {
                    if (id.startsWith("1.21")) return 90;
                    if (id.startsWith("1.20")) return 80;
                    if (id.startsWith("1.19")) return 70;
                    if (id.contains("fabric")) return 60;
                    if (id.contains("forge"))  return 50;
                    return 0;
                };
                return score(a->id()) > score(b->id());
            });
        rebuildCaches();
        emit installedChanged();
        // 优先切到本地的最新版（如果 m_currentId 是 seed 默认 1.20.4 或者不在 installed 里）
        bool currentInList = false;
        for (auto *v : m_installed) {
            if (v->id() == m_currentId) { currentInList = true; break; }
        }
        if (!currentInList || m_currentId.startsWith("1.20.4-fabric")) {
            m_currentId = m_installed.first()->id();
            emit currentVersionIdChanged();
        }
        emit notify(QStringLiteral("已合并 %1 个本地 .minecraft 版本（当前: %2）").arg(added).arg(m_currentId));
    }
}

void VersionManager::setMojangApi(MojangApi *api)
{
    m_mojangApi = api;
    if (api) {
        connect(api, &MojangApi::versionJsonReady,
                this, &VersionManager::onVersionJsonReady);
    }
}

void VersionManager::onVersionJsonReady(const QString &versionId)
{
    if (m_pendingInstallId != versionId) return;
    // version json 拉到了：把这个版本加进 installed
    auto *v = new Version(this);
    v->setId(versionId);
    v->setType(m_mojangApi ? m_mojangApi->currentVersionJson().value("type").toString("release") : "release");
    v->setMinecraftVersion(versionId);
    v->setInstalled(true);
    v->setSizeBytes(80 * 1024 * 1024 + (qint64)QRandomGenerator::global()->bounded(60) * 1024 * 1024);
    v->setIcon("#0a84ff");
    v->setReleasedAt(QDateTime::currentDateTime());
    m_installed.append(v);
    m_currentId = versionId;
    rebuildCaches();
    emit installedChanged();
    emit currentVersionIdChanged();
    emit notify(QStringLiteral("已从 Mojang 拉取并安装 %1").arg(versionId));
    m_pendingInstallId.clear();
}

void VersionManager::rebuildCaches()
{
    m_qmlInstalled.clear();
    m_qmlAvailable.clear();
    for (auto *v : m_installed)  m_qmlInstalled.append(v);
    for (auto *v : m_available) m_qmlAvailable.append(v);
    emit installedChanged();
    emit availableChanged();
}
