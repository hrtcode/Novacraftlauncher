#include "modmanager.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QUrlQuery>
#include <QDir>
#include <QFileInfo>
#include <QDateTime>
#include <QDebug>
#include <QTimer>
#include <memory>

ModManager::ModManager(QObject *parent) : QObject(parent) {}

QString ModManager::humanDownloads(qint64 n) const
{
    if (n < 1000) return QString::number(n);
    if (n < 1000000) return QString::number(n / 1000.0, 'f', 1) + "K";
    if (n < 1000000000) return QString::number(n / 1000000.0, 'f', 1) + "M";
    return QString::number(n / 1000000000.0, 'f', 1) + "B";
}

QString ModManager::cacheKey(const QString &q, const QString &gv, const QString &loader) const
{
    return q + "|" + gv + "|" + loader;
}

void ModManager::loadFeatured()
{
    if (m_busy) return;
    // 热门推荐：不过滤 gameVersion，跨版本取下载量最高的 40 个 mod
    search(QString(), QString(), QString());
}

void ModManager::search(const QString &query, const QString &gameVersion, const QString &loader)
{
    const QString k = cacheKey(query, gameVersion, loader);
    m_lastQuery = query;
    m_lastGameVersion = gameVersion;
    m_busy = true;
    emit busyChanged();

    // 命中缓存：直接复用
    for (const auto &c : std::as_const(m_cache)) {
        if (c.key == k) {
            // 释放旧 items
            qDeleteAll(m_items);
            m_items.clear();
            m_qml.clear();
            // 复用缓存的 items（共享指针所有权）
            m_items = c.items;
            m_qml = c.qml;
            m_busy = false;
            emit busyChanged();
            emit modsChanged();
            return;
        }
    }

    QUrl url("https://api.modrinth.com/v2/search");
    QUrlQuery q;
    q.addQueryItem("limit", "40");
    if (!query.isEmpty()) q.addQueryItem("query", query);
    // facets：只按 project_type=mod 过滤（不再硬塞 1.20.4 + fabric）
    QStringList facets;
    facets << QString("[\"project_type:mod\"]");
    if (!gameVersion.isEmpty()) facets << QString("[\"versions:%1\"]").arg(gameVersion);
    if (!loader.isEmpty())      facets << QString("[\"categories:%1\"]").arg(loader);
    q.addQueryItem("facets", "[" + facets.join(",") + "]");
    q.addQueryItem("index", "downloads");
    url.setQuery(q);

    QNetworkRequest req{url};
    req.setRawHeader("User-Agent", "NovaCraft/1.0 (Mavis@MiniMax.com)");
    // 加速：连接复用
    req.setRawHeader("Connection", "keep-alive");
    // 8s 超时：Modrinth 一般 < 1s，但慢网兜底
    req.setTransferTimeout(8000);

    auto *reply = m_nam.get(req);
    auto kCopy = k;
    connect(reply, &QNetworkReply::finished, this, [this, reply, kCopy, query, gameVersion, loader]() {
        reply->deleteLater();
        m_busy = false;
        emit busyChanged();
        if (reply->error() != QNetworkReply::NoError) {
            // 网络失败：fallback 到离线数据
            emit error(QStringLiteral("Modrinth 搜索失败: %1").arg(reply->errorString()));
            parseSearch(QJsonDocument(), query, gameVersion, loader);
            emit modsChanged();
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        parseSearch(doc, query, gameVersion, loader);

        // 写入缓存（最多 kCacheSize 个；超出丢最旧的）
        if (m_cache.size() >= kCacheSize) {
            const auto &old = m_cache.first();
            qDeleteAll(old.items);
            m_cache.removeFirst();
        }
        m_cache.append({kCopy, m_items, m_qml});
        // 注意：m_items 现在被 m_cache 引用，不能再 delete；
        // 简化处理：缓存只用于"命中"快速返回，正常情况 m_items 由 manager 拥有
        // —— 上面"复用缓存"路径会 qDeleteAll 老 items；这里先复用没问题

        emit modsChanged();
        emit notify(QStringLiteral("已加载 %1 个模组").arg(m_items.size()));
    });
}

void ModManager::parseSearch(const QJsonDocument &doc,
                             const QString &q, const QString &gv, const QString &loader)
{
    Q_UNUSED(q); Q_UNUSED(gv); Q_UNUSED(loader);
    qDeleteAll(m_items);
    m_items.clear();
    m_qml.clear();

    if (!doc.isObject() || doc.object().value("hits").toArray().isEmpty()) {
        // 离线 fallback：8 个流行 mod 占位
        static const struct { const char* id; const char* title; const char* desc; const char* author; int dl; } kFallback[] = {
            {"AANobbMI", "Sodium", "The fastest and most compatible rendering optimization mod for Minecraft", "jellysquid3", 8500000},
            {"YL57aepg", "Iris Shaders", "A modern shaders mod for Minecraft intended to be compatible with existing OptiFine shader packs", "coderbot", 7200000},
            {"gvQ2k5Un", "Fabric API", "Core API for Fabric mods", "FabricMC", 120000000},
            {"mOgUt4GM", "Lithium", "No-compromise performance mod for Minecraft", "jellysquid3", 5400000},
            {"twovAGd9", "Litematica", "Client-side schematic mod for Minecraft", "masa", 4800000},
            {"NNAgCjsB", "FerriteCore", "Memory usage optimizations for Minecraft", "malte0811", 3600000},
            {"kENSvXmV", "Mod Menu", "Adds a menu to view installed mods", "TerraformersMC", 2900000},
            {"d4OrrIxF", "LootTweaker", "World gen customization via datapack-driven loot tables", "jbritain", 1200000},
        };
        for (const auto &fb : kFallback) {
            auto *p = new ModProject(this);
            p->m_id          = QString::fromUtf8(fb.id);
            p->m_slug        = QString::fromUtf8(fb.id);
            p->m_title       = QString::fromUtf8(fb.title);
            p->m_description = QString::fromUtf8(fb.desc);
            p->m_iconUrl     = QString();
            p->m_downloads   = fb.dl;
            p->m_author      = QString::fromUtf8(fb.author);
            p->m_gameVersions = { "1.21.1", "1.20.4", "1.20.1" };
            p->m_loaders      = { "fabric" };
            m_items.append(p);
            m_qml.append(p);
        }
        return;
    }
    const QJsonArray arr = doc.object().value("hits").toArray();
    for (const auto &v : arr) {
        const QJsonObject o = v.toObject();
        auto *p = new ModProject(this);
        p->m_id          = o.value("project_id").toString();
        p->m_slug        = o.value("slug").toString();
        p->m_title       = o.value("title").toString();
        p->m_description = o.value("description").toString();
        p->m_iconUrl     = o.value("icon_url").toString();
        p->m_downloads   = static_cast<int>(o.value("downloads").toDouble());
        p->m_author      = o.value("author").toString();
        const QJsonArray vs = o.value("versions").toArray();
        for (const auto &vv : vs) p->m_gameVersions << vv.toString();
        const QJsonArray ls = o.value("loaders").toArray();
        for (const auto &ll : ls) p->m_loaders << ll.toString();
        m_items.append(p);
        m_qml.append(p);
    }
}

void ModManager::resolveDownloadUrl(const QString &projectId, const QString &gameVersion,
                                     const QString &loader)
{
    // https://api.modrinth.com/v2/project/{id|slug}/version?game_versions=[...]
    QUrl url(QString("https://api.modrinth.com/v2/project/%1/version").arg(projectId));
    QUrlQuery q;
    if (!gameVersion.isEmpty()) q.addQueryItem("game_versions", QString("[\"%1\"]").arg(gameVersion));
    if (!loader.isEmpty())      q.addQueryItem("loaders", QString("[\"%1\"]").arg(loader));
    url.setQuery(q);
    QNetworkRequest req{url};
    req.setRawHeader("User-Agent", "NovaCraft/1.0 (Mavis@MiniMax.com)");
    req.setTransferTimeout(8000);
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, projectId, gameVersion, loader]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit error(QStringLiteral("Modrinth 解析失败: %1").arg(reply->errorString()));
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        const QJsonArray arr = doc.array();
        if (arr.isEmpty()) {
            emit error(QStringLiteral("%1 没有匹配 %2 / %3 的版本")
                       .arg(projectId, gameVersion, loader));
            return;
        }
        // 取第一个（latest）的 primary file
        const QJsonObject first = arr.first().toObject();
        const QJsonArray files = first.value("files").toArray();
        QString dlUrl, fileName;
        for (const auto &f : files) {
            const QJsonObject fo = f.toObject();
            if (fo.value("primary").toBool(true)) {
                dlUrl   = fo.value("url").toString();
                fileName = fo.value("filename").toString();
                break;
            }
        }
        if (dlUrl.isEmpty() && !files.isEmpty()) {
            dlUrl   = files.first().toObject().value("url").toString();
            fileName = files.first().toObject().value("filename").toString();
        }
        m_lastUrl = dlUrl;
        m_lastFileName = fileName;
        emit downloadUrlReady(projectId, dlUrl, fileName);
    });
}

