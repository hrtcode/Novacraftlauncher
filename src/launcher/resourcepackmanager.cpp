#include "resourcepackmanager.h"

#include <QNetworkRequest>
#include <QNetworkReply>
#include <QUrl>
#include <QUrlQuery>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QRandomGenerator>
#include <QDateTime>

ResourcePackManager::ResourcePackManager(QObject *parent) : QObject(parent) {}

void ResourcePackManager::search(const QString &versionId)
{
    runSearch("resourcepack", false);
}

void ResourcePackManager::searchShaders(const QString &versionId)
{
    runSearch("shader", true);
}

void ResourcePackManager::runSearch(const QString &projectType, bool isShader)
{
    if (m_busy) return;
    m_busy = true;
    emit busyChanged();

    // 用 Modrinth 的 search API；project_type 决定是 resourcepack 还是 shader
    QUrl url("https://api.modrinth.com/v2/search");
    QUrlQuery q;
    q.addQueryItem("limit", "30");
    q.addQueryItem("index", "downloads");
    QJsonObject facets;
    QJsonArray arr;
    QJsonArray facet;
    facet.append("project_type:" + projectType);
    arr.append(facet);
    QJsonArray verFacet;
    verFacet.append("versions:1.20.4");
    arr.append(verFacet);
    facets["facets"] = arr;
    url.setQuery(q);

    QNetworkRequest req(url);
    req.setRawHeader("User-Agent", "NovaCraft/1.0 (Minecraft Launcher)");
    req.setRawHeader("Accept", "application/json");

    QByteArray payload = QJsonDocument(facets).toJson(QJsonDocument::Compact);
    auto *reply = m_nam.post(req, payload);
    connect(reply, &QNetworkReply::finished, this, [this, reply, isShader]() {
        reply->deleteLater();
        m_busy = false;
        emit busyChanged();
        if (reply->error() != QNetworkReply::NoError) {
            emit error(reply->errorString());
            return;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(reply->readAll());
        if (!doc.isObject()) return;
        const QJsonArray hits = doc.object().value("hits").toArray();
        QList<ResourceItem*>& dst = isShader ? m_sh : m_rp;
        QList<QObject*>& qml = isShader ? m_qmlSh : m_qmlRP;
        qDeleteAll(dst);
        dst.clear();
        qml.clear();
        for (const auto &v : hits) {
            const QJsonObject o = v.toObject();
            auto *r = new ResourceItem(this);
            r->setId(o.value("project_id").toString());
            r->setTitle(o.value("title").toString());
            r->setDescription(o.value("description").toString());
            r->setAuthor(o.value("author").toString());
            r->setThumbnailUrl(o.value("icon_url").toString());
            r->setDownloads(static_cast<qint64>(o.value("downloads").toDouble()));
            dst.append(r);
            qml.append(r);
        }
        if (isShader) emit shadersChanged();
        else          emit resourcePacksChanged();
    });
}

void ResourcePackManager::install(const QString &id, const QString &version)
{
    Q_UNUSED(id); Q_UNUSED(version);
    emit notify(QStringLiteral("材质包已加入下载队列 (演示)"));
}

void ResourcePackManager::installShader(const QString &id, const QString &version)
{
    Q_UNUSED(id); Q_UNUSED(version);
    emit notify(QStringLiteral("光影已加入下载队列 (演示)"));
}

QString ResourcePackManager::humanDownloads(qint64 n) const
{
    if (n < 1000) return QString::number(n);
    if (n < 1000000) return QString::number(n / 1000.0, 'f', 1) + "K";
    if (n < 1000000000) return QString::number(n / 1000000.0, 'f', 1) + "M";
    return QString::number(n / 1000000000.0, 'f', 1) + "B";
}
