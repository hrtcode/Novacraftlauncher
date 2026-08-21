#include "mojangapi.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QDateTime>
#include <QDebug>

MojangApi::MojangApi(QObject *parent) : QObject(parent) {}

void MojangApi::refreshManifest()
{
    if (m_busy) return;
    m_busy = true;
    emit busyChanged();
    emit notify("正在获取 Mojang 版本清单...");

    QNetworkRequest req{QUrl("https://launchermeta.mojang.com/mc/game/version_manifest.json")};
    req.setRawHeader("User-Agent", "NovaCraft/1.0 (Minecraft Launcher)");
    req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                     QNetworkRequest::NoLessSafeRedirectPolicy);

    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_busy = false;
        emit busyChanged();
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) {
            emit error("Mojang 清单格式错误");
            return;
        }
        parseManifest(doc.object());
        emit versionsChanged();
        emit notify("Mojang 清单已更新");
    });
}

void MojangApi::parseManifest(const QJsonObject &root)
{
    qDeleteAll(m_versions);
    m_versions.clear();
    m_qml.clear();
    const QJsonArray arr = root.value("versions").toArray();
    for (const auto &v : arr) {
        const QJsonObject o = v.toObject();
        auto *s = new MojangVersionSummary(this);
        s->setId(o.value("id").toString());
        s->setType(o.value("type").toString());
        s->setUrl(o.value("url").toString());
        s->setReleaseTime(QDateTime::fromString(o.value("releaseTime").toString(), Qt::ISODate));
        m_versions.append(s);
        m_qml.append(s);
    }
}

void MojangApi::fetchVersionJson(const QString &versionId)
{
    // 从已加载的 manifest 中找 url
    QString url;
    for (auto *s : m_versions) {
        if (s->id() == versionId) { url = s->url(); break; }
    }
    if (url.isEmpty()) {
        emit error(QStringLiteral("找不到版本: %1").arg(versionId));
        return;
    }
    m_currentId = versionId;
    emit notify(QStringLiteral("获取版本 %1 的详细配置...").arg(versionId));

    QNetworkRequest req{QUrl(url)};
    req.setRawHeader("User-Agent", "NovaCraft/1.0");
    auto *reply = m_nam.get(req);
    connect(reply, &QNetworkReply::finished, this, [this, reply, versionId]() {
        reply->deleteLater();
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) { emit error("version json 格式错误"); return; }
        parseVersionJson(doc.object());
        emit versionJsonReady(versionId);
        emit notify(QStringLiteral("版本 %1 配置已就绪").arg(versionId));
    });
}

void MojangApi::parseVersionJson(const QJsonObject &root)
{
    m_currentVersionJson = root;
}

QString MojangApi::versionMainClass() const
{
    return m_currentVersionJson.value("mainClass").toString("net.minecraft.client.main.Main");
}

QString MojangApi::versionClientJarUrl() const
{
    return m_currentVersionJson.value("downloads").toObject()
            .value("client").toObject().value("url").toString();
}

QString MojangApi::versionClientJarPath() const
{
    return m_currentVersionJson.value("downloads").toObject()
            .value("client").toObject().value("path").toString();
}

QStringList MojangApi::versionJvmArgs() const
{
    QStringList args;
    const QJsonArray jvm = m_currentVersionJson.value("arguments").toObject().value("jvm").toArray();
    for (const auto &v : jvm) {
        if (v.isString()) args << v.toString();
        else if (v.isObject()) {
            const QJsonObject o = v.toObject();
            // 简化处理：取 rules 中 os.name == "windows" 或通用规则的 value
            const QJsonArray rules = o.value("rules").toArray();
            bool include = rules.isEmpty();
            for (const auto &r : rules) {
                const QJsonObject ro = r.toObject();
                if (ro.value("os").toObject().value("name").toString() == "windows") {
                    if (ro.value("action").toString() == "allow") include = true;
                    else include = false;
                }
            }
            if (include) {
                const QJsonValue val = o.value("value");
                if (val.isArray()) {
                    for (const auto &s : val.toArray()) args << s.toString();
                } else if (val.isString()) {
                    args << val.toString();
                }
            }
        }
    }
    return args;
}

QStringList MojangApi::versionLibraries() const
{
    QStringList paths;
    const QJsonArray libs = m_currentVersionJson.value("libraries").toArray();
    for (const auto &v : libs) {
        const QJsonObject o = v.toObject();
        // 取 artifact.path 或 downloads.artifact.path
        QString path = o.value("downloads").toObject().value("artifact").toObject().value("path").toString();
        if (path.isEmpty()) {
            const QJsonObject artifact = o.value("artifact").toObject();
            path = artifact.value("path").toString();
        }
        if (!path.isEmpty()) paths << path;
    }
    return paths;
}

QStringList MojangApi::versionAssetIndexArgs() const
{
    QStringList args;
    const QJsonObject assets = m_currentVersionJson.value("assetIndex").toObject();
    args << "--assetsDir" << "assets";
    args << "--assetIndex" + assets.value("id").toString();
    return args;
}