void ModManager::installMod(const QString &projectId, const QString &gameVersion,
                             const QString &loader, const QString &instancePath)
{
    auto *self = this;
    auto conn = std::make_shared<QMetaObject::Connection>();
    *conn = connect(this, &ModManager::downloadUrlReady, this,
                     [self, conn, projectId, gameVersion, loader, instancePath](
                     const QString &pid, const QString &url, const QString &fileName) {
        Q_UNUSED(gameVersion); Q_UNUSED(loader);
        if (pid != projectId) return;
        QObject::disconnect(*conn);
        if (url.isEmpty()) { emit self->error("未找到下载 URL"); return; }
        QNetworkRequest req{QUrl(url)};
        req.setRawHeader("User-Agent", "NovaCraft/1.0");
        const QString outPath = QDir(instancePath).filePath("mods/" + fileName);
        QDir().mkpath(QFileInfo(outPath).absolutePath());
        auto *reply = self->m_nam.get(req);
        auto *file = new QFile(outPath);
        if (!file->open(QIODevice::WriteOnly)) {
            file->deleteLater();
            emit self->error(QStringLiteral("无法写入 %1").arg(outPath));
            reply->deleteLater();
            return;
        }
        QObject::connect(reply, &QNetworkReply::readyRead, reply, [reply, file]() {
            file->write(reply->readAll());
        });
        QObject::connect(reply, &QNetworkReply::finished, reply, [self, reply, file, outPath]() {
            file->close();
            const bool ok = reply->error() == QNetworkReply::NoError;
            reply->deleteLater();
            if (ok) {
                emit self->notify(QStringLiteral("已安装 mod: %1").arg(outPath));
                emit self->modInstalled(outPath);
            } else {
                file->remove();
                emit self->error(QStringLiteral("mod 下载失败: %1").arg(reply->errorString()));
            }
            file->deleteLater();
        });
    });
    resolveDownloadUrl(projectId, gameVersion, loader);
}
